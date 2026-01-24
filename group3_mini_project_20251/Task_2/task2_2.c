#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#define MAX_LINE 256
#define MAX_DATA 10000

/* ---------- LOG ---------- */
void log_error(const char *msg)
{
    FILE *log = fopen("task2.log", "a");
    if (log) {
        fprintf(log, "%s\n", msg);
        fclose(log);
    }
}

/* ---------- AQI TABLE ---------- */
typedef struct {
    double c_low, c_high;
    int i_low, i_high;
    char level[30];
} AQIRange;

AQIRange aqi_table[] = {
    {0.0,   12.0,   0,   50,  "Good"},
    {12.0,  35.5,  50,  100, "Moderate"},
    {35.5,  55.5,  100, 150, "Slightly unhealthy"},
    {55.5,  150.5, 150, 200, "Unhealthy"},
    {150.5, 250.5, 200, 300, "Very unhealthy"},
    {250.5, 350.5, 300, 400, "Hazardous"},
    {350.5, 550.5, 400, 500, "Extremely hazardous"}
};

int aqi_calculate(double c, char *pollution)
{
    int n = sizeof(aqi_table) / sizeof(aqi_table[0]);
    for (int i = 0; i < n; i++) {
        if (c >= aqi_table[i].c_low && c < aqi_table[i].c_high) {
            double aqi =
                (aqi_table[i].i_high - aqi_table[i].i_low) *
                (c - aqi_table[i].c_low) /
                (aqi_table[i].c_high - aqi_table[i].c_low)
                + aqi_table[i].i_low;

            strcpy(pollution, aqi_table[i].level);
            return (int)round(aqi);
        }
    }
    strcpy(pollution, "Unknown");
    return -1;
}

/* ---------- MAIN ---------- */
int main(int argc, char *argv[])
{
    FILE *fin, *fout;
    char line[MAX_LINE];

    /* Error 03 */
    if (argc != 1 && argc != 2) {
        log_error("Error 03: invalid command");
        return 1;
    }

    const char *filename = (argc == 2) ? argv[1] : "dust_sensor.csv";

    /* Error 01 */
    fin = fopen(filename, "r");
    if (!fin) {
        log_error("Error 01: input file not found or not accessible");
        return 1;
    }

    /* Error 02 */
    if (!fgets(line, MAX_LINE, fin) ||
        strncmp(line, "id,time,value", 13) != 0) {
        log_error("Error 02: invalid csv file format");
        fclose(fin);
        return 1;
    }

    fout = fopen("dust_aqi.csv", "w");
    fprintf(fout, "id,time,value,aqi,pollution\n");

    int id_list[MAX_DATA];
    char time_list[MAX_DATA][32];
    int stored = 0;
    int line_number = 0;

    while (fgets(line, MAX_LINE, fin)) {
        int id;
        char time[32];
        double value;

        line_number++;

        /* Error 06 */
        if (line_number > MAX_DATA) {
            log_error("Error 06: input file is too large");
            break;
        }

        /* Error 04 */
        if (sscanf(line, "%d,%31[^,],%lf", &id, time, &value) != 3 || id <= 0) {
            char err[64];
            sprintf(err, "Error 04: data is missing at line %d", line_number);
            log_error(err);
            continue;
        }

        /* Error 05 */
        int dup = 0;
        for (int i = 0; i < stored; i++) {
            if (id == id_list[i] && strcmp(time, time_list[i]) == 0) {
                char err[80];
                sprintf(err,
                        "Error 05: data is duplicated at line %d and %d",
                        i + 1, line_number);
                log_error(err);
                dup = 1;
                break;
            }
        }
        if (dup) continue;

        id_list[stored] = id;
        strcpy(time_list[stored], time);
        stored++;

        char pollution[30];
        int aqi = aqi_calculate(value, pollution);

        fprintf(fout, "%d,%s,%.1f,%d,%s\n",
                id, time, value, aqi, pollution);
    }

    fclose(fin);
    fclose(fout);
    return 0;
}
