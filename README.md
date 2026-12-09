<img width="400" height="240" alt="07_cheats_firing_top" src="https://github.com/user-attachments/assets/c7e3ea17-afd6-4169-80bf-f89cc001f103" />
<img width="480" height="566" alt="07_cheats_firing_console" src="https://github.com/user-attachments/assets/193616db-edda-41d9-9850-ca7a743ddea5" />
<img width="320" height="240" alt="07_cheats_firing_bottom" src="https://github.com/user-attachments/assets/5d7e731a-19eb-4a48-a2da-ef565fbb0323" />
<img width="400" height="240" alt="06_cheat_menu_top" src="https://github.com/user-attachments/assets/59824501-f6d7-479f-a68f-8721e777a662" />
<img width="480" height="566" alt="06_cheat_menu_console" src="https://github.com/user-attachments/assets/482de47e-a856-4abf-ab00-cd6bea24503e" />
<img width="320" height="240" alt="06_cheat_menu_bottom" src="https://github.com/user-attachments/assets/ac3aa2b1-0ba4-4ae4-b55f-a516910b4789" />
<img width="400" height="240" alt="05_inventory_rifle_top" src="https://github.com/user-attachments/assets/c7ca633b-030f-4ef0-9237-fca568bff8ef" />
<img width="480" height="566" alt="05_inventory_rifle_console" src="https://github.com/user-attachments/assets/ea0220b9-b1e9-4b5e-b1a4-2b578eb5f042" />
<img width="320" height="240" alt="05_inventory_rifle_bottom" src="https://github.com/user-attachments/assets/1ef9c440-9907-4747-a8e4-7de9c2e9fb7b" />
<img width="400" height="240" alt="04_minimap_radar_top" src="https://github.com/user-attachments/assets/23a9b4af-cc06-428b-8012-e82dd2e7dd12" />
<img width="480" height="566" alt="04_minimap_radar_console" src="https://github.com/user-attachments/assets/c1c55f7a-faee-4c4f-8496-3cfbeb097ae5" />
<img width="320" height="240" alt="04_minimap_radar_bottom" src="https://github.com/user-attachments/assets/afdd3b57-4525-4413-a88d-cc6ad8ef5ad9" />
<img width="400" height="240" alt="03_firing_smg_top" src="https://github.com/user-attachments/assets/dfc44e83-b76e-49ea-8a4f-da5a1189b896" />
<img width="480" height="566" alt="03_firing_smg_console" src="https://github.com/user-attachments/assets/4630b5da-3fc6-43ea-ab11-b3a7d63caadf" />
<img width="320" height="240" alt="03_firing_smg_bottom" src="https://github.com/user-attachments/assets/342eb074-4f09-480d-8ac6-6b51bc8f8eac" />
<img width="400" height="240" alt="02_stylus_look_top" src="https://github.com/user-attachments/assets/806bdb18-e38e-4afb-be10-c2807d2cf9be" />
<img width="480" height="566" alt="02_stylus_look_console" src="https://github.com/user-attachments/assets/baf9d269-c63b-4028-8b4f-fb1280893ac1" />
<img width="320" height="240" alt="02_stylus_look_bottom" src="https://github.com/user-attachments/assets/491a6e52-da42-4e89-ba95-e2f282905890" />
<img width="400" height="240" alt="01_spawn_top" src="https://github.com/user-attachments/assets/2de29b08-b77a-4cf4-a2fb-d7449f3a6a0d" />
<img width="480" height="566" alt="01_spawn_console" src="https://github.com/user-attachments/assets/cc09fcc7-2e57-443d-835b-2baa96bb0748" />
<img width="320" height="240" alt="01_spawn_bottom" src="https://github.com/user-attachments/assets/d04c8901-18e8-45a9-890b-1d9512c96b29" />
<img width="480" height="566" alt="07_cheats_firing_console" src="https://github.com/user-attachments/assets/e5c94dc8-2339-43fb-88a1-d0ced3435711" />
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
