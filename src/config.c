#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"

Config read_config(const char *filename) {
    // Safe defaults
    Config cfg = {
        .green_time       = 10,
        .yellow_time      = 3,
        .all_red_time     = 2,
        .pedestrian_time  = 7,
        .emergency_time   = 8,
        .vehicle_interval = 4,
        .ped_interval     = 15,
        .emg_interval     = 30
    };

    FILE *f = fopen(filename, "r");
    if (!f) {
        fprintf(stderr, "[Config] Cannot open %s - using defaults.\n", filename);
        return cfg;
    }

    char line[128], key[64];
    int  val;

    while (fgets(line, sizeof(line), f)) {
        // Skip comments and blank lines
        if (line[0] == '#' || line[0] == '\n') continue;

        if (sscanf(line, "%63[^=]=%d", key, &val) == 2) {
            if      (strcmp(key, "GREEN_TIME")       == 0) cfg.green_time       = val;
            else if (strcmp(key, "YELLOW_TIME")      == 0) cfg.yellow_time      = val;
            else if (strcmp(key, "ALL_RED_TIME")     == 0) cfg.all_red_time     = val;
            else if (strcmp(key, "PEDESTRIAN_TIME")  == 0) cfg.pedestrian_time  = val;
            else if (strcmp(key, "EMERGENCY_TIME")   == 0) cfg.emergency_time   = val;
            else if (strcmp(key, "VEHICLE_INTERVAL") == 0) cfg.vehicle_interval = val;
            else if (strcmp(key, "PED_INTERVAL")     == 0) cfg.ped_interval     = val;
            else if (strcmp(key, "EMG_INTERVAL")     == 0) cfg.emg_interval     = val;
        }
    }

    fclose(f);
    return cfg;
}

void print_config(const Config *cfg) {
    printf("[Config] green=%ds  yellow=%ds  all_red=%ds\n",
           cfg->green_time, cfg->yellow_time, cfg->all_red_time);
    printf("[Config] pedestrian=%ds  emergency=%ds\n",
           cfg->pedestrian_time, cfg->emergency_time);
    printf("[Config] vehicle_interval=%ds  ped_interval=%ds  emg_interval=%ds\n",
           cfg->vehicle_interval, cfg->ped_interval, cfg->emg_interval);
}