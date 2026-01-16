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
    return 'D'; /* default fallback */
}
uint32_t parse_unix_time(const char *time_str)
{
    int Y, M, D, h, m, sec;

    /*  Kiểm tra format */
    if (sscanf(time_str, "%d:%d:%d %d:%d:%d",
               &Y, &M, &D, &h, &m, &sec) != 6)
        return INVALID_TIME;

    /* Kiểm tra phạm vi cơ bản */
    if (M < 1 || M > 12) return INVALID_TIME;
    if (h < 0 || h > 23) return INVALID_TIME;
    if (m < 0 || m > 59) return INVALID_TIME;
    if (sec < 0 || sec > 59) return INVALID_TIME;

    /* Kiểm tra số ngày trong tháng */
    int days_in_month[] =
        {31,28,31,30,31,30,31,31,30,31,30,31};

    /* năm nhuận */
    int leap = (Y % 400 == 0) || (Y % 4 == 0 && Y % 100 != 0);
    if (leap) days_in_month[1] = 29;

    if (D < 1 || D > days_in_month[M - 1])
        return INVALID_TIME;

    /* Tạo struct tm */
    struct tm t = {0};
    t.tm_year = Y - 1900;
    t.tm_mon  = M - 1;
    t.tm_mday = D;
    t.tm_hour = h;
    t.tm_min  = m;
    t.tm_sec  = sec;
    t.tm_isdst = -1;

    /* Chuyển sang Unix time */
    time_t ts = mktime(&t);
    if (ts == (time_t)-1)
        return INVALID_TIME;

    return (uint32_t)ts;
}
bool pm25_aqi_match(float c, int aqi)
{

    if (c < 12.0f) {
        return (aqi >= 0 && aqi <= 50);
    }
    else if (c < 35.5f) {
        return (aqi > 50 && aqi <= 100);
    }
    else if (c < 55.5f) {
        return (aqi > 100 && aqi <= 150);
    }
    else if (c < 150.5f) {
        return (aqi > 150 && aqi <= 200);
    }
    else if (c < 250.5f) {
        return (aqi > 200 && aqi <= 300);
    }
    else if (c < 350.5f) {
        return (aqi > 300 && aqi <= 400);
    }
    else { /* 350.5 ≤ c ≤ 550.5 */
        return (aqi > 400 && aqi <= 500);
    }
}
int is_duplicate(RecordKey *records, size_t count, int id, uint32_t time)
{
    for (size_t i = 0; i < count; i++) {
        if (records[i].id == id && records[i].time == time)
            return 1;   // trùng
    }
    return 0;           // không trùng
}


int main(int argc, char *argv[])
{
    if (argc != 3) {
        printf("invalid command\n");
        return 1;
    }

    FILE *fin  = fopen(argv[1], "r");
    FILE *fout = fopen(argv[2], "w");

    if (!fin) {
        printf("input file not found or not accessible\n");
        return 1;
    }
    if (!fout) {
    printf("cannot override the hex file\n");
    fclose(fin);   // nhớ đóng input file
    return 1;
    }
    RecordKey records[MAX_RECORDS];
size_t record_count = 0;
int file_too_large_reported = 0;



    char line[256];
    int line_num = 1;
     if (!fgets(line, sizeof(line), fin)) {
        printf("invalid csv file format\n");
        goto cleanup;
    }
     if (strcmp(line, "id,time,value,aqi,pollution\n") != 0) {
        printf("invalid csv file format\n");
        goto cleanup;
    }
    while (fgets(line, sizeof(line), fin)) {
        int id, aqi;
        float pm25;
        char time_str[32], desc[64];


        if (sscanf(line, "%d,%31[^,],%f,%d,%63[^\n]",
                   &id, time_str, &pm25, &aqi, desc) != 5){
                    printf("line number %d missing data: %s",line_num, line);
                    fprintf(fout, "\n");
                    line_num++;
            continue;
                   }
        if(id<0) {
            printf("line number %d invalid id: %s",line_num, line);
            fprintf(fout, "\n");
            line_num++;
            continue;
        }
        if(parse_unix_time(time_str)==INVALID_TIME) {
            printf("line number %d invalid time: %s",line_num, line);
            fprintf(fout, "\n");
            line_num++;
            continue;
        }
        if(pm25<0.0f||pm25>550.5f) {
            printf("line number %d invalid concentration value: %s",line_num, line);
            fprintf(fout, "\n");
            line_num++;
            continue;
        }
        if(aqi<0||aqi>500) {
            printf("line number %d invalid aqi: %s",line_num, line);
            fprintf(fout, "\n");
            line_num++;
            continue;
        }
        if (!pm25_aqi_match(pm25, aqi)) {
            printf("line number %d concentration value and aqi mismatch: %s",line_num, line);
            fprintf(fout, "\n");
            line_num++;
            continue;
        }
        if(record_count >= MAX_RECORDS) {
            if(!file_too_large_reported) {
                printf("input file is too large, only first %d records are processed\n", MAX_RECORDS);
                file_too_large_reported = 1;
            }
            break;
        
        }
        if(is_duplicate(records, record_count, id, parse_unix_time(time_str))) {
            printf("line number %d duplicate record: %s",line_num, line);
            fprintf(fout, "\n");
            line_num++;
            continue;
        }

        line_num++;
        records[record_count].id = id;
        records[record_count].time = parse_unix_time(time_str);
        record_count++;

        uint8_t packet[16];
        size_t idx = 0;

        packet[idx++] = 0xAA;        /* Start */
        packet[idx++] = 0x10;        /* Length */
        packet[idx++] = (uint8_t)id; /* ID */

        uint32_t ts = parse_unix_time(time_str);
        packet[idx++] = ts & 0xFF;
        packet[idx++] = (ts >> 8) & 0xFF;
        packet[idx++] = (ts >> 16) & 0xFF;
        packet[idx++] = (ts >> 24) & 0xFF;

        union {
            float f;
            uint8_t b[4];
        } pm;
        pm.f = pm25;

        packet[idx++] = pm.b[0];
        packet[idx++] = pm.b[1];
        packet[idx++] = pm.b[2];
        packet[idx++] = pm.b[3];

        packet[idx++] = aqi & 0xFF;
        packet[idx++] = (aqi >> 8) & 0xFF;

        packet[idx++] = (uint8_t)pollution_code_from_desc(desc);

        packet[idx++] = checksum_2s_complement(&packet[1], 13);
        packet[idx++] = 0xFF; /* Stop */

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
