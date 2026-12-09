/* Iron Line core: player, bots, weapons, cheats, effects and per-frame update.
 * Nothing in this module depends on libctru, so the same code runs on the
 * 3DS and in the desktop preview. */
#ifndef IRONLINE_GAME_H
#define IRONLINE_GAME_H

#include <stdbool.h>
#include <stdint.h>
#include "map.h"

#define TOP_W 400   /* 3DS top screen, landscape */
#define TOP_H 240
#define BOT_W 320   /* 3DS bottom touch screen */
#define BOT_H 240

#define IL_PI 3.14159265f
#define MAX_ENEMIES 6
#define WEAPON_COUNT 5
#define RADAR_RANGE 8.0f    /* tiles */
#define CHEAT_COUNT 8       /* toggles */
#define CHEAT_ACTIONS 4     /* one-shot actions */
#define MAX_PARTICLES 96
#define MAX_TRACERS 8
#define MAX_DECALS 24
#define TRACER_LIFE 0.07f   /* seconds */
#define DECAL_LIFE 4.0f

/* Button masks, numerically identical to libctru KEY_* bits. */
#define IK_A      (1u << 0)
#define IK_B      (1u << 1)
#define IK_SELECT (1u << 2)
#define IK_START  (1u << 3)
#define IK_DRIGHT (1u << 4)
#define IK_DLEFT  (1u << 5)
#define IK_DUP    (1u << 6)
#define IK_DDOWN  (1u << 7)
#define IK_R      (1u << 8)
#define IK_L      (1u << 9)
#define IK_X      (1u << 10)
#define IK_Y      (1u << 11)
#define IK_ZL     (1u << 14)
#define IK_ZR     (1u << 15)
#define IK_TOUCH  (1u << 20)

typedef enum { W_KNIFE = 0, W_PISTOL, W_SMG, W_SHOTGUN, W_RIFLE } WeaponId;

typedef struct {
    const char *name;
    int   damage;    /* per pellet */
    float rate;      /* seconds between shots */
    int   mag;       /* magazine size */
    int   reserve;   /* starting (and maximum) reserve ammo */
    float spread;    /* radians */
    float range;     /* tiles */
    float reload;    /* seconds */
    int   pellets;
    bool  melee;
} WeaponDef;

typedef struct {
    int   mag;
    int   reserve;
    float cooldown;
    float reload_left;
} WeaponState;

typedef struct {
    float x, y, angle;
    float pitch;          /* -1..1, shifts the horizon */
    int   hp;
    int   kills, deaths;
    int   current;        /* WeaponId of the held weapon */
    WeaponState weapons[WEAPON_COUNT];
    float flash;          /* muzzle flash timer */
    float hit_marker;     /* hit confirmation timer */
    float bob;            /* walk bob phase */
    float recoil;         /* 0..1 kick after a shot */
    float hurt;           /* > 0 right after a bot hits the player */
    float respawn;        /* > 0 while dead */
} Player;

typedef struct {
    float x, y, angle;
    float spawn_x, spawn_y;
    int   hp;
    bool  alive;
    float respawn;
    float fire_cd;
    float turn_timer;
    float flash;
    float anim;           /* walk cycle phase */
} Enemy;

/* Cheats. Toggles are flipped from the cheat menu and persist for the session. */
typedef struct {
    bool god;
    bool infinite_ammo;
    bool one_shot;
    bool noclip;
    bool fast;
    bool freeze_bots;
    bool rapid_fire;
    bool reveal_bots;
} Cheats;

typedef struct {
    float    x, y, z;
    float    vx, vy, vz;
    float    life;        /* > 0 while active */
    float    size;        /* world units */
    uint32_t color;
} Particle;

typedef struct { float x, y, life; } Tracer;  /* impact point in world space */
typedef struct { float x, y, life; } Decal;   /* bullet hole on a wall */

/* Touch state, owned by the UI layer. */
typedef struct {
    bool down;
    bool was_down;
    int  x, y;
    int  start_x, start_y;
    int  last_x, last_y;
    int  zone;             /* widget under the stylus when pressed */
    bool dragging_look;    /* this press started on empty space */
} Touch;

/* Per-frame intent, produced by ui_read_input(). */
typedef struct {
    float move_x, move_y;   /* -1..1, +y is forward */
    float turn;             /* D-pad turn, -1..1 */
    float look_dx, look_dy; /* camera deltas in pixels */
    bool  fire;
    bool  reload;
    int   next_weapon;      /* +1 / -1 edge events from L and R */
    int   select_slot;      /* -1 = none, else inventory slot tapped */
    bool  toggle_menu;      /* SELECT or the MENU button */
    int   cheat_toggle;     /* -1 = none, else 0..CHEAT_COUNT-1 */
    int   cheat_action;     /* -1 = none, else 0..CHEAT_ACTIONS-1 */
} Input;

/* Raw platform input for one frame. */
typedef struct {
    uint32_t keys_down;
    uint32_t keys_held;
    float    cpad_x, cpad_y; /* circle pad, -1..1 */
    bool     touch_on;
    int      tx, ty;         /* touch position, bottom screen pixels */
} RawInput;

typedef struct {
    Map      map;
    Player   player;
    Enemy    enemies[MAX_ENEMIES];
    Cheats   cheats;
    Particle particles[MAX_PARTICLES];
    int      particle_next;
    Tracer   tracers[MAX_TRACERS];
    int      tracer_next;
    Decal    decals[MAX_DECALS];
    int      decal_next;
    Touch    touch;
    Input    input;
    uint32_t rng;
    float    time;
    bool     menu_open;     /* cheat menu pauses the simulation */
} Game;

void game_init(Game *g, uint32_t seed);
void game_frame(Game *g, const RawInput *raw, float dt);
void game_debug_place(Game *g, float x, float y, float angle);

const WeaponDef *weapon_def(int idx);
const char *cheat_name(int idx);
bool cheat_on(const Game *g, int idx);
void weapon_ammo_text(const Game *g, int idx, char *buf, int n);

#endif
