/* Minimal stand-in for libctru's <3ds.h>, declaring only the calls
 * ctr_main.c uses. It exists so the platform file can be syntax-checked on a
 * host without devkitARM. It is not a substitute for the real headers. */
#ifndef STUB_3DS_H
#define STUB_3DS_H
#include <stdbool.h>
#include <stdint.h>

typedef uint8_t  u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int16_t  s16;
typedef u32      Result;

typedef struct { u16 px, py; } touchPosition;
typedef struct { s16 dx, dy; } circlePosition;

typedef enum { GFX_TOP = 0, GFX_BOTTOM = 1 } gfxScreen_t;
typedef enum { GFX_LEFT = 0, GFX_RIGHT = 1 } gfx3dSide_t;

void   gfxInitDefault(void);
void   gfxExit(void);
void   gfxSet3D(bool enable);
u8    *gfxGetFramebuffer(gfxScreen_t screen, gfx3dSide_t side, u16 *width, u16 *height);
void   gfxFlushBuffers(void);
void   gfxSwapBuffers(void);
void   gspWaitForVBlank(void);

void   hidScanInput(void);
u32    hidKeysDown(void);
u32    hidKeysHeld(void);
void   hidCircleRead(circlePosition *pos);
void   hidTouchRead(touchPosition *pos);

bool   aptMainLoop(void);
#endif
