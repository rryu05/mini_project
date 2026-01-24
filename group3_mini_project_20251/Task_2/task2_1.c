#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE 256
#define MAX_DATA 10000
#define MIN_VALID 3.0
#define MAX_VALID 550.5

void log_error(const char *msg)
{
    FILE *log = fopen("task2.log", "a");
    if (log)
    {
        fprintf(log, "%s\n", msg);
        fclose(log);
    }
    exit(1);
}

int open_files(FILE **fin, FILE **fvalid, FILE **foutlier) {
    *fin = fopen("dust_sensor.csv", "r");
    if (!*fin) return 0;

    *fvalid = fopen("dust_valid.csv", "w");
    *foutlier = fopen("outlier_tmp.csv", "w");
    if (!*fvalid || !*foutlier) return 0;

    return 1;
}

int check_header(FILE *input)
{
    char line[256];

    if (!fgets(line, sizeof(line), input))
        return 0;

    if (strncmp(line, "id,time,value", 13) != 0)
        return 0;

    return 1;
}

int process_data_lines(FILE *fin, FILE *fvalid, FILE *foutlier, int *outlier_count)
{
    char line[256];
    int line_count = 0;
    int id;
    char time[64];
    double value;

    while (fgets(line, sizeof(line), fin)) {
        line_count++;

        if (line_count > MAX_DATA) {
            log_error("Error 06: input file is too large");
            return 0;
        }

        /* Missing / invalid data */
        if (sscanf(line, "%d,%63[^,],%lf", &id, time, &value) != 3 ||
            id <= 0 || strlen(time) == 0) {

            char err[64];
            sprintf(err, "Error 04: data is missing", line_count);
            log_error(err);

            fputs(line, foutlier);     // ✅ ghi vào outlier
            (*outlier_count)++;
            continue;
        }

        /* Out of valid range */
        if (value < MIN_VALID || value > MAX_VALID) {
            fputs(line, foutlier);     // ✅ ghi vào outlier
            (*outlier_count)++;
        } else {
            fputs(line, fvalid);       // ✅ dữ liệu hợp lệ
        }
    }
    return 1;
}

void finalize_outlier_file(int outlier_count)
{
    FILE *fin = fopen("outlier_tmp.csv", "r");
    FILE *fout = fopen("dust_outlier.csv", "w");

    fprintf(fout, "number of outliers: %d\n", outlier_count);
    fprintf(fout, "id,time,value\n");

    char line[256];
    while (fgets(line, sizeof(line), fin))
        fputs(line, fout);

    fclose(fin);
    fclose(fout);
    remove("outlier_tmp.csv");
}


int main(int argc, char *argv[])
{
    FILE *input;
    FILE *f_valid;
    FILE *f_outlier_tmp;

    /* 1. Open input file */
    if (argc == 1)
        input = fopen("dust_sensor.csv", "r");
    else
        input = fopen(argv[1], "r");

    if (!input) {
        log_error("Error 01: input file not found");
        return 1;
    }

    /* 2. Check header */
    if (!check_header(input)) {
        log_error("Error 02: invalid csv header");
        fclose(input);
        return 1;
    }

    /* 3. Open output files */
    f_valid = fopen("dust_valid.csv", "w");
    f_outlier_tmp = fopen("outlier_tmp.csv", "w");

    if (!f_valid || !f_outlier_tmp) {
        log_error("Error 05: cannot create output files");
        fclose(input);
        return 1;
    }

    fprintf(f_valid, "id,time,value\n");

    /* 4. Process data lines */
    int outlier_count = 0;
    process_data_lines(input, f_valid, f_outlier_tmp, &outlier_count);

    /* 5. Finalize outlier file */
    fclose(f_outlier_tmp);              
    finalize_outlier_file(outlier_count);

    fclose(input);
    fclose(f_valid);
    fclose(f_outlier_tmp);

    return 0;
}