#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

const char *POLLUTION_NAMES[] = {
    "Good",
    "Moderate",
    "Slightly unhealthy",
    "Unhealthy",
    "Very unhealthy",
    "Hazardous",
    "Extremely hazardous"
};

typedef struct {
    double c_low;
    double c_high;
    int level_index; 
} AQIRange;
AQIRange aqi_table[] = {
    {0.0, 12.0, 0},
    {12.0, 35.5, 1},
    {35.5, 55.5, 2},
    {55.5, 150.5, 3},
    {150.5, 250.5, 4},
    {250.5, 350.5, 5},
    {350.5, 550.5, 6}
};

int get_pollution_index(double concentration) {
    int table_size = sizeof(aqi_table) / sizeof(aqi_table[0]);

    for (int i = 0; i < table_size; i++) {
        if (concentration >= aqi_table[i].c_low && concentration < aqi_table[i].c_high) {
            return aqi_table[i].level_index;
        }
    }
    
    if (concentration >= 350.5) return 6; 
    
    return -1; 
}

double get_random_dust() {
    return 5.0 + ((double)rand() / RAND_MAX) * 395.0;
}

int main() {
    srand(time(NULL)); 
    int num_sensors = 2;
    int hours_to_simulate = 24;
    int stats[2][7]; 
    for (int s = 0; s < num_sensors; s++) {
        for (int l = 0; l < 7; l++) {
            stats[s][l] = 0;
        }
    }

    printf("Dang chay mo phong du lieu Task 2.2 va thong ke cho Task 2.4...\n");

    for (int s = 0; s < num_sensors; s++) {
        for (int h = 0; h < hours_to_simulate; h++) { 
            double sum = 0;
            for (int m = 0; m < 60; m++) {
                sum += get_random_dust();
            }
            double avg_concentration = sum / 60.0;
            int level_idx = get_pollution_index(avg_concentration);
            if (level_idx >= 0 && level_idx <= 6) {
                stats[s][level_idx]++;
            }
        }
    }

    FILE *fp = fopen("dust_statistics.csv", "w");
    if (fp == NULL) {
        printf("Loi: Khong the tao file dust_statistics.csv\n");
        return 1;
    }

    fprintf(fp, "id, pollution,duration\n");
    for (int s = 0; s < num_sensors; s++) {
        int sensor_id = s + 1;
        for (int l = 0; l < 7; l++) {
            fprintf(fp, "%d,%s,%d\n", 
                    sensor_id, 
                    POLLUTION_NAMES[l], 
                    stats[s][l]);
        }
    }

    fclose(fp);
    printf("Hoan tat! File 'dust_statistics.csv' da duoc tao thanh cong.\n");
    printf("\n--- Preview Output ---\n");
    printf("id, pollution,duration\n");
    for (int l = 0; l < 7; l++) {
        printf("1,%s,%d\n", POLLUTION_NAMES[l], stats[0][l]);
    }
    printf("...\n");

    return 0;
}