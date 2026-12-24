/**
 * Board profile — the V1 device described by boards/v1_s3/board.json.
 * Firmware never hardcodes a pin: everything comes from here.
 */
#pragma once
#include <stdint.h>
#include <stdbool.h>

typedef struct {
    struct { int d0, d1, d2, d3, d4, d5, d6, d7, wr, cs, dc, rst, bl; } lcd;
    struct { int sda, scl; uint32_t hz; } i2c;
    struct { int int_pin, rst; uint16_t addr; } touch;
    struct { int bclk, ws, dout, din; } i2s;
    struct { int clk, cmd, d0; } sd;
    struct { int boot, user; } key;
    int rgb_led;
    uint16_t width, height;
    uint32_t pclk_hz;
    bool invert;
    const char *board_id;
} np_board_t;

/** Parse the embedded board.json. Returns false if the profile is malformed. */
bool np_board_load(np_board_t *out);
