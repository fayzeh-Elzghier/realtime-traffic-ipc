#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <sys/msg.h>
#include "config.h"
#include "messages.h"   // partner's file — has IPCMessage

static const char *dir_name[] = { "NORTH", "SOUTH", "EAST", "WEST" };

void run_vehicle_detector(int msgqid, const Config *cfg) {
    printf("[VehicleDetector] Started. Interval=%ds\n", cfg->vehicle_interval);
    srand(time(NULL) ^ getpid());

    while (1) {
        sleep(cfg->vehicle_interval);

        Direction dir = (Direction)(rand() % 4);

        IPCMessage msg;                          // ← was TrafficMessage
        msg.mtype     = MSG_VEHICLE;
        msg.msg_type  = MSG_VEHICLE;
        msg.direction = dir;
        msg.value     = 1;                       // ← was msg.count
        msg.timestamp = time(NULL);
        snprintf(msg.text, sizeof(msg.text),
                 "Vehicle detected from %s", dir_name[dir]);

        if (msgsnd(msgqid, &msg, sizeof(msg) - sizeof(long), 0) == -1) {
            perror("[VehicleDetector] msgsnd failed");
        } else {
            printf("[VehicleDetector] %s\n", msg.text);
        }
    }
}