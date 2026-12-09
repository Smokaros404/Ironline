#include "map.h"
#include <math.h>
#include <string.h>

/* '#' brick wall, '%' metal wall, '.' floor, 'L' floor with a ceiling lamp.
 * Every row is MAP_W characters wide (checked at start-up). */
const char *const MAP_ROWS[MAP_H] = {
    "####################",
    "#........#.........#",
    "#...L....#....%....#",
    "#...##...#.........#",
    "#...##.............#",
    "#.......####.......#",
    "#....%..........#..#",
    "#....L.....#.......#",
    "###.###.....#..%...#",
    "#.........#....L...#",
    "#.....%............#",
    "#.........###..L...#",
    "#...........#......#",
    "#.##.........%.....#",
    "#.##.......#.......#",
    "#..........#.......#",
    "#....%....L...###..#",
    "#...............#..#",
    "#..%...........%...#",
    "####################",
};

static void bake_light(Map *m) {
    /* Low ambient plus a soft pool of light around each lamp. */
    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++) {
            float v = 0.40f;
            for (int ly = 0; ly < MAP_H; ly++)
                for (int lx = 0; lx < MAP_W; lx++) {
                    if (!m->lamp[ly][lx]) continue;
                    float dx = (float)(x - lx), dy = (float)(y - ly);
                    float dist = sqrtf(dx * dx + dy * dy);
                    if (dist < 7.5f) {
                        float k = 1.0f - dist / 7.5f;
                        v += 0.85f * k;
                    }
                }
            if (v > 1.0f) v = 1.0f;
            m->light[y][x] = (uint16_t)(v * 256.0f);
        }
}

void map_load(Map *m, const char *const rows[MAP_H]) {
    memset(m, 0, sizeof *m);
    for (int y = 0; y < MAP_H; y++) {
        size_t len = strlen(rows[y]);
        for (int x = 0; x < MAP_W; x++) {
            char c = (size_t)x < len ? rows[y][x] : '#';
            if (c == '#') m->cells[y][x] = TILE_BRICK;
            else if (c == '%') m->cells[y][x] = TILE_METAL;
            else if (c == 'L') m->lamp[y][x] = 1;
        }
    }
    bake_light(m);
}

int map_tile(const Map *m, int x, int y) {
    if (x < 0 || y < 0 || x >= MAP_W || y >= MAP_H) return TILE_BRICK;
    return m->cells[y][x];
}

bool map_solid_at(const Map *m, float x, float y) {
    return map_tile(m, (int)floorf(x), (int)floorf(y)) != TILE_EMPTY;
}

bool map_blocked(const Map *m, float x, float y, float r) {
    return map_solid_at(m, x - r, y - r) || map_solid_at(m, x + r, y - r) ||
           map_solid_at(m, x - r, y + r) || map_solid_at(m, x + r, y + r);
}

bool map_line_clear(const Map *m, float x0, float y0, float x1, float y1) {
    float dx = x1 - x0, dy = y1 - y0;
    float len = sqrtf(dx * dx + dy * dy);
    int steps = (int)(len / 0.15f);
    for (int i = 1; i < steps; i++) {
        float t = (float)i / (float)steps;
        if (map_solid_at(m, x0 + dx * t, y0 + dy * t)) return false;
    }
    return true;
}

RayHit map_cast(const Map *m, float ox, float oy, float dx, float dy) {
    RayHit h;
    memset(&h, 0, sizeof h);
    h.dist = 1e9f;
    int mx = (int)floorf(ox), my = (int)floorf(oy);
    float ddx = (fabsf(dx) < 1e-6f) ? 1e30f : fabsf(1.0f / dx);
    float ddy = (fabsf(dy) < 1e-6f) ? 1e30f : fabsf(1.0f / dy);
    int sx, sy;
    float sdx, sdy;
    if (dx < 0.0f) { sx = -1; sdx = (ox - (float)mx) * ddx; }
    else           { sx =  1; sdx = ((float)mx + 1.0f - ox) * ddx; }
    if (dy < 0.0f) { sy = -1; sdy = (oy - (float)my) * ddy; }
    else           { sy =  1; sdy = ((float)my + 1.0f - oy) * ddy; }

    for (int i = 0; i < 128; i++) {
        int side, prev_x = mx, prev_y = my;
        float dist;
        if (sdx < sdy) { dist = sdx; sdx += ddx; mx += sx; side = 0; }
        else           { dist = sdy; sdy += ddy; my += sy; side = 1; }
        int t = map_tile(m, mx, my);
        if (t != TILE_EMPTY) {
            float wx = (side == 0) ? (oy + dist * dy) : (ox + dist * dx);
            h.dist = dist;
            h.tile = t;
            h.side = side;
            h.wallx = wx - floorf(wx);
            h.lx = prev_x;
            h.ly = prev_y;
            return h;
        }
    }
    return h;
}
