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
}

int main(int argc, char *argv[])
{
    FILE *input;
    FILE *f_valid;
    FILE *f_outlier_tmp;
    FILE *f_outlier;

    char line[MAX_LINE];
    int line_count = 0;
    int outlier_count = 0;

    /* 1. Command-line handling */
    if (argc == 1)
        input = fopen("dust_sensor.csv", "r");
    else if (argc == 2)
        input = fopen(argv[1], "r");
    else
    {
        log_error("Error 03: invalid command");
        return 1;
    }

    if (!input)
    {
        log_error("Error 01: input file not found or not accessible");
        return 1;
    }

    /* 2. Open output files */
    f_valid = fopen("dust_valid.csv", "w");
    f_outlier_tmp = fopen("outlier_tmp.csv", "w");

    if (!f_valid || !f_outlier_tmp)
    {
        log_error("Error: cannot create output files");
        fclose(input);
        return 1;
    }

    /* 3. Read and validate header */
    if (!fgets(line, MAX_LINE, input) ||
        strncmp(line, "id,time,value", 13) != 0)
    {
        log_error("Error 02: invalid csv file format");
        return 1;
    }

    fprintf(f_valid, "id,time,value\n");

    /* 4. Process data lines */
    while (fgets(line, MAX_LINE, input))
    {
        int id;
        char time[32];
        double value;

        line_count++;

        if (line_count > MAX_DATA)
        {
            log_error("Error 06: input file is too large");
            break;
        }

        if (sscanf(line, "%d,%31[^,],%lf", &id, time, &value) != 3 || id <= 0)
        {
            char err[64];
            sprintf(err, "Error 04: data is missing at line %d", line_count);
            log_error(err);
            continue;
        }

        if (value < MIN_VALID || value > MAX_VALID)
        {
            fputs(line, f_outlier_tmp);
            outlier_count++;
        }
        else
        {
            fprintf(f_valid, "%d,%s,%.1f\n", id, time, value);
        }
    }

    fclose(input);
    fclose(f_valid);
    fclose(f_outlier_tmp);

    /* 5. Write final outlier file */
    f_outlier_tmp = fopen("outlier_tmp.csv", "r");
    f_outlier = fopen("dust_outlier.csv", "w");

    fprintf(f_outlier, "number of outliers: %d\n", outlier_count);
    fprintf(f_outlier, "id,time,value\n");

    while (fgets(line, MAX_LINE, f_outlier_tmp))
    {
        fputs(line, f_outlier);
    }

    fclose(f_outlier_tmp);
    fclose(f_outlier);
    remove("outlier_tmp.csv");

    return 0;
}
