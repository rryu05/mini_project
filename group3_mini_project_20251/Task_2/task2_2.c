#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

typedef struct {
    double c_low;
    double c_high;
    int i_low;
    int i_high;
    char level[30];
} AQIRange;

AQIRange aqi_table[] = {
    {0.0, 12.0, 0, 50, "Good"},
    {12.0, 35.5, 50, 100, "Moderate"},
    {35.5, 55.5, 100, 150, "Slightly unhealthy"},
    {55.5, 150.5, 150, 200, "Unhealthy"},
    {150.5, 250.5, 200, 300, "Very unhealthy"},
    {250.5, 350.5, 300, 400, "Hazardous"},
    {350.5, 550.5, 400, 500, "Extremely hazardous"}
};

int calculate_aqi(double c, char *pollution_out) {
    int table_size = sizeof(aqi_table) / sizeof(aqi_table[0]);
        
    for (int i = 0; i < table_size; i++) {
        if (c >= aqi_table[i].c_low && c < aqi_table[i].c_high) {
            double slope = (double)(aqi_table[i].i_high - aqi_table[i].i_low) / 
                           (aqi_table[i].c_high - aqi_table[i].c_low);
            double result = slope * (c - aqi_table[i].c_low) + aqi_table[i].i_low;
            
            strcpy(pollution_out, aqi_table[i].level);
            return (int)round(result);
        }
    }
    
    if (c >= 550.5) {
        strcpy(pollution_out, "Extremely hazardous");
        return 500; 
    }

    strcpy(pollution_out, "Unknown");
    return -1;
}


double get_random_dust_value() {
    return 5.0 + ((double)rand() / RAND_MAX) * 295.0;
}

int main() {
    srand(time(NULL));

    FILE *fp = fopen("dust_aqi.csv", "w");
    if (fp == NULL) {
        printf("Lỗi: Không thể tạo file dust_aqi.csv\n");
        return 1;
    }
    fprintf(fp, "id,time,value,aqi,pollution\n");
    printf("Dang xu ly du lieu va ghi vao file dust_aqi.csv...\n");
    
    struct tm start_time = {0};
    start_time.tm_year = 2024 - 1900; 
    start_time.tm_mon = 9;            
    start_time.tm_mday = 28;
    start_time.tm_hour = 23;
    start_time.tm_min = 0;
    start_time.tm_sec = 0;
    
    time_t current_epoch = mktime(&start_time);
    
    int row_id = 1;
    
    for (int h = 0; h < 5; h++) {
        double sum_dust = 0;
        int count = 60; 
        
        for (int m = 0; m < count; m++) {
            sum_dust += get_random_dust_value();
        }
        
        double avg_dust = sum_dust / count;
        
        char pollution_level[30];
        int aqi_val = calculate_aqi(avg_dust, pollution_level);
        
        char time_str[30];
        struct tm *t_info = localtime(&current_epoch);
        strftime(time_str, 30, "%Y:%m:%d %H:00:00", t_info);
        fprintf(fp, "%d,%s,%.1f,%d,%s\n", 
                row_id, time_str, avg_dust, aqi_val, pollution_level);
        
        printf("Record %d: %s | Val: %.1f | AQI: %d | Level: %s\n", 
               row_id, time_str, avg_dust, aqi_val, pollution_level);
               
        current_epoch += 3600; 
        row_id++;
    }

    fclose(fp);
    printf("\nHoan tat! File 'dust_aqi.csv' da duoc tao.\n");

    return 0;
}