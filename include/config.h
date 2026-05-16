// include/config.h
#ifndef CONFIG_H
#define CONFIG_H

typedef struct {
    int GREEN_TIME;
    int YELLOW_TIME;
    int ALL_RED_TIME;
    int PEDESTRIAN_TIME;
    int EMERGENCY_TIME;
    int MAX_PED_WAIT;
    int MAX_VEHICLE_WAIT;
    int EMERGENCY_RESPONSE_TIME;
} Config;

// تقوم بقراءة الإعدادات من ملف config.txt
int load_config(const char* filename, Config* config);

#endif

