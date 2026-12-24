/** Snake core: 16 x 18 grid, deterministic step function, no LVGL. */
#include "../core.h"
#include <stdint.h>
#include <string.h>

static uint32_t rng = 0x2F6E2B1u;

static int rnd(int n)
{
    rng = rng * 1664525u + 1013904223u;
    return (int)((rng >> 8) % (uint32_t)n);
}

static void place_food(np_snake_t *s)
{
    for (int tries = 0; tries < 400; tries++) {
        int x = rnd(NP_SNAKE_W), y = rnd(NP_SNAKE_H);
        bool busy = false;
        for (int i = 0; i < s->len; i++)
            if (s->body[i].x == x && s->body[i].y == y) { busy = true; break; }
        if (!busy) { s->food.x = x; s->food.y = y; return; }
    }
    s->food.x = -1;                     /* board full: win state */
    s->food.y = -1;
}

void np_snake_init(np_snake_t *s)
{
    memset(s, 0, sizeof(*s));
    s->len = 3;
    s->body[0] = (np_pt_t){8, 9};
    s->body[1] = (np_pt_t){7, 9};
    s->body[2] = (np_pt_t){6, 9};
    s->dir = NP_DIR_RIGHT;
    s->alive = true;
    place_food(s);
}

bool np_snake_set_dir(np_snake_t *s, int dir)
{
    if (!s->alive) return false;
    if (((s->dir + 2) % 4) == dir) return false;   /* no 180-degree reversal */
    s->dir = dir;
    return true;
}

static np_pt_t step_of(int dir)
{
    switch (dir) {
    case NP_DIR_UP:    return (np_pt_t){0, -1};
    case NP_DIR_DOWN:  return (np_pt_t){0, 1};
    case NP_DIR_LEFT:  return (np_pt_t){-1, 0};
    default:           return (np_pt_t){1, 0};
    }
}

bool np_snake_step(np_snake_t *s)
{
    if (!s->alive) return false;
    np_pt_t d = step_of(s->dir);
    np_pt_t head = {s->body[0].x + d.x, s->body[0].y + d.y};

    if (head.x < 0 || head.y < 0 || head.x >= NP_SNAKE_W || head.y >= NP_SNAKE_H) {
        s->alive = false;
        return false;
    }
    bool eating = (head.x == s->food.x && head.y == s->food.y);
    int limit = eating ? s->len : s->len - 1;      /* tail moves away unless growing */
    for (int i = 0; i < limit; i++)
        if (s->body[i].x == head.x && s->body[i].y == head.y) { s->alive = false; return false; }

    if (eating && s->len < NP_SNAKE_MAX) s->len++;
    for (int i = s->len - 1; i > 0; i--) s->body[i] = s->body[i - 1];
    s->body[0] = head;

    if (eating) {
        s->score += 10;
        s->eaten++;
        place_food(s);
    }
    return true;
}

bool np_snake_occupied(const np_snake_t *s, int x, int y)
{
    for (int i = 0; i < s->len; i++)
        if (s->body[i].x == x && s->body[i].y == y) return true;
    return false;
}

/* speed: ms per step, gets faster every 3 foods, floored at 90 ms */
int np_snake_speed_ms(const np_snake_t *s)
{
    int ms = 320 - s->eaten * 22;
    return ms < 90 ? 90 : ms;
}
