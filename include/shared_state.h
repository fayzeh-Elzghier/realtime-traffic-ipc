/*
 * shared_state.h
 * Defines the shared memory structure representing the current system state.
 */
#ifndef SHARED_STATE_H
#define SHARED_STATE_H

#include "common.h"

typedef struct {
    int light_state[NUM_DIRECTIONS];

    int current_phase;

    int vehicle_count[NUM_DIRECTIONS];

    int pedestrian_pending;
    int pedestrian_active;
    int pedestrian_direction;

    int emergency_mode;
    int emergency_direction;

    int countdown;
    int shutdown;

    time_t last_update;
} SharedState;

#endif