#ifndef CONFIG_H
#define CONFIG_H

typedef struct {
    int green_time;
    int yellow_time;
    int all_red_time;
    int pedestrian_time;
    int emergency_time;
    int vehicle_interval;
    int ped_interval;
    int emg_interval;
} Config;

Config read_config(const char *filename);
void   print_config(const Config *cfg);

#endif