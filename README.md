# Real-Time Traffic Light Control System Using IPC

This project implements a real-time traffic light control system for a four-way intersection using Linux IPC techniques.

## Main Components

- Controller and safety logic
- IPC communication
- Shared memory state
- Vehicle detection simulation
- Pedestrian request handling
- Emergency vehicle handling
- Logger
- OpenGL monitor

## Project Structure

```text
traffic_project/
├── include/
│   ├── common.h
│   ├── messages.h
│   ├── shared_state.h
│   ├── ipc.h
│   └── config.h
├── src/
├── config/
├── logs/
├── Makefile
└── README.md