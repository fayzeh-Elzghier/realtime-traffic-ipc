#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <time.h>
#include <sys/msg.h>
#include <sys/wait.h>
#include <signal.h>

#include "../include/config.h"
#include "../include/messages.h"    // ← partner's file

void run_vehicle_detector(int msgqid, const Config *cfg);
void run_pedestrian      (int msgqid, const Config *cfg);
void run_emergency       (int msgqid, const Config *cfg);

static const char *dir_name[]  = { "NORTH", "SOUTH", "EAST", "WEST" };
static const char *type_name[] = { "?", "VEHICLE", "PEDESTRIAN", "EMERGENCY", "LOG", "SHUTDOWN" };

void run_receiver(int msgqid) {
    printf("[Receiver] Listening for messages...\n\n");
    IPCMessage msg;                              // ← was TrafficMessage

    while (1) {
        ssize_t ret = msgrcv(msgqid, &msg, sizeof(msg) - sizeof(long), 0, 0);
        if (ret == -1) {
            perror("[Receiver] msgrcv failed");
            continue;
        }

        time_t now = time(NULL);
        struct tm *t = localtime(&now);
        char ts[20];
        strftime(ts, sizeof(ts), "%H:%M:%S", t);

        printf("[%s] MSG_%-10s | DIR: %-5s | VALUE: %d | \"%s\"\n",
               ts,
               type_name[msg.msg_type],
               dir_name[msg.direction],
               msg.value,                        // ← was msg.priority
               msg.text);
        fflush(stdout);
    }
}

static int msgqid_global = -1;

void handle_sigint(int sig) {
    (void)sig;
    printf("\n[Test] Shutting down...\n");
    if (msgqid_global != -1)
        msgctl(msgqid_global, IPC_RMID, NULL);
    exit(0);
}

int main(int argc, char *argv[]) {
    const char *config_file = "config/config.txt";
    if (argc > 1) config_file = argv[1];

    Config cfg = read_config(config_file);
    print_config(&cfg);
    printf("\n");

    int msgqid = msgget(IPC_PRIVATE, IPC_CREAT | 0666);
    if (msgqid == -1) {
        perror("[Test] msgget failed");
        exit(1);
    }
    msgqid_global = msgqid;

    signal(SIGINT,  handle_sigint);
    signal(SIGALRM, handle_sigint);
    alarm(60);

    printf("[Test] Message queue created (id=%d)\n", msgqid);
    printf("[Test] Will auto-stop in 60 seconds.\n\n");

    pid_t pids[3];

    pids[0] = fork();
    if (pids[0] == 0) { run_vehicle_detector(msgqid, &cfg); exit(0); }

    pids[1] = fork();
    if (pids[1] == 0) { run_pedestrian(msgqid, &cfg); exit(0); }

    pids[2] = fork();
    if (pids[2] == 0) { run_emergency(msgqid, &cfg); exit(0); }

    run_receiver(msgqid);

    for (int i = 0; i < 3; i++) {
        kill(pids[i], SIGTERM);
        waitpid(pids[i], NULL, 0);
    }
    msgctl(msgqid, IPC_RMID, NULL);
    return 0;
}