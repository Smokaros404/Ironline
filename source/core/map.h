/* Grid map, DDA ray casting, lamps, baked lighting and collision queries. */
#ifndef IRONLINE_MAP_H
#define IRONLINE_MAP_H

#include <stdbool.h>
#include <stdint.h>

#define MAP_W 20
#define MAP_H 20

enum { TILE_EMPTY = 0, TILE_BRICK = 1, TILE_METAL = 2 };

typedef struct {
    uint8_t  cells[MAP_H][MAP_W];
    uint8_t  lamp[MAP_H][MAP_W];    /* ceiling light above this floor tile */
    uint16_t light[MAP_H][MAP_W];   /* baked brightness, 0..256 */
} Map;

typedef struct {
    float dist;    /* distance along a unit-length ray, in tiles */
    int   tile;    /* tile type that was hit */
    int   side;    /* 0 = east/west face, 1 = north/south face */
    float wallx;   /* 0..1 position across the hit face, for texturing */
    int   lx, ly;  /* last open tile before the hit, used for lighting */
} RayHit;

extern const char *const MAP_ROWS[MAP_H];

void   map_load(Map *m, const char *const rows[MAP_H]);
int    map_tile(const Map *m, int x, int y);
bool   map_solid_at(const Map *m, float x, float y);
bool   map_blocked(const Map *m, float x, float y, float radius);
bool   map_line_clear(const Map *m, float x0, float y0, float x1, float y1);
RayHit map_cast(const Map *m, float ox, float oy, float dx, float dy);

#endif
