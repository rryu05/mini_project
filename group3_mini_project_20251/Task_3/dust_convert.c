#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <stdbool.h>

#define INVALID_TIME ((uint32_t)-1)
#define MAX_RECORDS 10000

typedef struct {
    int id;
    uint32_t time;
} RecordKey;

/* ===================== LOG ERROR ===================== */
void log_error(const char *msg)
{
    FILE *log = fopen("task3.log", "a");
    if (log) {
        fprintf(log, "%s\n", msg);
        fclose(log);
    }
}

/* ===================== UTILS ===================== */
static uint8_t checksum_2s_complement(uint8_t *data, size_t len)
{
    uint32_t sum = 0;
    for (size_t i = 0; i < len; i++)
        sum += data[i];
    sum &= 0xFF;
    return (uint8_t)((~sum + 1) & 0xFF);
}

static char pollution_code_from_desc(const char *desc)
{
    if (strcmp(desc, "Good") == 0) return 'A';
    if (strcmp(desc, "Moderate") == 0) return 'B';
    if (strcmp(desc, "Slightly unhealthy") == 0) return 'C';
    if (strcmp(desc, "Unhealthy") == 0) return 'D';
    if (strcmp(desc, "Very unhealthy") == 0) return 'E';
    if (strcmp(desc, "Hazardous") == 0) return 'F';
    if (strcmp(desc, "Extremely hazardous") == 0) return 'G';
    return 'D';
}

uint32_t parse_unix_time(const char *time_str)
{
    int Y, M, D, h, m, s;
    if (sscanf(time_str, "%d:%d:%d %d:%d:%d",
               &Y, &M, &D, &h, &m, &s) != 6)
        return INVALID_TIME;

    if (M < 1 || M > 12 || h < 0 || h > 23 ||
        m < 0 || m > 59 || s < 0 || s > 59)
        return INVALID_TIME;

    int days[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    int leap = (Y % 400 == 0) || (Y % 4 == 0 && Y % 100 != 0);
    if (leap) days[1] = 29;
    if (D < 1 || D > days[M - 1]) return INVALID_TIME;

    struct tm t = {0};
    t.tm_year = Y - 1900;
    t.tm_mon  = M - 1;
    t.tm_mday = D;
    t.tm_hour = h;
    t.tm_min  = m;
    t.tm_sec  = s;
    t.tm_isdst = -1;

    time_t ts = mktime(&t);
    if (ts == (time_t)-1) return INVALID_TIME;
    return (uint32_t)ts;
}

bool pm25_aqi_match(float c, int aqi)
{
    if (c < 12.0f) return (aqi <= 50);
    else if (c < 35.5f) return (aqi > 50 && aqi <= 100);
    else if (c < 55.5f) return (aqi > 100 && aqi <= 150);
    else if (c < 150.5f) return (aqi > 150 && aqi <= 200);
    else if (c < 250.5f) return (aqi > 200 && aqi <= 300);
    else if (c < 350.5f) return (aqi > 300 && aqi <= 400);
    else return (aqi > 400 && aqi <= 500);
}

int is_duplicate(RecordKey *r, size_t n, int id, uint32_t t)
{
    for (size_t i = 0; i < n; i++)
        if (r[i].id == id && r[i].time == t)
            return 1;
    return 0;
}

/* ===================== MAIN ===================== */
int main(int argc, char *argv[])
{
    if (argc != 3) {
        log_error("Error 03: invalid command");
        printf("invalid command\n");
        return 1;
    }

    FILE *fin = fopen(argv[1], "r");
    if (!fin) {
        log_error("Error 01: input file not found or not accessible");
        printf("input file not found or not accessible\n");
        return 1;
    }

    FILE *fout = fopen(argv[2], "w");
    if (!fout) {
        log_error("Error 07: cannot override the hex file");
        printf("cannot override the hex file\n");
        fclose(fin);
        return 1;
    }

    char line[256];
    int line_num = 0;

    if (!fgets(line, sizeof(line), fin) ||
        strcmp(line, "id,time,value,aqi,pollution\n") != 0) {
        log_error("Error 02: invalid csv file format");
        printf("invalid csv file format\n");
        goto cleanup;
    }

    RecordKey records[MAX_RECORDS];
    size_t record_count = 0;
    int file_too_large_reported = 0;

    while (fgets(line, sizeof(line), fin)) {
        line_num++;

        int id, aqi;
        float pm25;
        char time_str[32], desc[64];

        if (sscanf(line, "%d,%31[^,],%f,%d,%63[^\n]",
                   &id, time_str, &pm25, &aqi, desc) != 5 ||
            id < 0 ||
            parse_unix_time(time_str) == INVALID_TIME ||
            pm25 < 0.0f || pm25 > 550.5f ||
            aqi < 0 || aqi > 500 ||
            !pm25_aqi_match(pm25, aqi)) {

            char err[128];
            sprintf(err, "Error 04: data is missing at line %d", line_num);
            log_error(err);
            continue;
        }

        uint32_t ts = parse_unix_time(time_str);
        if (is_duplicate(records, record_count, id, ts)) {
            char err[128];
            sprintf(err, "Error 05: data is duplicated at line %d", line_num);
            log_error(err);
            continue;
        }

        if (record_count >= MAX_RECORDS) {
            if (!file_too_large_reported) {
                log_error("Error 06: input file is too large");
                file_too_large_reported = 1;
            }
            break;
        }

        records[record_count++] = (RecordKey){id, ts};

        uint8_t packet[16];
        size_t idx = 0;

        packet[idx++] = 0xAA;
        packet[idx++] = 0x10;
        packet[idx++] = (uint8_t)id;
        packet[idx++] = ts & 0xFF;
        packet[idx++] = (ts >> 8) & 0xFF;
        packet[idx++] = (ts >> 16) & 0xFF;
        packet[idx++] = (ts >> 24) & 0xFF;

        union { float f; uint8_t b[4]; } pm;
        pm.f = pm25;
        for (int i = 0; i < 4; i++) packet[idx++] = pm.b[i];

        packet[idx++] = aqi & 0xFF;
        packet[idx++] = (aqi >> 8) & 0xFF;
        packet[idx++] = pollution_code_from_desc(desc);
        packet[idx++] = checksum_2s_complement(&packet[1], 13);
        packet[idx++] = 0xFF;

        for (size_t i = 0; i < idx; i++) {
            fprintf(fout, "%02X", packet[i]);
            if (i + 1 < idx) fprintf(fout, " ");
        }
        fprintf(fout, "\n");
    }

cleanup:
    fclose(fin);
    fclose(fout);
    return 0;
}
