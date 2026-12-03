# UNDERFALL

An Undertale-inspired bullet-hell RPG built with HTML5 Canvas, CSS, and vanilla JavaScript — zero external dependencies and no build step required.

## Features

- **3 Playable Levels & Boss Guardians**
  - **Level 1: Whispering Ruins** — Guardian: *Vesper, Gatekeeper*
  - **Level 2: Frostcore Cavern** — Guardian: *Commander Cryo*
  - **Level 3: The Obsidian Throne** — Guardian: *King Malakor*
- **Undertale-Style Combat & Mercy**
  - Choose between **FIGHT**, **ACT**, **ITEM**, and **MERCY** each turn.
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
  - **SAVE Stars** fully restore HP and persist progress to `localStorage`.
  - **3 Route Endings**: *True Mercy (Pacifist)*, *Iron Conqueror (No Mercy)*, and *Balanced Traveler (Neutral)*.
- **Synthesized Web Audio**
  - Built-in Web Audio API chiptune soundtrack (5 tracks) and retro sound effects with mute toggle (`M`).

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

## Project Structure

```text
.
├── index.html       # Canvas stage, HUD bar, controls footer, and Help modal
├── css/
│   └── style.css    # Retro dark theme and modal styling
└── js/
    ├── audio.js     # Web Audio API synth SFX and step-sequenced BGM
    ├── data.js      # Items, enemies, bosses, level maps, and XP/stat formulas
    ├── sprites.js   # Procedural canvas sprites for player, NPCs, SOULs, and monsters
    ├── battle.js    # Turn-based battle engine, attack bars, and 20 bullet patterns
    └── game.js      # Overworld loop, collision, dialogue, shops, save/load, and endings
```

## Running Locally

Serve the project folder with any static HTTP server (or open `index.html` directly in a modern browser):

```bash
# Example with Python
python -m http.server 8080
```

Then open `http://localhost:8080` in your browser.
