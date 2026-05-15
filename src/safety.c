#include "../include/safety.h"
#include <time.h>

/*
 * Conflicting green means:
 * - North/South green at the same time as East/West green.
 *
 * North and South can be green together.
 * East and West can be green together.
 */
int is_conflicting_green(SharedState *state) {
    int ns_green = (state->light_state[NORTH] == GREEN ||
                    state->light_state[SOUTH] == GREEN);

    int ew_green = (state->light_state[EAST] == GREEN ||
                    state->light_state[WEST] == GREEN);

    if (ns_green && ew_green) {
        return 1;
    }

    return 0;
}

/*
 * Pedestrian crossing is unsafe if pedestrian is active
 * while any vehicle light is green.
 *
 * For our current project model, pedestrian phase means all vehicle
 * directions should be red.
 */
int is_pedestrian_unsafe(SharedState *state) {
    if (state->pedestrian_active == 0) {
        return 0;
    }

    for (int i = 0; i < NUM_DIRECTIONS; i++) {
        if (state->light_state[i] == GREEN || state->light_state[i] == YELLOW) {
            return 1;
        }
    }

    return 0;
}

/*
 * Returns 1 if safe, 0 if unsafe.
 */
int check_safety(SharedState *state) {
    if (is_conflicting_green(state)) {
        return 0;
    }

    if (is_pedestrian_unsafe(state)) {
        return 0;
    }

    return 1;
}

void set_all_red(SharedState *state) {
    for (int i = 0; i < NUM_DIRECTIONS; i++) {
        state->light_state[i] = RED;
    }

    state->current_phase = PHASE_ALL_RED;
    state->last_update = time(NULL);
}

void set_ns_green(SharedState *state) {
    state->light_state[NORTH] = GREEN;
    state->light_state[SOUTH] = GREEN;
    state->light_state[EAST] = RED;
    state->light_state[WEST] = RED;

    state->current_phase = PHASE_NS_GREEN;
    state->last_update = time(NULL);
}

void set_ns_yellow(SharedState *state) {
    state->light_state[NORTH] = YELLOW;
    state->light_state[SOUTH] = YELLOW;
    state->light_state[EAST] = RED;
    state->light_state[WEST] = RED;

    state->current_phase = PHASE_NS_YELLOW;
    state->last_update = time(NULL);
}

void set_ew_green(SharedState *state) {
    state->light_state[NORTH] = RED;
    state->light_state[SOUTH] = RED;
    state->light_state[EAST] = GREEN;
    state->light_state[WEST] = GREEN;

    state->current_phase = PHASE_EW_GREEN;
    state->last_update = time(NULL);
}

void set_ew_yellow(SharedState *state) {
    state->light_state[NORTH] = RED;
    state->light_state[SOUTH] = RED;
    state->light_state[EAST] = YELLOW;
    state->light_state[WEST] = YELLOW;

    state->current_phase = PHASE_EW_YELLOW;
    state->last_update = time(NULL);
}