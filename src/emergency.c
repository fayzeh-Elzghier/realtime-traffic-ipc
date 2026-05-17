#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <sys/msg.h>
#include "config.h"
#include "messages.h"

static const char *dir_name[] = { "NORTH", "SOUTH", "EAST", "WEST" };

void run_emergency(int msgqid, const Config *cfg) {
    printf("[Emergency] Started. Interval=%ds\n", cfg->emg_interval);
    srand(time(NULL) ^ getpid());

    while (1) {
        sleep(cfg->emg_interval);

        Direction dir = (Direction)(rand() % 4);

        IPCMessage msg;
        msg.mtype     = MSG_EMERGENCY;
        msg.msg_type  = MSG_EMERGENCY;
        msg.direction = dir;
        msg.value     = 10;
        msg.timestamp = time(NULL);
        snprintf(msg.text, sizeof(msg.text),
                 "Emergency vehicle from %s", dir_name[dir]);

        if (msgsnd(msgqid, &msg, sizeof(msg) - sizeof(long), 0) == -1) {
            perror("[Emergency] msgsnd failed");
        } else {
            printf("[Emergency] %s - priority override sent.\n", msg.text);
        }
    }
}
