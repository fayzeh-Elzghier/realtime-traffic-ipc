// include/ipc.h
#ifndef IPC_H
#define IPC_H

#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/msg.h>
#include <sys/sem.h>
#include "shared_state.h"
#include "messages.h"
#include "config.h"        // ← أضيفي هذا السطر

// أرقام معرفات IPC (يمكنك تغييرها)
#define IPC_KEY_SHM  0x1234
#define IPC_KEY_MSG  0x5678
#define IPC_KEY_SEM  0x9ABC

// تعريف السيمافور (لحماية shared memory)
union semun {
    int val;
    struct semid_ds *buf;
    unsigned short *array;
};

// تهيئة كل IPC
int init_ipc(int* shm_id, int* msg_id, int* sem_id, SharedState** state);

// Lock/Unlock shared memory باستخدام semaphore
void lock_shared_memory(int sem_id);
void unlock_shared_memory(int sem_id);

// إرسال واستقبال رسائل
int send_message(int msg_id, const IPCMessage* msg);
int receive_message(int msg_id, IPCMessage* msg, long mtype);

// دوال مساعدة جديدة
int send_log_message(int msg_id, const char* text, int level);
int send_shutdown_message(int msg_id);

int get_light_state(SharedState* state, int sem_id, Direction dir);
int set_light_state(SharedState* state, int sem_id, Direction dir, LightColor color);
int set_all_lights(SharedState* state, int sem_id, LightColor north, LightColor south, 
                   LightColor east, LightColor west);

int load_config(const char* filename, Config* config);

// تنظيف IPC
void cleanup_ipc(int shm_id, int msg_id, int sem_id, SharedState* state);

#endif