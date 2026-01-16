#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define MIN_PM 0.1
#define MAX_PM 800.0

int main(int argc, char *argv[])
{
    int num_sensors = 1;
    int sampling_time = 60;
    int interval = 24;

    FILE *out;
    time_t now, start;
    char time_str[32];

    /* 1. Command-line handling */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "-n") == 0 && i + 1 < argc)
            num_sensors = atoi(argv[++i]);
        else if (strcmp(argv[i], "-st") == 0 && i + 1 < argc)
            sampling_time = atoi(argv[++i]);
        else if (strcmp(argv[i], "-si") == 0 && i + 1 < argc)
            interval = atoi(argv[++i]);
        else {
            printf("Invalid command\n");
            return 1;
        }
    }

    /* 2. Open output file */
    out = fopen("dust_sensor.csv", "w");
    if (!out) {
        printf("Cannot create file\n");
        return 1;
    }

    fprintf(out, "id,time,value\n");

    /* 3. Time initialization */
    now = time(NULL);
    start = now - interval * 3600;

    int total = interval * 3600 / sampling_time;
    srand(now);

    /* 4. Generate data */
    for (int i = 0; i <= total; i++) {
        time_t cur = start + i * sampling_time;
        struct tm *t = localtime(&cur);
        strftime(time_str, sizeof(time_str),
                 "%Y:%m:%d %H:%M:%S", t);

        for (int id = 1; id <= num_sensors; id++) {
            double value = (rand() % 8000) / 10.0;
            fprintf(out, "%d,%s,%.1f\n", id, time_str, value);
        }
    }

    fclose(out);
    return 0;
}
