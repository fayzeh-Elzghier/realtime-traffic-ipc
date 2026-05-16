// src/ipc.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <time.h>
#include "ipc.h"
#include "config.h"

int init_ipc(int* shm_id, int* msg_id, int* sem_id, SharedState** state) {
    // 1. إنشاء Shared Memory
    *shm_id = shmget((key_t)IPC_KEY_SHM, sizeof(SharedState), IPC_CREAT | 0666);
    if (*shm_id == -1) {
        perror("shmget failed");
        return -1;
    }
    
    // ربط shared memory
    *state = (SharedState*)shmat(*shm_id, NULL, 0);
    if (*state == (void*)-1) {
        perror("shmat failed");
        return -1;
    }
    
    // تهيئة الـ state
    memset(*state, 0, sizeof(SharedState));
    (*state)->shutdown = 0;
    (*state)->current_phase = -1;
    (*state)->emergency_mode = 0;
    
    // 2. إنشاء Message Queue
    *msg_id = msgget((key_t)IPC_KEY_MSG, IPC_CREAT | 0666);
    if (*msg_id == -1) {
        perror("msgget failed");
        return -1;
    }
    
    // 3. إنشاء Semaphore
    *sem_id = semget((key_t)IPC_KEY_SEM, 1, IPC_CREAT | 0666);
    if (*sem_id == -1) {
        perror("semget failed");
        return -1;
    }
    
    // تهيئة السيمافور بالقيمة 1 (mutex)
    union semun sem_union;
    sem_union.val = 1;
    if (semctl(*sem_id, 0, SETVAL, sem_union) == -1) {
        perror("semctl failed");
        return -1;
    }
    
    printf("[IPC] Initialized successfully: shm_id=%d, msg_id=%d, sem_id=%d\n",
           *shm_id, *msg_id, *sem_id);
    
    return 0;
}

void lock_shared_memory(int sem_id) {
    struct sembuf sb = {0, -1, 0};  // P operation
    if (semop(sem_id, &sb, 1) == -1) {
        perror("lock_shared_memory failed");
    }
}

void unlock_shared_memory(int sem_id) {
    struct sembuf sb = {0, 1, 0};   // V operation
    if (semop(sem_id, &sb, 1) == -1) {
        perror("unlock_shared_memory failed");
    }
}

int send_message(int msg_id, const IPCMessage* msg) {
    if (msgsnd(msg_id, msg, sizeof(IPCMessage) - sizeof(long), 0) == -1) {
        perror("msgsnd failed");
        return -1;
    }
    return 0;
}

int receive_message(int msg_id, IPCMessage* msg, long mtype) {
    ssize_t size = msgrcv(msg_id, msg, sizeof(IPCMessage) - sizeof(long), mtype, 0);
    if (size == -1) {
        perror("msgrcv failed");
        return -1;
    }
    return 0;
}

// دالة لإرسال رسالة Log (سيستخدمها Logger)
int send_log_message(int msg_id, const char* text, int level) {
    IPCMessage msg;
    msg.mtype = 1;
    msg.msg_type = MSG_LOG;
    msg.direction = -1;
    msg.value = level;  // level: 0=INFO, 1=WARNING, 2=ERROR
    msg.timestamp = time(NULL);
    strncpy(msg.text, text, TEXT_SIZE - 1);
    msg.text[TEXT_SIZE - 1] = '\0';
    
    return send_message(msg_id, &msg);
}

// دالة لإرسال رسالة Shutdown
int send_shutdown_message(int msg_id) {
    IPCMessage msg;
    msg.mtype = 1;
    msg.msg_type = MSG_SHUTDOWN;
    msg.direction = -1;
    msg.value = 0;
    msg.timestamp = time(NULL);
    strcpy(msg.text, "System shutdown requested");
    
    return send_message(msg_id, &msg);
}

// دالة لقراءة حالة إشارة معينة من shared memory بأمان
int get_light_state(SharedState* state, int sem_id, Direction dir) {
    int result;
    lock_shared_memory(sem_id);
    result = state->light_state[dir];
    unlock_shared_memory(sem_id);
    return result;
}

// دالة لتغيير حالة إشارة معينة في shared memory بأمان
int set_light_state(SharedState* state, int sem_id, Direction dir, LightColor color) {
    lock_shared_memory(sem_id);
    state->light_state[dir] = color;
    unlock_shared_memory(sem_id);
    return 0;
}

// دالة لتحديث جميع الإشارات مرة واحدة (مفيدة للـ Controller)
int set_all_lights(SharedState* state, int sem_id, LightColor north, LightColor south, 
                   LightColor east, LightColor west) {
    lock_shared_memory(sem_id);
    state->light_state[NORTH] = north;
    state->light_state[SOUTH] = south;
    state->light_state[EAST] = east;
    state->light_state[WEST] = west;
    unlock_shared_memory(sem_id);
    return 0;
}

// دالة لقراءة التهيئة من config.txt
int load_config(const char* filename, Config* config) {
    FILE* file = fopen(filename, "r");
    if (!file) {
        perror("Failed to open config file");
        return -1;
    }
    
    // تعيين قيم افتراضية
    config->GREEN_TIME = 10;
    config->YELLOW_TIME = 3;
    config->ALL_RED_TIME = 2;
    config->PEDESTRIAN_TIME = 7;
    config->EMERGENCY_TIME = 8;
    config->MAX_PED_WAIT = 20;
    config->MAX_VEHICLE_WAIT = 30;
    config->EMERGENCY_RESPONSE_TIME = 5;
    
    char line[256];
    while (fgets(line, sizeof(line), file)) {
        // تخطي الأسطر الفارغة والتعليقات
        if (line[0] == '\n' || line[0] == '#') continue;
        
        int value;
        char key[64];
        if (sscanf(line, "%[^=]=%d", key, &value) == 2) {
            if (strcmp(key, "GREEN_TIME") == 0) config->GREEN_TIME = value;
            else if (strcmp(key, "YELLOW_TIME") == 0) config->YELLOW_TIME = value;
            else if (strcmp(key, "ALL_RED_TIME") == 0) config->ALL_RED_TIME = value;
            else if (strcmp(key, "PEDESTRIAN_TIME") == 0) config->PEDESTRIAN_TIME = value;
            else if (strcmp(key, "EMERGENCY_TIME") == 0) config->EMERGENCY_TIME = value;
            else if (strcmp(key, "MAX_PED_WAIT") == 0) config->MAX_PED_WAIT = value;
            else if (strcmp(key, "MAX_VEHICLE_WAIT") == 0) config->MAX_VEHICLE_WAIT = value;
            else if (strcmp(key, "EMERGENCY_RESPONSE_TIME") == 0) config->EMERGENCY_RESPONSE_TIME = value;
        }
    }
    
    fclose(file);
    return 0;
}

void cleanup_ipc(int shm_id, int msg_id, int sem_id, SharedState* state) {
    // فصل shared memory
    if (shmdt(state) == -1) {
        perror("shmdt failed");
    }
    
    // حذف shared memory
    if (shmctl(shm_id, IPC_RMID, NULL) == -1) {
        perror("shmctl failed");
    }
    
    // حذف message queue
    if (msgctl(msg_id, IPC_RMID, NULL) == -1) {
        perror("msgctl failed");
    }
    
    // حذف semaphore
    if (semctl(sem_id, 0, IPC_RMID) == -1) {
        perror("semctl failed");
    }
    
    printf("[IPC] Cleanup completed\n");
}