#ifndef SAFETY_H
#define SAFETY_H

#include "shared_state.h"

/*
 * Checks if two conflicting traffic directions are green at the same time.
 * Returns 1 if unsafe, 0 otherwise.
 */
int is_conflicting_green(SharedState *state);

/*
 * Checks if pedestrian crossing is active while related vehicle traffic is moving.
 * Returns 1 if unsafe, 0 otherwise.
 */
int is_pedestrian_unsafe(SharedState *state);

/*
 * Runs all safety checks.
 * Returns 1 if the system is safe, 0 if a safety violation exists.
 */
int check_safety(SharedState *state);

/*
 * Traffic light state update functions.
 */
void set_all_red(SharedState *state);

void set_ns_green(SharedState *state);
void set_ns_yellow(SharedState *state);

void set_ew_green(SharedState *state);
void set_ew_yellow(SharedState *state);

#endif