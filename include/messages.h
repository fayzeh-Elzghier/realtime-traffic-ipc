/*
 * messages.h
 * Defines IPC message types and message structure used between processes.
 */
#ifndef MESSAGES_H
#define MESSAGES_H

#include "common.h"

typedef enum {
    MSG_VEHICLE = 1,
    MSG_PEDESTRIAN = 2,
    MSG_EMERGENCY = 3,
    MSG_LOG = 4,
    MSG_SHUTDOWN = 5
} MessageType;

typedef struct {
    long mtype;
    int msg_type;
    int direction;
    int value;
    time_t timestamp;
    char text[TEXT_SIZE];
} IPCMessage;

#endif