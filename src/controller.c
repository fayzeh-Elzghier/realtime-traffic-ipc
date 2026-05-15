#include "../include/controller.h"
#include "../include/safety.h"
#include <stdio.h>
#include <unistd.h>
#include <time.h>

/*
 * NOTE:
 * This controller skeleton contains the main traffic logic.
 * IPC receiving/sending will be connected later after the IPC module is ready.
 */

void run_controller() {
    SharedState state = {0};
    state.emergency_direction = -1;
    state.pedestrian_direction = -1;
    printf("Controller process started.\n");

    /* Initial safe state */
    set_all_red(&state);

    while (!state.shutdown) {
        /*
         * Later, this part will receive IPC messages:
         * - vehicle detection messages
         * - pedestrian request messages
         * - emergency vehicle messages
         * - shutdown messages
         */

        if (state.emergency_mode) {
            handle_emergency_phase(&state);
        }
        else if (state.pedestrian_pending) {
            handle_pedestrian_phase(&state);
        }
        else {
            run_normal_cycle(&state);
        }

        if (!check_safety(&state)) {
            printf("Safety violation detected!\n");
            set_all_red(&state);
        }
    }

    printf("Controller process stopped.\n");
}

void handle_vehicle_message(SharedState *state, IPCMessage *msg) {
    int direction = msg->direction;

    if (direction >= NORTH && direction <= WEST) {
        state->vehicle_count[direction] += msg->value;
        printf("Vehicle message received from direction %d, count = %d\n",
               direction, msg->value);
    }
}

void handle_pedestrian_message(SharedState *state, IPCMessage *msg) {
    state->pedestrian_pending = 1;
    state->pedestrian_direction = msg->direction;

    printf("Pedestrian request received for direction %d\n", msg->direction);
}

void handle_emergency_message(SharedState *state, IPCMessage *msg) {
    state->emergency_mode = 1;
    state->emergency_direction = msg->direction;

    printf("Emergency vehicle detected from direction %d\n", msg->direction);
}

void run_normal_cycle(SharedState *state) {
    printf("Phase: North/South GREEN\n");
    set_ns_green(state);
    sleep(10);

    printf("Phase: North/South YELLOW\n");
    set_ns_yellow(state);
    sleep(3);

    printf("Phase: ALL RED\n");
    set_all_red(state);
    sleep(2);

    printf("Phase: East/West GREEN\n");
    set_ew_green(state);
    sleep(10);

    printf("Phase: East/West YELLOW\n");
    set_ew_yellow(state);
    sleep(3);

    printf("Phase: ALL RED\n");
    set_all_red(state);
    sleep(2);
}

void handle_pedestrian_phase(SharedState *state) {
    printf("Handling pedestrian phase safely.\n");

    set_all_red(state);
    sleep(2);

    state->pedestrian_active = 1;
    state->current_phase = PHASE_PEDESTRIAN;

    printf("Pedestrian crossing ACTIVE.\n");
    sleep(7);

    state->pedestrian_active = 0;
    state->pedestrian_pending = 0;

    printf("Pedestrian crossing COMPLETED.\n");

    set_all_red(state);
    sleep(2);
}

void handle_emergency_phase(SharedState *state) {
    printf("Handling emergency phase safely.\n");

    /*
     * Safe transition before giving emergency green:
     * Current green should go yellow first in final implementation.
     * For now, we force all red before emergency green.
     */
    set_all_red(state);
    sleep(2);

    state->light_state[NORTH] = RED;
    state->light_state[SOUTH] = RED;
    state->light_state[EAST] = RED;
    state->light_state[WEST] = RED;

    if (state->emergency_direction >= NORTH &&
        state->emergency_direction <= WEST) {
        state->light_state[state->emergency_direction] = GREEN;
    }

    state->current_phase = PHASE_EMERGENCY;
    printf("Emergency direction %d is GREEN.\n", state->emergency_direction);

    sleep(8);

    state->emergency_mode = 0;
    state->emergency_direction = -1;

    printf("Emergency phase ended.\n");

    set_all_red(state);
    sleep(2);
}