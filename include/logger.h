 
#ifndef LOGGER_H
#define LOGGER_H
 
#include <sys/types.h>
#include "common.h"
#include "messages.h"
 
/* ── Log levels ─────────────────────────────────────────────── */
#define LOG_INFO    0
#define LOG_WARNING 1
#define LOG_ERROR   2
#define LOG_SAFETY  3   /* safety violations – printed with *** */
#define LOG_EVENT   4   /* phase / state-change events          */
 
/* ── Log destination flags (combinable) ─────────────────────── */
#define LOG_DEST_STDOUT 0x01
#define LOG_DEST_FILE   0x02
 
/*
 * log_send – called by ANY process to send a log entry.
 * Sends as mtype=MSG_LOG (4) → only logger picks it up.
 * Non-blocking (IPC_NOWAIT) – never stalls the caller.
 */
int log_send(int mqid, int level, const char *text);
 
/*
 * run_logger – entry point for the logger process (called after fork).
 * Receives MSG_LOG (4) and MSG_SHUTDOWN (5) only.
 * vehicle(1) / pedestrian(2) / emergency(3) stay in queue for controller.
 */
void run_logger(int mqid, const char *log_file, int dest_flags);
 
#endif