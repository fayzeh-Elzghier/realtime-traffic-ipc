# IPC Module - Member 2 Documentation

## 👤 Member 2 Responsibilities
- Implementing all IPC mechanisms (Shared Memory, Message Queues, Semaphores)
- Creating synchronization primitives for race condition prevention
- Providing clean APIs for other team members

## 📁 Files Created
include/
├── common.h # Shared enums (Directions, LightColors, Phases)
├── messages.h # Message types and IPC message structure
├── shared_state.h # Shared memory structure definition
├── config.h # Configuration structure and loader
└── ipc.h # IPC function declarations

src/
└── ipc.c # Complete IPC implementation

config/
└── config.txt # Runtime configuration file

## 🔧 IPC Mechanisms Used

### 1. Shared Memory (System V)
- **Key**: `0x1234`
- **Purpose**: Store current system state visible to all processes
- **Structure**: `SharedState` (defined in shared_state.h)
- **Access**: Protected by semaphore mutex

### 2. Message Queue (System V)
- **Key**: `0x5678`
- **Purpose**: Asynchronous event communication between processes
- **Message Types**: Vehicle, Pedestrian, Emergency, Log, Shutdown

### 3. Semaphore (System V)
- **Key**: `0x9ABC`
- **Purpose**: Mutex for shared memory protection
- **Initial Value**: 1 (binary semaphore)

## 📚 API Functions

### Initialization & Cleanup

| Function | Description |
|----------|-------------|
| `init_ipc()` | Initialize all IPC resources (call ONCE per process) |
| `cleanup_ipc()` | Remove IPC resources (call ONCE, by Controller only) |

### Shared Memory Access (with auto-locking)

| Function | Description |
|----------|-------------|
| `get_light_state(state, sem, dir)` | Read a single light state |
| `set_light_state(state, sem, dir, color)` | Change a single light state |
| `set_all_lights(state, sem, n, s, e, w)` | Update all lights at once |

### Manual Lock/Unlock

| Function | Description |
|----------|-------------|
| `lock_shared_memory(sem_id)` | P operation (wait) |
| `unlock_shared_memory(sem_id)` | V operation (signal) |

### Message Passing

| Function | Description |
|----------|-------------|
| `send_message(msg_id, msg)` | Send any message |
| `receive_message(msg_id, msg, mtype)` | Receive messages (blocking) |
| `send_log_message(msg_id, text, level)` | Convenience for log messages |
| `send_shutdown_message(msg_id)` | Signal system shutdown |

### Configuration

| Function | Description |
|----------|-------------|
| `load_config(filename, config)` | Parse config.txt into Config struct |

## 📊 Shared State Structure

```c
typedef struct {
    int light_state[4];           // RED=0, YELLOW=1, GREEN=2
    
    int current_phase;            // Current traffic phase
    int vehicle_count[4];         // Waiting vehicles per direction
    
    int pedestrian_pending;       // 0 = no, 1 = waiting
    int pedestrian_active;        // 0 = no, 1 = crossing active
    int pedestrian_direction;     // Which direction wants to cross
    
    int emergency_mode;           // 0 = normal, 1 = active
    int emergency_direction;      // Where emergency is coming from
    
    int countdown;                // Timer for current phase
    int shutdown;                 // 0 = running, 1 = shutdown requested
    
    time_t last_update;           // Timestamp of last state change
} SharedState;

How Other Members Should Use This Module
Step 1: Include headers in their .c files
c
#include "ipc.h"
#include "config.h"
#include "common.h"
Step 2: Initialize IPC at process startup
c
int shm_id, msg_id, sem_id;
SharedState* state;

if (init_ipc(&shm_id, &msg_id, &sem_id, &state) == -1) {
    fprintf(stderr, "IPC initialization failed\n");
    exit(1);
}
Step 3: Use the appropriate functions for their role
For Controller (Member 1):
c
// Load configuration
Config config;
load_config("config/config.txt", &config);

// Receive events
IPCMessage msg;
while (receive_message(msg_id, &msg, 1) == 0) {
    // Process message based on msg.msg_type
}

// Control lights
set_all_lights(state, sem_id, GREEN, GREEN, RED, RED);
For Simulation Processes (Member 3):
c
// Send vehicle detection
IPCMessage msg;
msg.mtype = 1;
msg.msg_type = MSG_VEHICLE;
msg.direction = NORTH;
msg.value = 1;
send_message(msg_id, &msg);

// Send log
send_log_message(msg_id, "Vehicle detected from North", 0);
For Monitor/Logger (Member 4):
c
// Read shared state for display
lock_shared_memory(sem_id);
int north_light = state->light_state[NORTH];
int phase = state->current_phase;
unlock_shared_memory(sem_id);

// Receive log messages
IPCMessage log_msg;
receive_message(msg_id, &log_msg, MSG_LOG);
⚙️ Compilation
All team members must compile with:

bash
gcc -Wall -g -Iinclude -o program src/their_file.c src/ipc.c -lrt
Or include in Makefile:

makefile
OBJ = obj/ipc.o obj/controller.o ...
LIBS = -lrt
✅ Testing Results
bash
make run-full
Output:

text
========================================
    IPC Full Test Suite
========================================

1. Testing config loading...
   ✓ Config loaded successfully

2. Initializing IPC...
   ✓ IPC initialized

3. Testing set_all_lights()...
   ✓ All lights set: NS=GREEN, EW=RED

4. Testing get_light_state()...
   ✓ Working correctly

5. Testing set_light_state()...
   ✓ Working correctly

6. Testing phase and countdown...
   ✓ Working correctly

7. Testing log messages...
   ✓ Log message sent
   ✓ Warning message sent

8. Receiving messages...
   ✓ Messages received correctly

9. Testing shutdown message...
   ✓ Shutdown working

========================================
    All tests passed successfully!
========================================
🔒 Safety Guarantees
✅ No race conditions (semaphore protection)

✅ No deadlocks (single mutex, no nested locks)

✅ Proper cleanup of IPC resources

✅ Error handling for all system calls

📞 Contact
For questions about IPC usage, consult:

This README

Function comments in ipc.h

Example in test_ipc_full.c