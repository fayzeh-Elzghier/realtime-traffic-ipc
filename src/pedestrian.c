#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <sys/msg.h>
#include "config.h"
#include "messages.h"

void run_pedestrian(int msgqid, const Config *cfg) {
    printf("[Pedestrian] Started. Interval=%ds\n", cfg->ped_interval);
    srand(time(NULL) ^ getpid());

    while (1) {
        sleep(cfg->ped_interval);

        IPCMessage msg;                          // ← was TrafficMessage
        msg.mtype     = MSG_PEDESTRIAN;
        msg.msg_type  = MSG_PEDESTRIAN;
        msg.direction = NORTH;
        msg.value     = 0;                       // ← was msg.count/priority
        msg.timestamp = time(NULL);
        snprintf(msg.text, sizeof(msg.text), "Pedestrian crossing request");

        if (msgsnd(msgqid, &msg, sizeof(msg) - sizeof(long), 0) == -1) {
            perror("[Pedestrian] msgsnd failed");
        } else {
            printf("[Pedestrian] Request sent — waiting for safe crossing.\n");
        }
    }
}