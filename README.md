# UNDERFALL (C++ Win32 Edition)

An Undertale-inspired bullet-hell RPG rewritten in **C++17** using the native **Windows API** (`Win32` windowing, double-buffered `32-bit DIBSection` / `GDI` rendering, and a real-time `waveOut` chiptune synthesizer) — zero external libraries required.

## Download & Play (Windows)

Download **`underfall.exe`** directly from the [Latest Release](https://github.com/Pulpin01/Videogame-Project-final/releases/latest) (standalone executable — no compiler or extra DLLs required) and double-click to play!

## Features

- **3 Playable Levels & Boss Guardians**
  - **Level 1: Whispering Ruins** — Guardian: *Vesper, Gatekeeper*
  - **Level 2: Frostcore Cavern** — Guardian: *Commander Cryo*
  - **Level 3: The Obsidian Throne** — Guardian: *King Malakor*
- **Undertale-Style Combat & Mercy**
  - Choose between **FIGHT**, **ACT**, **ITEM**, and **MERCY** each turn (keyboard or mouse click).
  - Timing-based **multi-bar attack meter** whose hit count, speed, and slash animation vary by equipped weapon.
  - **Overworld First Strike (`F`)**: Swing your equipped weapon in the overworld to initiate battle with bonus ambush damage.
  - **Quick Weapon Swap (`Q`)**: Cycle through owned weapons in the overworld or mid-battle.
- **SOUL Modes & Colored Bullet Rules**
  - **Red SOUL**: Free 8-way movement inside the battle box.
  - **Blue SOUL**: Gravity applies — move left/right and jump with `W` / `Up`.
  - **White Bullets**: Standard projectiles — dodge them.
  - **Cyan / Blue Bullets**: Stand completely still to pass safely.
  - **Orange Bullets**: Keep moving to pass safely.
  - **Green Bullets**: Touch to recover HP.
- **Progression, Gear & Shops**
  - Both defeating and sparing monsters grant **EXP** and **Gold** (up to LV 20).
  - **6 Weapons**, **4 Armors**, and **5 Consumables** found in chests or bought from the in-game **Snacks** and **Weapons** shop tabs (`C` / `Tab`).
  - **SAVE Stars** fully restore HP and save your progress to `underfall_save.dat`.
  - **3 Route Endings**: *True Mercy (Pacifist)*, *Iron Conqueror (No Mercy)*, and *Balanced Traveler (Neutral)*.
- **Synthesized Chiptune Audio**
  - Built-in real-time `waveOut` synthesizer generating 5 chiptune music tracks (`ruins`, `cavern`, `throne`, `battle`, `boss`) and 14 retro sound effects with mute toggle (`M`).

## Controls

| Key | Action |
| --- | --- |
| `WASD` / `Arrow Keys` | Walk in overworld, navigate menus, dodge bullets (`W` / `Up` jumps in Blue SOUL mode) |
| `E` / `Enter` / `Space` | Interact, confirm, advance dialogue, lock `FIGHT` timing bars |
| `F` | Overworld weapon slash (First-Strike bonus on enemies) |
| `Q` | Cycle equipped weapon (overworld and battle) |
| `C` / `Tab` | Open Stats, Items, Gear & Shop menu |
| `X` / `Shift` | Back / Cancel, fast-forward dialogue, or hold for slow micro-dodging |
| `M` | Toggle sound on/off |
| `H` / `F1` | Toggle in-game Help screen |

## Project Structure

```text
.
├── CMakeLists.txt
├── build.bat
└── src/
    ├── main.cpp       # Win32 window, message loop, and frame timing
    ├── renderer.hpp/cpp # 800x600 double-buffered DIBSection & GDI renderer
    ├── audio.hpp/cpp    # Real-time waveOut chiptune BGM & SFX synthesizer
    ├── data.hpp/cpp     # Items, enemies, bosses, level maps, and XP/stat formulas
    ├── sprites.hpp/cpp  # Procedural sprites for player, NPCs, SOULs, and monsters
    ├── player.hpp       # Player stats, inventory, weapon cycling, and level-ups
    ├── battle.hpp/cpp   # Turn-based battle engine, attack bars, and 24 bullet patterns
    └── game.hpp/cpp     # Overworld loop, collision, dialogue, shops, save/load, and endings
```

## Building & Running (Windows)

### Option 1: `build.bat` (MinGW-w64 `g++`)
```bat
build.bat
underfall.exe
```

### Option 2: Direct `g++` command
```bat
g++ -std=c++17 -O2 -Wall -Wextra -static -mwindows src/main.cpp src/renderer.cpp src/audio.cpp src/data.cpp src/sprites.cpp src/battle.cpp src/game.cpp -lgdi32 -luser32 -lwinmm -o underfall.exe
```

### Option 3: CMake (MinGW or MSVC)
```bat
cmake -B build
cmake --build build --config Release
```
