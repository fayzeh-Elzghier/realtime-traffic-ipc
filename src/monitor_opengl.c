

#include <GL/glut.h>
#include <GL/gl.h>
#include <GL/glu.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <time.h>
#include <signal.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/msg.h>
#include <errno.h>
#include <unistd.h>

#include "../include/common.h"
#include "../include/messages.h"
#include "../include/shared_state.h"
#include "../include/logger.h"

/* ── IPC keys (must match ipc.c / main.c) ────────────────────── */
#define SHM_KEY  0x1234
#define SEM_KEY  0x1235
#define MQ_KEY   0x1236
#define SEM_MUTEX 0

/* ── Window & layout ─────────────────────────────────────────── */
#define WIN_W      900
#define WIN_H      700
#define REFRESH_MS 100
#define LIGHT_R    0.07f

/* ── Colour palette ──────────────────────────────────────────── */
#define COL_BG_R   0.10f, 0.10f, 0.14f
#define COL_PANEL  0.18f, 0.18f, 0.22f
#define COL_RED    0.95f, 0.15f, 0.15f
#define COL_YELLOW 0.95f, 0.85f, 0.10f
#define COL_GREEN  0.10f, 0.90f, 0.30f
#define COL_DIM    0.25f, 0.25f, 0.28f
#define COL_TEXT   0.90f, 0.90f, 0.90f
#define COL_EMERG  0.95f, 0.20f, 0.20f
#define COL_PED    0.20f, 0.70f, 0.95f

/* ── Internal state ──────────────────────────────────────────── */
static SharedState *g_shm   = NULL;
static int          g_shmid = -1;
static int          g_semid = -1;
static int          g_mqid  = -1;
static SharedState  g_snap;

#define MAX_EVENTS 6
static char g_events[MAX_EVENTS][128];
static int  g_event_head  = 0;
static int  g_event_count = 0;
static int  g_flash_tick  = 0;
static int  g_last_phase  = -1;

/* ── Semaphore helpers ───────────────────────────────────────── */
static void sem_lock_mon(void)
{
    struct sembuf op = {SEM_MUTEX, -1, 0};
    semop(g_semid, &op, 1);
}
static void sem_unlock_mon(void)
{
    struct sembuf op = {SEM_MUTEX, +1, 0};
    semop(g_semid, &op, 1);
}

/* ── Event ring buffer ───────────────────────────────────────── */
static void push_event(const char *msg)
{
    int idx = (g_event_head + g_event_count) % MAX_EVENTS;
    if (g_event_count < MAX_EVENTS) {
        g_event_count++;
    } else {
        g_event_head = (g_event_head + 1) % MAX_EVENTS;
    }
    strncpy(g_events[idx], msg, 127);
    g_events[idx][127] = '\0';
}

/* ── String helpers ──────────────────────────────────────────── */
static const char *dir_name(int d)
{
    switch (d) {
        case NORTH: return "NORTH";
        case SOUTH: return "SOUTH";
        case EAST:  return "EAST";
        case WEST:  return "WEST";
        default:    return "?";
    }
}

static const char *phase_name(int p)
{
    switch (p) {
        case PHASE_NS_GREEN:   return "N/S  GREEN";
        case PHASE_NS_YELLOW:  return "N/S  YELLOW";
        case PHASE_EW_GREEN:   return "E/W  GREEN";
        case PHASE_EW_YELLOW:  return "E/W  YELLOW";
        case PHASE_ALL_RED:    return "ALL  RED";
        case PHASE_PEDESTRIAN: return "PEDESTRIAN";
        case PHASE_EMERGENCY:  return "!! EMERGENCY !!";
        default:               return "STARTING...";
    }
}

/* ── Drawing utilities ───────────────────────────────────────── */
static void draw_circle(float cx, float cy, float r)
{
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= 32; i++) {
        float angle = (float)i * 2.0f * 3.14159265f / 32.0f;
        glVertex2f(cx + r * cosf(angle), cy + r * sinf(angle));
    }
    glEnd();
}

static void draw_circle_outline(float cx, float cy, float r, float lw)
{
    glLineWidth(lw);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 64; i++) {
        float angle = (float)i * 2.0f * 3.14159265f / 64.0f;
        glVertex2f(cx + r * cosf(angle), cy + r * sinf(angle));
    }
    glEnd();
}

static void draw_rect(float x, float y, float w, float h)
{
    glBegin(GL_QUADS);
    glVertex2f(x,     y);
    glVertex2f(x + w, y);
    glVertex2f(x + w, y + h);
    glVertex2f(x,     y + h);
    glEnd();
}

static void draw_text(float x, float y, const char *str, void *font)
{
    glRasterPos2f(x, y);
    for (const char *c = str; *c; c++)
        glutBitmapCharacter(font, *c);
}

static void draw_text_centred(float cx, float y, const char *str, void *font)
{
    int w = glutBitmapLength(font, (const unsigned char *)str);
    float nw = (float)w / WIN_W * 2.0f;
    draw_text(cx - nw / 2.0f, y, str, font);
}

/* ── Traffic-light widget ────────────────────────────────────── */
static void draw_traffic_light(float cx, float base_y,
                                int active_color, const char *label)
{
    float pole_w = 0.025f, pole_h = 0.55f;
    float box_w  = 0.11f,  box_h  = 0.40f;
    float box_x  = cx - box_w / 2.0f;
    float box_y  = base_y + 0.08f;

    /* Pole */
    glColor3f(0.40f, 0.40f, 0.45f);
    draw_rect(cx - pole_w / 2.0f, base_y, pole_w, pole_h);

    /* Housing */
    glColor3f(COL_PANEL);
    draw_rect(box_x, box_y, box_w, box_h);

    /* Outline */
    glColor3f(0.50f, 0.50f, 0.55f);
    glLineWidth(1.5f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(box_x,         box_y);
    glVertex2f(box_x + box_w, box_y);
    glVertex2f(box_x + box_w, box_y + box_h);
    glVertex2f(box_x,         box_y + box_h);
    glEnd();

    /* Lamp positions */
    float spacing = box_h / 3.5f;
    float lamp_y[3];
    lamp_y[0] = box_y + box_h - spacing;        /* RED    */
    lamp_y[1] = box_y + box_h / 2.0f;           /* YELLOW */
    lamp_y[2] = box_y + spacing * 0.5f + 0.01f; /* GREEN  */

    for (int lamp = 0; lamp < 3; lamp++) {
        if (active_color == lamp) {
            switch (lamp) {
                case 0: glColor3f(COL_RED);    break;
                case 1: glColor3f(COL_YELLOW); break;
                case 2: glColor3f(COL_GREEN);  break;
            }
            draw_circle(cx, lamp_y[lamp], LIGHT_R);
            glColor4f(1.0f, 1.0f, 1.0f, 0.25f);
            draw_circle_outline(cx, lamp_y[lamp], LIGHT_R + 0.012f, 2.0f);
        } else {
            glColor3f(COL_DIM);
            draw_circle(cx, lamp_y[lamp], LIGHT_R * 0.85f);
        }
    }

    glColor3f(COL_TEXT);
    draw_text_centred(cx, base_y + 0.01f, label, GLUT_BITMAP_HELVETICA_18);
}

/* ── Info panel ──────────────────────────────────────────────── */
static void draw_info_panel(void)
{
    glColor3f(0.95f, 0.85f, 0.30f);
    draw_text_centred(0.0f, 0.62f, phase_name(g_snap.current_phase),
                      GLUT_BITMAP_HELVETICA_18);

    float bar_x = -0.30f, bar_y = 0.55f, bar_w = 0.60f, bar_h = 0.04f;
    glColor3f(0.25f, 0.25f, 0.28f);
    draw_rect(bar_x, bar_y, bar_w, bar_h);

    int cd = g_snap.countdown;
    if (cd < 0) cd = 0;
    if (cd > 30) cd = 30;
    glColor3f(0.20f, 0.75f, 0.40f);
    draw_rect(bar_x, bar_y, (float)cd / 30.0f * bar_w, bar_h);

    char buf[16];
    snprintf(buf, sizeof(buf), "%d s", g_snap.countdown);
    glColor3f(COL_TEXT);
    draw_text_centred(0.0f, bar_y + 0.005f, buf, GLUT_BITMAP_HELVETICA_12);

    char vbuf[64];
    snprintf(vbuf, sizeof(vbuf), "Vehicles:  N:%d  S:%d  E:%d  W:%d",
             g_snap.vehicle_count[NORTH], g_snap.vehicle_count[SOUTH],
             g_snap.vehicle_count[EAST],  g_snap.vehicle_count[WEST]);
    glColor3f(0.70f, 0.80f, 0.90f);
    draw_text_centred(0.0f, 0.48f, vbuf, GLUT_BITMAP_HELVETICA_12);
}

/* ── Emergency banner ────────────────────────────────────────── */
static void draw_emergency_banner(void)
{
    if (!g_snap.emergency_mode) return;
    g_flash_tick++;
    if ((g_flash_tick / 5) % 2 == 0)
        glColor3f(COL_EMERG);
    else
        glColor3f(0.60f, 0.10f, 0.10f);
    draw_rect(-0.55f, 0.70f, 1.10f, 0.08f);

    char buf[64];
    snprintf(buf, sizeof(buf), "EMERGENCY: %s",
             dir_name(g_snap.emergency_direction));
    glColor3f(1.0f, 1.0f, 1.0f);
    draw_text_centred(0.0f, 0.725f, buf, GLUT_BITMAP_HELVETICA_18);
}

/* ── Pedestrian banner ───────────────────────────────────────── */
static void draw_pedestrian_banner(void)
{
    float bx = -0.85f, by = 0.70f, bw = 0.38f, bh = 0.07f;
    if (g_snap.pedestrian_pending) {
        glColor3f(0.20f, 0.40f, 0.70f);
        draw_rect(bx, by, bw, bh);
        glColor3f(COL_TEXT);
        draw_text(bx + 0.02f, by + 0.02f, "PED: PENDING",
                  GLUT_BITMAP_HELVETICA_12);
    } else if (g_snap.pedestrian_active) {
        glColor3f(COL_PED);
        draw_rect(bx, by, bw, bh);
        glColor3f(0.05f, 0.05f, 0.05f);
        draw_text(bx + 0.02f, by + 0.02f, "PED: CROSSING",
                  GLUT_BITMAP_HELVETICA_12);
    }
}

/* ── Event log ───────────────────────────────────────────────── */
static void draw_event_log(void)
{
    float px = -0.92f, py = -0.98f, pw = 1.84f, ph = 0.34f;
    glColor3f(0.12f, 0.12f, 0.16f);
    draw_rect(px, py, pw, ph);

    glColor3f(0.40f, 0.40f, 0.50f);
    glLineWidth(1.0f);
    glBegin(GL_LINE_LOOP);
    glVertex2f(px,      py);
    glVertex2f(px + pw, py);
    glVertex2f(px + pw, py + ph);
    glVertex2f(px,      py + ph);
    glEnd();

    glColor3f(0.60f, 0.60f, 0.65f);
    draw_text(px + 0.02f, py + ph - 0.04f,
              "Recent Events:", GLUT_BITMAP_HELVETICA_12);

    float line_y = py + ph - 0.09f;
    for (int i = g_event_count - 1; i >= 0; i--) {
        int idx = (g_event_head + i) % MAX_EVENTS;
        glColor3f(0.80f, 0.90f, 0.80f);
        draw_text(px + 0.04f, line_y, g_events[idx],
                  GLUT_BITMAP_HELVETICA_12);
        line_y -= 0.045f;
    }
}

/* ── Display callback ────────────────────────────────────────── */
static void display(void)
{
    glClearColor(COL_BG_R, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    float base_y = -0.30f;
    draw_traffic_light(-0.72f, base_y, g_snap.light_state[WEST],  "WEST");
    draw_traffic_light( 0.72f, base_y, g_snap.light_state[EAST],  "EAST");
    draw_traffic_light(-0.20f,  0.00f, g_snap.light_state[NORTH], "NORTH");
    draw_traffic_light( 0.20f, -0.70f, g_snap.light_state[SOUTH], "SOUTH");

    /* Intersection box */
    glColor3f(0.22f, 0.22f, 0.26f);
    draw_rect(-0.18f, -0.28f, 0.36f, 0.36f);

    /* Road lines */
    glColor3f(0.50f, 0.50f, 0.55f);
    glLineWidth(1.0f);
    glBegin(GL_LINES);
    glVertex2f(-1.0f,  0.0f); glVertex2f(-0.18f,  0.0f);
    glVertex2f( 0.18f, 0.0f); glVertex2f( 1.0f,   0.0f);
    glVertex2f( 0.0f,  1.0f); glVertex2f( 0.0f,   0.08f);
    glVertex2f( 0.0f, -0.28f);glVertex2f( 0.0f,  -1.0f);
    glEnd();

    draw_info_panel();
    draw_emergency_banner();
    draw_pedestrian_banner();
    draw_event_log();

    glColor3f(0.70f, 0.85f, 1.0f);
    draw_text_centred(0.0f, 0.91f,
                      "Traffic Light Control System  -  ENCS4330",
                      GLUT_BITMAP_HELVETICA_18);

    glutSwapBuffers();
}

/* ── Timer callback ──────────────────────────────────────────── */
static void timer_callback(int val)
{
    (void)val;

    if (g_shm) {
        sem_lock_mon();
        memcpy(&g_snap, g_shm, sizeof(SharedState));
        sem_unlock_mon();

        if (g_snap.current_phase != g_last_phase) {
            char evbuf[128];
            time_t now = time(NULL);
            struct tm *t = localtime(&now);
            snprintf(evbuf, sizeof(evbuf), "[%02d:%02d:%02d] Phase -> %s",
                     t->tm_hour, t->tm_min, t->tm_sec,
                     phase_name(g_snap.current_phase));
            push_event(evbuf);
            g_last_phase = g_snap.current_phase;
        }

        if (g_snap.shutdown) {
            if (g_shm) shmdt(g_shm);
            exit(0);   /* ✅ بدل glutLeaveMainLoop */
        }
    }

    glutPostRedisplay();
    glutTimerFunc(REFRESH_MS, timer_callback, 0);
}

/* ── IPC setup ───────────────────────────────────────────────── */
static int setup_ipc(void)
{
    g_shmid = shmget(SHM_KEY, sizeof(SharedState), 0666);
    if (g_shmid < 0) { perror("[MONITOR] shmget"); return -1; }

    g_shm = (SharedState *) shmat(g_shmid, NULL, SHM_RDONLY);
    if (g_shm == (void*)-1) {
        perror("[MONITOR] shmat");
        g_shm = NULL;
        return -1;
    }

    g_semid = semget(SEM_KEY, 1, 0666);
    if (g_semid < 0) { perror("[MONITOR] semget"); return -1; }

    g_mqid = msgget(MQ_KEY, 0666);
    if (g_mqid < 0)
        fprintf(stderr, "[MONITOR] msgget failed – logging disabled\n");

    return 0;
}

/* ── Keyboard ────────────────────────────────────────────────── */
static void keyboard_cb(unsigned char key, int x, int y)
{
    (void)x; (void)y;
    char buf[128];
    time_t now = time(NULL);
    struct tm *t = localtime(&now);

    switch (key) {
        case 'q': case 'Q': case 27:
            if (g_shm) shmdt(g_shm);
            exit(0);   /* ✅ بدل glutLeaveMainLoop */

        case 'n':
            snprintf(buf, sizeof(buf),
                     "[%02d:%02d:%02d] Vehicle detected: NORTH",
                     t->tm_hour, t->tm_min, t->tm_sec);
            push_event(buf);
            if (g_mqid >= 0) log_send(g_mqid, LOG_EVENT, buf);
            break;
        case 's':
            snprintf(buf, sizeof(buf),
                     "[%02d:%02d:%02d] Vehicle detected: SOUTH",
                     t->tm_hour, t->tm_min, t->tm_sec);
            push_event(buf);
            if (g_mqid >= 0) log_send(g_mqid, LOG_EVENT, buf);
            break;
        case 'e':
            snprintf(buf, sizeof(buf),
                     "[%02d:%02d:%02d] Vehicle detected: EAST",
                     t->tm_hour, t->tm_min, t->tm_sec);
            push_event(buf);
            if (g_mqid >= 0) log_send(g_mqid, LOG_EVENT, buf);
            break;
        case 'w':
            snprintf(buf, sizeof(buf),
                     "[%02d:%02d:%02d] Vehicle detected: WEST",
                     t->tm_hour, t->tm_min, t->tm_sec);
            push_event(buf);
            if (g_mqid >= 0) log_send(g_mqid, LOG_EVENT, buf);
            break;
        case 'p':
            snprintf(buf, sizeof(buf),
                     "[%02d:%02d:%02d] Pedestrian crossing requested",
                     t->tm_hour, t->tm_min, t->tm_sec);
            push_event(buf);
            if (g_mqid >= 0) log_send(g_mqid, LOG_EVENT, buf);
            break;
        case '!':
            snprintf(buf, sizeof(buf),
                     "[%02d:%02d:%02d] Emergency vehicle detected!",
                     t->tm_hour, t->tm_min, t->tm_sec);
            push_event(buf);
            if (g_mqid >= 0) log_send(g_mqid, LOG_SAFETY, buf);
            break;
    }
    glutPostRedisplay();
}

/* ── Entry point ─────────────────────────────────────────────── */
void run_display(void)
{
    if (setup_ipc() < 0) {
        fprintf(stderr, "[MONITOR] IPC not available – demo mode.\n");
        memset(&g_snap, 0, sizeof(g_snap));
        g_snap.light_state[NORTH] = GREEN;
        g_snap.light_state[SOUTH] = GREEN;
        g_snap.light_state[EAST]  = RED;
        g_snap.light_state[WEST]  = RED;
        g_snap.current_phase      = PHASE_NS_GREEN;
        g_snap.countdown          = 8;
    }

    push_event("System started");

    int argc = 0;
    glutInit(&argc, NULL);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WIN_W, WIN_H);
    glutInitWindowPosition(100, 50);
    glutCreateWindow("Traffic Light Monitor  -  ENCS4330");

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(-1.0, 1.0, -1.0, 1.0);
    glMatrixMode(GL_MODELVIEW);

    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard_cb);
    glutTimerFunc(REFRESH_MS, timer_callback, 0);

    printf("[MONITOR] Keys: n/s/e/w=vehicle  p=ped  !=emergency  q=quit\n");

    glutMainLoop();
}

#ifdef MONITOR_STANDALONE
int main(void)
{
    run_display();
    return 0;
}
#endif