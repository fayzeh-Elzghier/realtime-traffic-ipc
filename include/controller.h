#ifndef CONTROLLER_H
#define CONTROLLER_H

#include "shared_state.h"
#include "messages.h"

/*
 * Main controller loop.
 * This function will manage traffic phases and handle incoming IPC messages.
 */
void run_controller();

/*
 * Message handling functions.
 */
void handle_vehicle_message(SharedState *state, IPCMessage *msg);
void handle_pedestrian_message(SharedState *state, IPCMessage *msg);
void handle_emergency_message(SharedState *state, IPCMessage *msg);

/*
 * Phase handling functions.
 */
void run_normal_cycle(SharedState *state);
void handle_pedestrian_phase(SharedState *state);
void handle_emergency_phase(SharedState *state);

#endif