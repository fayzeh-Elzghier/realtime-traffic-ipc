 
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>
#include <time.h>
#include <errno.h>
#include <sys/msg.h>
#include <sys/ipc.h>
#include <unistd.h>
 
#include "../include/common.h"
#include "../include/messages.h"
#include "../include/logger.h"
 
/* ── Internal state ──────────────────────────────────────────── */
static volatile int  logger_running = 1;
static FILE         *log_fp         = NULL;
static int           log_dest       = LOG_DEST_STDOUT | LOG_DEST_FILE;
 
/* ── Signal handler ──────────────────────────────────────────── */
static void logger_signal_handler(int sig)
{
    (void)sig;
    logger_running = 0;
}
 
/* ── Helpers ─────────────────────────────────────────────────── */
static const char *level_str(int level)
{
    switch (level) {
        case LOG_INFO:    return "INFO   ";
        case LOG_WARNING: return "WARNING";
        case LOG_ERROR:   return "ERROR  ";
        case LOG_SAFETY:  return "SAFETY!";
        case LOG_EVENT:   return "EVENT  ";
        default:          return "UNKNOWN";
    }
}
 
static void write_entry(time_t ts, int level, const char *text)
{
    struct tm *tm_info = localtime(&ts);
    char time_buf[16];
    strftime(time_buf, sizeof(time_buf), "%H:%M:%S", tm_info);
 
    const char *prefix = (level == LOG_SAFETY) ? "  *** " : "  ";
 
    if (log_dest & LOG_DEST_STDOUT) {
        printf("[%s] [%s]%s%s\n", time_buf, level_str(level), prefix, text);
        fflush(stdout);
    }
    if ((log_dest & LOG_DEST_FILE) && log_fp) {
        fprintf(log_fp, "[%s] [%s]%s%s\n", time_buf, level_str(level), prefix, text);
        fflush(log_fp);
    }
}
 
static int open_log_file(const char *path)
{
    log_fp = fopen(path, "a");
    if (!log_fp) { perror("[LOGGER] fopen"); return -1; }
 
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char date_buf[32];
    strftime(date_buf, sizeof(date_buf), "%Y-%m-%d %H:%M:%S", t);
 
    fprintf(log_fp,
        "\n"
        "=======================================================\n"
        "  Traffic Light System Log  -  Started: %s\n"
        "=======================================================\n",
        date_buf);
    fflush(log_fp);
    return 0;
}
 
/* ── Public API ──────────────────────────────────────────────── */
 
int log_send(int mqid, int level, const char *text)
{
    IPCMessage msg;
    memset(&msg, 0, sizeof(msg));
 
    msg.mtype     = MSG_LOG;   /* type=4 → only logger reads */
    msg.msg_type  = MSG_LOG;
    msg.value     = level;
    msg.timestamp = time(NULL);
    strncpy(msg.text, text, TEXT_SIZE - 1);
    msg.text[TEXT_SIZE - 1] = '\0';
 
    if (msgsnd(mqid, &msg, sizeof(msg) - sizeof(long), IPC_NOWAIT) < 0) {
        if (errno != EAGAIN) perror("[log_send] msgsnd");
        return -1;
    }
    return 0;
}
 

void run_logger(int mqid, const char *log_file, int dest_flags)
{
    signal(SIGTERM, logger_signal_handler);
    signal(SIGINT,  logger_signal_handler);
 
    log_dest = dest_flags;
 
    if ((dest_flags & LOG_DEST_FILE) && log_file) {
        if (open_log_file(log_file) < 0)
            log_dest = LOG_DEST_STDOUT;
    }
 
    write_entry(time(NULL), LOG_INFO, "System started - logger ready");
 
    IPCMessage msg;
 
    while (logger_running) {
 
        /* Block waiting for a log message (type=4 only) */
        ssize_t r = msgrcv(mqid,
                           &msg,
                           sizeof(msg) - sizeof(long),
                           MSG_LOG,   /* type=4 → controller safe ✓ */
                           0);
        if (r < 0) {
            if (errno == EINTR) {
                /* Signal received – check shutdown */
                ssize_t rs = msgrcv(mqid, &msg,
                                    sizeof(msg)-sizeof(long),
                                    MSG_SHUTDOWN, IPC_NOWAIT);
                if (rs > 0) goto shutdown;
                continue;
            }
            if (errno == EIDRM) {
                fprintf(stderr, "[LOGGER] Queue removed. Exiting.\n");
                break;
            }
            perror("[LOGGER] msgrcv");
            break;
        }
 
        write_entry(msg.timestamp, msg.value, msg.text);
 
        /* After each log entry, check if shutdown arrived (type=5) */
        ssize_t rs = msgrcv(mqid, &msg,
                            sizeof(msg) - sizeof(long),
                            MSG_SHUTDOWN,   /* type=5 */
                            IPC_NOWAIT);
        if (rs > 0) goto shutdown;
    }
 
    goto done;
 
shutdown:
    write_entry(msg.timestamp, LOG_INFO, "System shutdown - logger stopping");
 
done:
    write_entry(time(NULL), LOG_INFO, "Logger process exiting");
 
    if (log_fp) {
        fprintf(log_fp,
            "=======================================================\n\n");
        fclose(log_fp);
        log_fp = NULL;
    }
}
 