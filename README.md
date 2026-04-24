# wolf3d

A first-person raycasting game inspired by Wolfenstein 3D, written in C with
[CSFML](https://www.sfml-dev.org/download/csfml/).

## Features

- Raycasting engine with textured walls, floors, and ceilings
- Distance-based shading and a flashlight cone (toggle with `F`)
- Billboard sprites with per-column depth sorting against the wall z-buffer
- Enemies with simple AI (idle / chase / attack / dying)
- Animated doors (press `E` to open)
- Plain-text map format (see `maps/level1.map`)
- Main menu, pause, game-over, win screens
- Settings: SFX / music volume, resolution, fullscreen
- Binary save / load (`Tab` during play, "Continue" from menu)
- HUD (health, ammo, score, keys), minimap (`M` to toggle)
- Independently-framerate animations driven by `sfClock`
- Procedural wall / floor / ceiling / sprite textures generated at startup —
  the repository ships with **no binary assets by default** so the whole game
  fits in a few dozen kilobytes.

## Build

Requires [CSFML](https://www.sfml-dev.org/download/csfml/) (brings SFML as
a dependency).

### macOS

```
brew install csfml
make
```

### Debian / Ubuntu

```
sudo apt install libcsfml-dev
make
```

### Arch

```
sudo pacman -S csfml
make
```

Make targets: `all`, `re`, `clean`, `fclean`.

## Run

```
./wolf3d
```

## Controls

| Key                  | Action                           |
|----------------------|----------------------------------|
| Z / Q / S / D        | Move / strafe (AZERTY layout)    |
| Left / Right arrows  | Turn camera                      |
| Up / Down arrows     | Move forward / back              |
| Page Up / Page Down  | Look up / down (pitch)           |
| Mouse                | Look (opt-in — see note below)   |
| Left click / Space   | Fire                             |
| E                    | Open door / use key on locked door |
| F                    | Toggle flashlight                |
| M                    | Toggle minimap                   |
| Tab                  | Quick save                       |
| Esc                  | Pause (in game) / quit (in menu) |
| Return               | Confirm menu selection           |

Walking over a key or medkit picks it up automatically — keys open the
locked doors marked **`d`** on the minimap (yellow). Medkits restore
30 HP if you're not at full health.

**Mouse look is off by default.** On macOS — especially with the built-in
trackpad — the OS doesn't reliably honour the cursor warp that relative mouse
look relies on, which makes the camera spin. Turn it on from *Settings →
Mouse Look* if you're on a platform with a real mouse where it works; keyboard
rotation (Left / Right arrows) is always available.

## Map format

The first line is `WIDTH HEIGHT`. Every subsequent line is one row of the grid:

| Char        | Meaning                            |
|-------------|------------------------------------|
| `.` / space | Empty walkable tile                |
| `1` or `#`  | Brick wall (height 1)              |
| `2`         | Stone wall (height 1)              |
| `3`         | Wood wall (height 1)               |
| `4`         | Metal wall (height 1)              |
| `!`         | Tall brick wall (height 2)         |
| `@`         | Tall stone wall (height 2)         |
| `^`         | Extra-tall column (height 3)       |
| `D`         | Door (unlocked)                    |
| `d`         | Door (locked — needs a key)        |
| `X`         | Exit tile (win condition)          |
| `P`         | Player start position              |
| `G`         | Grunt enemy spawn                  |
| `g`         | Dog enemy spawn                    |
| `B`         | Barrel (static sprite)             |
| `L`         | Lamp (static sprite)               |
| `K`         | Key pickup                         |
| `M`         | Medkit pickup                      |

Extra maps can be dropped into `maps/` and loaded by changing
the `maps/level1.map` path in `src/game.c` (left intentionally
hardcoded to keep the scope tight).

## Optional assets

Sound effects and music are loaded at startup if the following files exist:

```
assets/sounds/shoot.wav
assets/sounds/hurt.wav
assets/sounds/pickup.wav
assets/sounds/door.wav
assets/sounds/menu.wav
assets/music/theme.ogg
```

If any of these are missing, the game runs silently for that channel. Drop
CC0 assets from sites like [OpenGameArt](https://opengameart.org/) into the
paths above to add sound.

## Exit codes

- `0` — normal exit.
- `84` — initialisation error (missing map file, failed window creation,
  texture allocation failure, etc.). Error messages are written to `stderr`.

## Layout

```
include/   headers
src/       source files (main, game, raycast, render, sprite, ...)
maps/      level files
assets/    optional sound / music
saves/     created at runtime for save files
```
