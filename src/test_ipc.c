// src/test_ipc.c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <time.h>
#include "ipc.h"
#include "messages.h"

int main() {
    int shm_id, msg_id, sem_id;
    SharedState* state;
    IPCMessage msg;
    
    // تهيئة IPC
    if (init_ipc(&shm_id, &msg_id, &sem_id, &state) == -1) {
        fprintf(stderr, "Failed to initialize IPC\n");
        return 1;
    }
    
    printf("\n=== Testing Shared Memory ===\n");
    
    // اختبار كتابة وقراءة shared memory مع lock/unlock
    lock_shared_memory(sem_id);
    state->light_state[NORTH] = GREEN;
    state->light_state[SOUTH] = GREEN;
    state->light_state[EAST] = RED;
    state->light_state[WEST] = RED;
    state->current_phase = PHASE_NS_GREEN;
    state->countdown = 10;
    unlock_shared_memory(sem_id);
    
    printf("✓ Wrote to shared memory\n");
    
    lock_shared_memory(sem_id);
    printf("  Light states: NORTH=%d, SOUTH=%d, EAST=%d, WEST=%d\n",
           state->light_state[NORTH], state->light_state[SOUTH],
           state->light_state[EAST], state->light_state[WEST]);
    printf("  Current phase: %d\n", state->current_phase);
    printf("  Countdown: %d\n", state->countdown);
    unlock_shared_memory(sem_id);
    
    printf("\n=== Testing Message Queue ===\n");
    
    // اختبار إرسال رسالة سيارة
    IPCMessage vehicle_msg = {
        .mtype = 1,
        .msg_type = MSG_VEHICLE,
        .direction = NORTH,
        .value = 1,
        .timestamp = time(NULL),
        .text = "Vehicle detected from North"
    };
    
    if (send_message(msg_id, &vehicle_msg) == 0) {
        printf("✓ Sent VEHICLE message\n");
    }
    
    // اختبار إرسال رسالة طوارئ
    IPCMessage emergency_msg = {
        .mtype = 1,
        .msg_type = MSG_EMERGENCY,
        .direction = EAST,
        .value = 1,
        .timestamp = time(NULL),
        .text = "Emergency vehicle from East"
    };
    
    if (send_message(msg_id, &emergency_msg) == 0) {
        printf("✓ Sent EMERGENCY message\n");
    }
    
    // استقبال الرسائل (للتأكد)
    IPCMessage received;
    if (receive_message(msg_id, &received, 1) == 0) {
        printf("✓ Received: type=%d, dir=%d, text=%s\n",
               received.msg_type, received.direction, received.text);
    }
    
    if (receive_message(msg_id, &received, 1) == 0) {
        printf("✓ Received: type=%d, dir=%d, text=%s\n",
               received.msg_type, received.direction, received.text);
    }
    
    printf("\n=== Test Complete ===\n");
    printf("Press Enter to cleanup and exit...");
    getchar();
    
    // تنظيف
    cleanup_ipc(shm_id, msg_id, sem_id, state);
    
    return 0;
}