#pragma once
#include <stdint.h>
#include <string.h>

enum { WIDTH = 800, HEIGHT = 480 };
static uint16_t row[WIDTH];

static void init_bars(void) {
    static const uint16_t colors[] = {0xf800, 0x07e0, 0x001f, 0xffff, 0};
    for (int x = 0; x < WIDTH; ++x)
        row[x] = x < 4 || x >= WIDTH-4 ? 0xffff : colors[x / 160];
}

// The RGB driver requests whole rows. Draw a contrasting square at the last tap.
static void draw_rows(uint16_t *dst, int y, int count, uint32_t point) {
    int px = point & 65535, py = point >> 16;
    for (int i = 0; i < count; ++i, ++y, dst += WIDTH) {
        if (y < 4 || y >= HEIGHT-4) memset(dst, 0xff, sizeof row);
        else memcpy(dst, row, sizeof row);
        if (px < WIDTH && py < HEIGHT && y >= py-12 && y <= py+12) {
            for (int x = px-12; x <= px+12; ++x)
                if (x >= 0 && x < WIDTH)
                    dst[x] = x < px-8 || x > px+8 || y < py-8 || y > py+8 ? 0 : 0xffff;
        }
    }
}
