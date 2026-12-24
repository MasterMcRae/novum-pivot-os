#include "../core.h"
#include <string.h>
#include <stdio.h>

void np_todo_init(np_todo_t *t)
{
    memset(t, 0, sizeof(*t));
    const char *seed[] = {
        "Flash the V1 board",
        "Calibrate GT911 rotation",
        "Write the D2 roadmap",
        "Order the 3.5 inch panels",
    };
    for (int i = 0; i < 4; i++) np_todo_add(t, seed[i]);
    t->it[0].done = true;
    t->it[2].done = true;
}

int np_todo_add(np_todo_t *t, const char *txt)
{
    if (!txt || !txt[0] || t->n >= NP_TODO_MAX) return -1;
    int i = t->n++;
    snprintf(t->it[i].text, sizeof(t->it[i].text), "%s", txt);
    t->it[i].done = false;
    return i;
}

void np_todo_toggle(np_todo_t *t, int i)
{
    if (i < 0 || i >= t->n) return;
    t->it[i].done = !t->it[i].done;
}

int np_todo_left(const np_todo_t *t)
{
    int n = 0;
    for (int i = 0; i < t->n; i++) if (!t->it[i].done) n++;
    return n;
}
