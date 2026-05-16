#include "../include/config.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_LINE 256

int load_config(const char* filename, Config* config) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        perror("Failed to open config file");
        return -1;
    }
    
    // Set default values first
    config->green_time = 10;
    config->yellow_time = 3;
    config->all_red_time = 2;
    config->pedestrian_time = 7;
    config->emergency_time = 8;
    config->max_ped_wait = 20;
    config->max_vehicle_wait = 30;
    config->emergency_response_time = 5;
    
    char line[MAX_LINE];
    char key[MAX_LINE];
    int value;
    
    while (fgets(line, sizeof(line), file)) {
        // Skip comments and empty lines
        if (line[0] == '#' || line[0] == '\n') {
            continue;
        }
        
        // Parse key=value
        if (sscanf(line, "%[^=]=%d", key, &value) == 2) {
            // Remove trailing spaces from key
            char* end = key + strlen(key) - 1;
            while (end > key && (*end == ' ' || *end == '\t')) {
                *end-- = '\0';
            }
            
            // Assign value
            if (strcmp(key, "GREEN_TIME") == 0) config->green_time = value;
            else if (strcmp(key, "YELLOW_TIME") == 0) config->yellow_time = value;
            else if (strcmp(key, "ALL_RED_TIME") == 0) config->all_red_time = value;
            else if (strcmp(key, "PEDESTRIAN_TIME") == 0) config->pedestrian_time = value;
            else if (strcmp(key, "EMERGENCY_TIME") == 0) config->emergency_time = value;
            else if (strcmp(key, "MAX_PED_WAIT") == 0) config->max_ped_wait = value;
            else if (strcmp(key, "MAX_VEHICLE_WAIT") == 0) config->max_vehicle_wait = value;
            else if (strcmp(key, "EMERGENCY_RESPONSE_TIME") == 0) config->emergency_response_time = value;
        }
    }
    
    fclose(file);
    return 0;
}

void print_config(const Config* config) {
    printf("\n=== Configuration ===\n");
    printf("GREEN_TIME: %d\n", config->green_time);
    printf("YELLOW_TIME: %d\n", config->yellow_time);
    printf("ALL_RED_TIME: %d\n", config->all_red_time);
    printf("PEDESTRIAN_TIME: %d\n", config->pedestrian_time);
    printf("EMERGENCY_TIME: %d\n", config->emergency_time);
    printf("MAX_PED_WAIT: %d\n", config->max_ped_wait);
    printf("MAX_VEHICLE_WAIT: %d\n", config->max_vehicle_wait);
    printf("EMERGENCY_RESPONSE_TIME: %d\n", config->emergency_response_time);
    printf("=====================\n\n");
}