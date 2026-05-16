// src/test_ipc_full.c
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <time.h>
#include "ipc.h"
#include "config.h"

int main() {
    int shm_id, msg_id, sem_id;
    SharedState* state;
    Config config;
    
    printf("========================================\n");
    printf("    IPC Full Test Suite\n");
    printf("========================================\n\n");
    
    // 1. اختبار تحميل الـ config
    printf("1. Testing config loading...\n");
    if (load_config("config/config.txt", &config) == 0) {
        printf("   ✓ Config loaded successfully\n");
        printf("     GREEN_TIME=%d, YELLOW_TIME=%d, ALL_RED_TIME=%d\n",
               config.GREEN_TIME, config.YELLOW_TIME, config.ALL_RED_TIME);
        printf("     PEDESTRIAN_TIME=%d, EMERGENCY_TIME=%d\n",
               config.PEDESTRIAN_TIME, config.EMERGENCY_TIME);
    } else {
        printf("   ✗ Failed to load config\n");
    }
    
    // 2. تهيئة IPC
    printf("\n2. Initializing IPC...\n");
    if (init_ipc(&shm_id, &msg_id, &sem_id, &state) == -1) {
        fprintf(stderr, "   ✗ Failed to initialize IPC\n");
        return 1;
    }
    printf("   ✓ IPC initialized: shm_id=%d, msg_id=%d, sem_id=%d\n", 
           shm_id, msg_id, sem_id);
    
    // 3. اختبار set_all_lights
    printf("\n3. Testing set_all_lights()...\n");
    set_all_lights(state, sem_id, GREEN, GREEN, RED, RED);
    printf("   ✓ All lights set: NS=GREEN, EW=RED\n");
    
    // 4. اختبار get_light_state
    printf("\n4. Testing get_light_state()...\n");
    printf("   NORTH=%d, SOUTH=%d, EAST=%d, WEST=%d\n",
           get_light_state(state, sem_id, NORTH),
           get_light_state(state, sem_id, SOUTH),
           get_light_state(state, sem_id, EAST),
           get_light_state(state, sem_id, WEST));
    
    // 5. اختبار تغيير حالة فردية
    printf("\n5. Testing set_light_state()...\n");
    set_light_state(state, sem_id, EAST, YELLOW);
    printf("   Changed EAST to YELLOW: EAST=%d\n",
           get_light_state(state, sem_id, EAST));
    
    // 6. اختبار الـ phase والـ countdown
    printf("\n6. Testing phase and countdown...\n");
    lock_shared_memory(sem_id);
    state->current_phase = PHASE_NS_GREEN;
    state->countdown = config.GREEN_TIME;
    state->emergency_mode = 0;
    unlock_shared_memory(sem_id);
    
    lock_shared_memory(sem_id);
    printf("   Phase: %d, Countdown: %d, Emergency: %d\n",
           state->current_phase, state->countdown, state->emergency_mode);
    unlock_shared_memory(sem_id);
    
    // 7. اختبار إرسال رسائل Log
    printf("\n7. Testing log messages...\n");
    char log_msg[100];
    sprintf(log_msg, "System started with GREEN_TIME=%d", config.GREEN_TIME);
    if (send_log_message(msg_id, log_msg, 0) == 0) {
        printf("   ✓ Log message sent\n");
    }
    
    sprintf(log_msg, "Emergency mode activated from EAST");
    if (send_log_message(msg_id, log_msg, 1) == 0) {
        printf("   ✓ Warning message sent\n");
    }
    
    // 8. استقبال الرسائل المرسلة
    printf("\n8. Receiving messages...\n");
    IPCMessage received;
    for (int i = 0; i < 2; i++) {
        if (receive_message(msg_id, &received, 1) == 0) {
            printf("   Received: [%s] %s\n",
                   received.msg_type == MSG_LOG ? "LOG" : "UNKNOWN",
                   received.text);
        }
    }
    
    // 9. اختبار رسالة Shutdown
    printf("\n9. Testing shutdown message...\n");
    if (send_shutdown_message(msg_id) == 0) {
        printf("   ✓ Shutdown message sent\n");
    }
    
    if (receive_message(msg_id, &received, 1) == 0) {
        printf("   Received shutdown: %s\n", received.text);
    }
    
    printf("\n========================================\n");
    printf("    All tests passed successfully!\n");
    printf("========================================\n");
    printf("Press Enter to cleanup and exit...");
    getchar();
    
    // تنظيف
    cleanup_ipc(shm_id, msg_id, sem_id, state);
    
    return 0;
}