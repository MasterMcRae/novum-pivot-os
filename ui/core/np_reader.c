/**
 * Reader core: split UTF-8 text into pages that fit a fixed character grid.
 * CJK counts as one cell, ASCII as half a cell pair (two per cell), which is
 * close enough for a monospaced-ish 320 px page at 14 px.
 */
#include "../core.h"
#include <string.h>

int np_reader_chars_per_line(int font_px)
{
    if (font_px <= 12) return 22;
    if (font_px <= 14) return 19;
    return 16;
}

int np_reader_lines_per_page(void) { return 8; }

static int cell_width(unsigned char c)
{
    /* UTF-8 lead byte >= 0xE0 => 3-byte CJK, full cell. ASCII is half. */
    if (c >= 0xE0) return 2;
    if (c >= 0xC0) return 1;         /* 2-byte latin: treat as narrow */
    return 1;
}

/* fill `out` with one page of text, return bytes consumed */
int np_reader_page(const char *text, int from, int font_px, char *out, size_t n, int *used_lines)
{
    int cols = np_reader_chars_per_line(font_px) * 2;   /* in half-cells */
    int rows = np_reader_lines_per_page();
    int col = 0, line = 0;
    size_t o = 0;
    int i = from;

    if (!text) { if (n) out[0] = 0; if (used_lines) *used_lines = 0; return from; }

    while (text[i]) {
        unsigned char c = (unsigned char)text[i];
        if (c == '\n') {
            if (o + 1 < n) out[o++] = '\n';
            i++; line++; col = 0;
            if (line >= rows) break;
            continue;
        }
        if (c == '\r') { i++; continue; }
        int w = cell_width(c);
        if (col + w > cols) {                       /* soft wrap */
            if (o + 1 < n) out[o++] = '\n';
            line++; col = 0;
            if (line >= rows) break;
        }
        int step = c >= 0xF0 ? 4 : (c >= 0xE0 ? 3 : (c >= 0xC0 ? 2 : 1));
        if (o + (size_t)step < n) { memcpy(out + o, text + i, (size_t)step); o += (size_t)step; }
        else break;
        i += step;
        col += w;
        if (line >= rows) break;
    }
    out[o] = 0;
    if (used_lines) *used_lines = line + 1;
    return i;
}

int np_reader_pages(const char *text, int font_px)
{
    if (!text) return 1;
    int pages = 1, i = 0;
    char tmp[1200];
    while (text[i]) {
        int next = np_reader_page(text, i, font_px, tmp, sizeof(tmp), 0);
        if (next <= i) break;
        i = next;
        if (text[i]) pages++;
    }
    return pages;
}

int np_reader_percent(int page, int pages)
{
    if (pages <= 1) return 100;
    int p = (page * 100) / pages;
    return p > 100 ? 100 : p;
}
