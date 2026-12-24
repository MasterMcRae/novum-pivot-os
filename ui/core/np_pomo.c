/** Pomodoro state machine: pure C, no LVGL, no clock — the caller feeds seconds. */
#include "../core.h"
#include <stdio.h>
#include <string.h>

void np_pomo_init(np_pomo_t *p)
{
    memset(p, 0, sizeof(*p));
    p->work_s = 25 * 60;
    p->short_s = 5 * 60;
    p->long_s = 15 * 60;
    p->left = p->work_s;
    p->phase = NP_POMO_WORK;
}

int np_pomo_total(const np_pomo_t *p)
{
    switch (p->phase) {
    case NP_POMO_WORK:  return p->work_s;
    case NP_POMO_SHORT: return p->short_s;
    default:            return p->long_s;
    }
}

static void enter(np_pomo_t *p, int phase)
{
    p->phase = phase;
    p->left = np_pomo_total(p);
    p->running = false;
}

void np_pomo_start(np_pomo_t *p) { if (p->left > 0) p->running = true; }
void np_pomo_pause(np_pomo_t *p) { p->running = false; }

void np_pomo_toggle(np_pomo_t *p)
{
    if (p->running) np_pomo_pause(p);
    else np_pomo_start(p);
}

void np_pomo_reset(np_pomo_t *p)
{
    p->left = np_pomo_total(p);
    p->running = false;
}

/* Called once per second while running. Returns true on the second the phase
 * ended, so the UI can chime / flash; the machine has already moved on. */
bool np_pomo_tick(np_pomo_t *p)
{
    if (!p->running) return false;
    if (p->left > 0) {
        p->left--;
        if (p->left > 0) return false;      /* still inside this phase */
    }

    /* phase finished */
    if (p->phase == NP_POMO_WORK) {
        p->done++;
        enter(p, (p->done % 4 == 0) ? NP_POMO_LONG : NP_POMO_SHORT);
    } else {
        enter(p, NP_POMO_WORK);
    }
    p->running = true;                 /* auto-continue the cycle */
    return true;
}

void np_pomo_skip(np_pomo_t *p)
{
    if (p->phase == NP_POMO_WORK) {
        p->done++;
        enter(p, (p->done % 4 == 0) ? NP_POMO_LONG : NP_POMO_SHORT);
    } else {
        enter(p, NP_POMO_WORK);
    }
}

const char *np_pomo_phase_name(int phase)
{
    switch (phase) {
    case NP_POMO_WORK:  return "Focus";
    case NP_POMO_SHORT: return "Short break";
    default:            return "Long break";
    }
}

/* hh:mm for the big label */
void np_pomo_clock(char *out, size_t n, int sec)
{
    if (sec < 0) sec = 0;
    snprintf(out, n, "%02d:%02d", sec / 60, sec % 60);
}
