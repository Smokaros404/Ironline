<img width="480" height="566" alt="06_cheat_menu_console" src="https://github.com/user-attachments/assets/e46d3148-1242-42df-aa3d-7375887290b8" /><img width="480" height="566" alt="01_spawn_console" src="https://github.com/user-attachments/assets/45765c9e-5c6b-4a63-bfac-b543db067e51" />
<img width="480" height="566" alt="03_firing_smg_console" src="https://github.com/user-attachments/assets/9625939a-06f5-4984-8e8f-6f3b5f35b48a" /><img width="480" height="566" alt="07_cheats_firing_console" src="https://github.com/user-attachments/assets/fffc9a38-572e-41ea-a706-c7fd1e553e11" />


# Iron Line: a dual-screen 3DS shooter

An original first-person skirmish shooter for the Nintendo 3DS, built in the spirit of AssaultCube. It contains none of AssaultCube's code, textures or models. Everything is written from scratch, and every texture is generated in code at start-up.

## Screens

- **Top screen (400x240):** lit 3D view with brick and metal walls, a textured floor and ceiling with ceiling lamps, distance fog, animated bots with outlines and corpses, bullet holes, blood and dust particles, tracers, a shaded gun model with hands, a HUD, and a vignette that flashes red when you take damage.
- **Bottom screen (320x240):** minimap with an 8-tile radar range, RELOAD and FIRE buttons, a MENU button, HP and ammo, a five-slot touch gun inventory showing each weapon's ammo, and a drag-to-look area. When the cheat menu is open, the bottom screen becomes the cheat panel.

## Controls

| Input | Action |
| --- | --- |
| Stylus drag on empty bottom-screen space | Look. Horizontal turns, vertical tilts the horizon |
| Tap inventory slot 1 to 5 | Equip that weapon |
| Hold FIRE (touch) or A | Fire |
| RELOAD (touch) or X | Reload |
| MENU (touch) or SELECT | Open or close the cheat menu |
| Circle pad | Move and strafe |
| D-pad left / right | Turn |
| D-pad up / down | Look up / down |
| L / R | Previous / next weapon |
| START | Quit |

## Cheat menu

Opening the menu pauses the game. The bottom screen lists these toggles:

- **God mode:** bots can't hurt you.
- **Infinite ammo:** magazines never run down.
- **One-shot kill:** every hit is lethal.
- **Noclip:** walk through walls.
- **Speed x2:** double movement speed.
- **Freeze bots:** bots stop moving and shooting.
- **Rapid fire:** near-instant fire rate.
- **Reveal bots:** every living bot shows on the minimap, not just those in radar range.

It also has four one-shot actions: **Refill** (full ammo for every weapon), **Kill all** (doesn't add frags), **Respawn** (brings every bot back to its spawn), and **Heal**. While any cheat is on, the top screen shows a "CHEATS ON" tag.

## Building for hardware

1. Install devkitPro with devkitARM and libctru.
2. Run `make` in this folder. This produces `ironline.3dsx`.
3. Copy it to `/3ds/ironline/ironline.3dsx` on the SD card and start it from the Homebrew Launcher. Homebrew needs a 3DS running custom firmware.

## Desktop preview and speed check

- `make -f Makefile.host preview` builds the same core for your computer, plays a scripted session that includes opening the cheat menu, and writes the PNG screenshots to `screenshots/`. Each scene has a top screen, a bottom screen, and a `_console` composite that stacks them.
- `make -f Makefile.host bench` prints the rough per-frame cost on your computer.

## Layout

```
source/core/       shared game code: map and lighting, textures, game state, cheats,
                   bots, weapons, renderer, touch UI, font
source/platform/   3DS entry point (libctru HID, GSP framebuffers)
host/              desktop preview harness and speed check
tools/             PPM to PNG converter and console composite
tests/stub/        stand-in libctru header for syntax-checking the platform layer
screenshots/       preview renders
```

## Status and limits

- **Not yet run on a real 3DS or in an emulator.** The devkitARM toolchain wasn't available when this was built, so the 3DS binary hasn't been compiled. `source/platform/ctr_main.c` was syntax-checked against a stub header only. The framebuffer layout follows the standard rotated BGR8 format, but it needs a hardware test.
- **Frame rate on the 3DS is unknown.** The floor, ceiling and wall passes each run per pixel every frame, which is expensive for a 268 MHz ARM11. The host benchmark is a rough guide only. If the 3DS is too slow, the first thing to try is rendering the floor and ceiling at half vertical resolution.
- **The screenshots come from the preview renderer.** They use the same core and the same screen sizes as the device, but they aren't captures from hardware or an emulator. Colours and text may look different on a real 3DS.
- **Look:** this is an original raycaster with generated textures, not a polygon engine like AssaultCube's and not an export of its art. It aims at a similar feel of lit, textured, busy surfaces, but it won't match the PC version pixel for pixel.
- **Not included:** multiple maps, pickups, audio, multiplayer, and smarter bot AI.
