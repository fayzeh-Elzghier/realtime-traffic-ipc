/*
 * common.h
 * Shared definitions for directions, light colors, and traffic phases.
 */
#ifndef COMMON_H
#define COMMON_H

#include <time.h>

#define NUM_DIRECTIONS 4
#define TEXT_SIZE 128

typedef enum {
    NORTH = 0,
    SOUTH = 1,
    EAST  = 2,
    WEST  = 3
} Direction;

typedef enum {
    RED = 0,
    YELLOW = 1,
    GREEN = 2
} LightColor;

typedef enum {
    PHASE_NS_GREEN,
    PHASE_NS_YELLOW,
    PHASE_EW_GREEN,
    PHASE_EW_YELLOW,
    PHASE_ALL_RED,
    PHASE_PEDESTRIAN,
    PHASE_EMERGENCY
} TrafficPhase;

#endif