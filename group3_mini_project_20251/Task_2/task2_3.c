#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include <math.h>
#include <inttypes.h>

#define LINE_MAX_LEN 2048
#define TIME_STR_LEN 64
#define EPS 1e-9

typedef struct {
    double *vals;
    size_t n, cap;
    double sum;

    int has_max, has_min;
    double maxv, minv;
    time_t tmax, tmin;
} Sensor;

static void sensor_init(Sensor *s) {
    memset(s, 0, sizeof(*s));
}

static void sensor_free(Sensor *s) {
    free(s->vals);
    s->vals = NULL;
    s->n = s->cap = 0;
}

static void sensor_push(Sensor *s, double v) {
    if (s->n == s->cap) {
        size_t newcap = (s->cap == 0) ? 256 : s->cap * 2;
        double *p = (double*)realloc(s->vals, newcap * sizeof(double));
        if (!p) {
            fprintf(stderr, "Out of memory.\n");
            exit(1);
        }
        s->vals = p;
        s->cap = newcap;
    }
    s->vals[s->n++] = v;
    s->sum += v;
}

static void rtrim(char *s) {
    size_t len = strlen(s);
    while (len > 0 && (s[len-1] == '\n' || s[len-1] == '\r' || isspace((unsigned char)s[len-1]))) {
        s[len-1] = '\0';
        len--;
    }
}

static int parse_timestamp(const char *ts, time_t *out) {
    // Accept: YYYY:MM:DD HH:MM:SS  (Task 1)
    // Also tolerant: YYYY-MM-DD HH:MM:SS, YYYY/MM/DD HH:MM:SS
    int Y,M,D,h,m,s;
    if (sscanf(ts, "%d:%d:%d %d:%d:%d", &Y,&M,&D,&h,&m,&s) == 6 ||
        sscanf(ts, "%d-%d-%d %d:%d:%d", &Y,&M,&D,&h,&m,&s) == 6 ||
        sscanf(ts, "%d/%d/%d %d:%d:%d", &Y,&M,&D,&h,&m,&s) == 6) {

        struct tm t;
        memset(&t, 0, sizeof(t));
        t.tm_year = Y - 1900;
        t.tm_mon  = M - 1;
        t.tm_mday = D;
        t.tm_hour = h;
        t.tm_min  = m;
        t.tm_sec  = s;
        t.tm_isdst = -1;

        time_t tt = mktime(&t);
        if (tt == (time_t)-1) return 0;
        *out = tt;
        return 1;
    }
    return 0;
}

static void format_timestamp(time_t t, char *buf, size_t buflen) {
    struct tm *tmv = localtime(&t);
    if (!tmv) {
        snprintf(buf, buflen, "1970:01:01 00:00:00");
        return;
    }
    // Must match Task 1: YYYY:MM:DD hh:mm:ss
    snprintf(buf, buflen, "%04d:%02d:%02d %02d:%02d:%02d",
             tmv->tm_year + 1900, tmv->tm_mon + 1, tmv->tm_mday,
             tmv->tm_hour, tmv->tm_min, tmv->tm_sec);
}

static void format_interval(long long total_sec, char *buf, size_t buflen) {
    if (total_sec < 0) total_sec = 0;

    int64_t h = (int64_t)(total_sec / 3600);
    int64_t m = (int64_t)((total_sec % 3600) / 60);
    int64_t s = (int64_t)(total_sec % 60);

    // Portable: tự ra "%lld" trên gcc, "%I64d" trên MSVC nếu cần
    snprintf(buf, buflen,
             "%" PRId64 ":%02" PRId64 ":%02" PRId64,
             h, m, s);
}

static int dbl_cmp(const void *a, const void *b) {
    double x = *(const double*)a;
    double y = *(const double*)b;
    if (x < y) return -1;
    if (x > y) return 1;
    return 0;
}

static double compute_median(const double *vals, size_t n) {
    if (n == 0) return NAN;
    double *tmp = (double*)malloc(n * sizeof(double));
    if (!tmp) { fprintf(stderr, "Out of memory.\n"); exit(1); }
    memcpy(tmp, vals, n * sizeof(double));
    qsort(tmp, n, sizeof(double), dbl_cmp);

    double med;
    if (n % 2 == 1) med = tmp[n/2];
    else med = 0.5 * (tmp[n/2 - 1] + tmp[n/2]);

    free(tmp);
    return med;
}

static int line_starts_with_digit(const char *s) {
    while (*s && isspace((unsigned char)*s)) s++;
    return (*s && isdigit((unsigned char)*s));
}

int main(int argc, char **argv) {
    const char *infile = (argc >= 2) ? argv[1] : "dust_sensor.csv";
    const char *outfile = "dust_summary.csv";

    FILE *fi = fopen(infile, "r");
    if (!fi) {
        fprintf(stderr, "Cannot open input file: %s\n", infile);
        return 1;
    }

    Sensor *sensors = NULL;
    int max_id = 0;

    int has_any_time = 0;
    time_t tmin_all = 0, tmax_all = 0;

    char line[LINE_MAX_LEN];

    while (fgets(line, sizeof(line), fi)) {
        rtrim(line);
        if (line[0] == '\0') continue;

        // Skip header line ("id,timestamp,value") and also outlier first line ("number of outliers: ...")
        if (!line_starts_with_digit(line)) continue;

        int id;
        char ts[TIME_STR_LEN];
        double val;

        // Parse long CSV: id,timestamp,value
        // timestamp contains spaces, so use scanset up to comma
        if (sscanf(line, "%d,%63[^,],%lf", &id, ts, &val) != 3) continue;
        if (id <= 0) continue;

        time_t t;
        if (!parse_timestamp(ts, &t)) continue;

        // overall min/max time
        if (!has_any_time) {
            has_any_time = 1;
            tmin_all = tmax_all = t;
        } else {
            if (t < tmin_all) tmin_all = t;
            if (t > tmax_all) tmax_all = t;
        }

        // ensure sensors array size
        if (id > max_id) {
            Sensor *p = (Sensor*)realloc(sensors, (size_t)(id + 1) * sizeof(Sensor));
            if (!p) { fprintf(stderr, "Out of memory.\n"); exit(1); }
            sensors = p;
            for (int k = max_id + 1; k <= id; k++) sensor_init(&sensors[k]);
            max_id = id;
        }

        Sensor *s = &sensors[id];
        sensor_push(s, val);

        // max with earliest time
        if (!s->has_max || val > s->maxv + EPS || (fabs(val - s->maxv) <= EPS && t < s->tmax)) {
            s->has_max = 1;
            s->maxv = val;
            s->tmax = t;
        }
        // min with earliest time
        if (!s->has_min || val < s->minv - EPS || (fabs(val - s->minv) <= EPS && t < s->tmin)) {
            s->has_min = 1;
            s->minv = val;
            s->tmin = t;
        }
    }

    fclose(fi);

    if (!has_any_time) {
        fprintf(stderr, "No valid data found in input.\n");
        free(sensors);
        return 1;
    }

    // Simulation interval: max(time) - min(time)
    long long interval_sec = (long long)difftime(tmax_all, tmin_all);
    char interval_str[TIME_STR_LEN];
    format_interval(interval_sec, interval_str, sizeof(interval_str));

    FILE *fo = fopen(outfile, "w");
    if (!fo) {
        fprintf(stderr, "Cannot open output file: %s\n", outfile);
        for (int i = 0; i <= max_id; i++) sensor_free(&sensors[i]);
        free(sensors);
        return 1;
    }

    fprintf(fo, "id,parameter,time,value\n");

    for (int id = 1; id <= max_id; id++) {
        Sensor *s = &sensors[id];
        if (s->n == 0) continue;

        double mean = s->sum / (double)s->n;
        double med = compute_median(s->vals, s->n);

        char tmax_str[TIME_STR_LEN], tmin_str[TIME_STR_LEN];
        format_timestamp(s->tmax, tmax_str, sizeof(tmax_str));
        format_timestamp(s->tmin, tmin_str, sizeof(tmin_str));

        // Match example style: max/min/median 1 decimal, mean 2 decimals
        fprintf(fo, "%d,max,%s,%.1f\n", id, tmax_str, s->maxv);
        fprintf(fo, "%d,min,%s,%.1f\n", id, tmin_str, s->minv);
        fprintf(fo, "%d,mean,%s,%.2f\n", id, interval_str, mean);
        fprintf(fo, "%d,median,%s,%.1f\n", id, interval_str, med);
    }

    fclose(fo);

    for (int i = 0; i <= max_id; i++) sensor_free(&sensors[i]);
    free(sensors);

    printf("Done. Wrote %s\n", outfile);
    return 0;
}
