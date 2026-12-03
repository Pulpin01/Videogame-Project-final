(function () {
  "use strict";

  const { Audio, Data, Sprites, BattleSystem } = window.Underfall;
  const SAVE_KEY = "underfall_save_v1";

  const SHOP_STOCK = [
    { id: "monster_candy", price: 15 },
    { id: "spider_donut", price: 25 },
    { id: "sea_tea", price: 35 },
    { id: "cinnamon_bun", price: 45 },
    { id: "star_pie", price: 90 }
  ];

  const WEAPON_SHOP_STOCK = [
    { id: "toy_knife", price: 35 },
    { id: "notebook", price: 55 },
    { id: "frost_edge", price: 95 },
    { id: "burnt_pan", price: 135 },
    { id: "rune_sabre", price: 200 }
  ];

  class InputManager {
    constructor() {
      this.keys = new Set();
      this.onKeyDownCb = null;
      this.onKeyUpCb = null;

      window.addEventListener("keydown", (e) => {
        const k = e.key.toLowerCase();
        if (["arrowup", "arrowdown", "arrowleft", "arrowright", " ", "tab"].includes(k)) {
          e.preventDefault();
        }
        Audio.init();
        if (!this.keys.has(k)) {
          this.keys.add(k);
          if (this.onKeyDownCb) this.onKeyDownCb(k);
        }
      });

      window.addEventListener("keyup", (e) => {
        const k = e.key.toLowerCase();
        this.keys.delete(k);
        if (this.onKeyUpCb) this.onKeyUpCb(k);
      });

      window.addEventListener("blur", () => this.keys.clear());
    }

    isDown(k) {
      return this.keys.has(k.toLowerCase());
    }
  }

  class PlayerState {
    constructor() {
      this.reset();
    }

    reset() {
      this.name = "FRISK";
      this.lv = 1;
      this.xp = 0;
      this.gold = 20;
      const base = Data.statsForLevel(1);
      this.maxHp = base.maxHp;
      this.hp = base.maxHp;
      this.baseAtk = base.baseAtk;
      this.baseDef = base.baseDef;
      this.weapon = "stick";
      this.armor = "bandage";
      this.inventory = ["monster_candy", "monster_candy", "spider_donut"];
      this.kills = 0;
      this.spares = 0;
    }

    getTotalAtk() {
      const w = Data.ITEMS[this.weapon];
      return this.baseAtk + (w ? w.atk : 0);
    }

    getTotalDef() {
      const a = Data.ITEMS[this.armor];
      return this.baseDef + (a ? a.def : 0);
    }

    cycleWeapon() {
      const idx = this.inventory.findIndex((id) => Data.ITEMS[id] && Data.ITEMS[id].type === "weapon" && id !== this.weapon);
      if (idx === -1) return false;
      const nextId = this.inventory[idx];
      this.inventory.splice(idx, 1);
      if (this.weapon) this.inventory.push(this.weapon);
      this.weapon = nextId;
      return true;
    }

    addXp(amount) {
      this.xp += amount;
      const gainedLevels = [];
      while (this.lv < 20 && this.xp >= Data.xpForNextLevel(this.lv)) {
        this.xp -= Data.xpForNextLevel(this.lv);
        this.lv++;
        const nextStats = Data.statsForLevel(this.lv);
        const hpGain = nextStats.maxHp - this.maxHp;
        this.maxHp = nextStats.maxHp;
        this.baseAtk = nextStats.baseAtk;
        this.baseDef = nextStats.baseDef;
        this.hp = this.maxHp; // Full heal on level up!
        gainedLevels.push({
          lv: this.lv,
          hpGain,
          atk: this.getTotalAtk(),
          def: this.getTotalDef()
        });
      }
      return gainedLevels;
    }
  }

  class Game {
    constructor() {
      this.canvas = document.getElementById("game-canvas");
      this.ctx = this.canvas.getContext("2d");
      this.areaLabel = document.getElementById("area-label");
      this.input = new InputManager();
      this.player = new PlayerState();

      // States: "TITLE", "OVERWORLD", "DIALOGUE", "MENU", "ENCOUNTER_FLASH", "BATTLE", "LEVELUP", "GAMEOVER", "VICTORY"
      this.state = "TITLE";
      this.titleIdx = 0;
      this.hasSave = !!localStorage.getItem(SAVE_KEY);

      this.levelIdx = 0;
      this.px = 80;
      this.py = 440;
      this.dir = "down";
      this.walkTimer = 0;
      this.walkFrame = 0;
      this.isMoving = false;
      this.time = 0;

      // World persistence
      this.openedChests = new Set();
      this.clearedEnemies = new Set();
      this.enemyEntities = [];

      // Dialogue queue
      this.dialogueLines = [];
      this.dialogueIdx = 0;
      this.dialogueChar = 0;
      this.dialogueTimer = 0;
      this.dialogueVoice = "default";
      this.dialogueCallback = null;

      // Overworld Menu ("ITEMS", "EQUIP", "SHOP")
      this.menuTab = 0;
      this.menuIdx = 0;
      this.menuNotice = "";

      // Encounter / Battle / LevelUp
      this.flashTimer = 0;
      this.pendingBattle = null;
      this.battle = null;
      this.levelUpInfo = null;
      this.gameOverIdx = 0;
      this.encounterGrace = 0;
      this.slashAnim = null;
      this.slashCooldown = 0;
      this.toast = null;

      this.bindUI();
      this.loadLevel(0, false);

      this.input.onKeyDownCb = (k) => this.onKeyDown(k);
      this.input.onKeyUpCb = (k) => {
        if (this.state === "BATTLE" && this.battle) {
          this.battle.handleKeyUp(k);
        }
      };

      this.lastFrame = performance.now();
      requestAnimationFrame((t) => this.loop(t));
    }

    bindUI() {
      const btnMute = document.getElementById("btn-mute");
      const btnMenu = document.getElementById("btn-menu");
      const btnHelp = document.getElementById("btn-help");
      const btnCloseHelp = document.getElementById("btn-close-help");
      const helpModal = document.getElementById("help-modal");

      btnMute.addEventListener("click", () => {
        Audio.init();
        const m = Audio.toggleMute();
        btnMute.textContent = m ? "[M] SOUND: OFF" : "[M] SOUND: ON";
        btnMute.blur();
        this.canvas.focus();
      });

      btnMenu.addEventListener("click", () => {
        if (this.state === "OVERWORLD") {
          this.openMenu();
        } else if (this.state === "MENU") {
          this.state = "OVERWORLD";
          Audio.sfx.cancel();
        }
        btnMenu.blur();
        this.canvas.focus();
      });

      btnHelp.addEventListener("click", () => {
        helpModal.classList.remove("hidden");
        btnHelp.blur();
      });
      btnCloseHelp.addEventListener("click", () => {
        helpModal.classList.add("hidden");
        btnCloseHelp.blur();
        this.canvas.focus();
      });

      this.canvas.addEventListener("click", (e) => {
        this.canvas.focus();
        Audio.init();
        const rect = this.canvas.getBoundingClientRect();
        const cx = ((e.clientX - rect.left) / rect.width) * 800;
        const cy = ((e.clientY - rect.top) / rect.height) * 600;
        if (this.state === "TITLE") {
          this.confirmTitle();
        } else if (this.state === "BATTLE" && this.battle) {
          this.battle.handleClick(cx, cy);
        } else if (this.state === "DIALOGUE") {
          this.advanceDialogue();
        } else if (this.state === "MENU") {
          this.handleMenuClick(cx, cy);
        } else if (this.state === "LEVELUP") {
          this.closeLevelUp();
        }
      });
    }

    loadLevel(idx, keepPos = false) {
      this.levelIdx = idx;
      const lvl = Data.LEVELS[idx];
      this.areaLabel.textContent = lvl.name;
      if (!keepPos) {
        this.px = lvl.spawn.x * Data.TILE_SIZE + Data.TILE_SIZE / 2;
        this.py = lvl.spawn.y * Data.TILE_SIZE + Data.TILE_SIZE / 2;
      }
      this.encounterGrace = 1.2;

      // Spawn active enemies
      this.enemyEntities = [];
      for (const e of lvl.enemies) {
        if (this.clearedEnemies.has(e.id)) continue;
        this.enemyEntities.push({
          ...e,
          wx: e.x * Data.TILE_SIZE + Data.TILE_SIZE / 2,
          wy: e.y * Data.TILE_SIZE + Data.TILE_SIZE / 2,
          originX: e.x * Data.TILE_SIZE + Data.TILE_SIZE / 2,
          originY: e.y * Data.TILE_SIZE + Data.TILE_SIZE / 2,
          phase: Math.random() * Math.PI * 2
        });
      }

      if (this.state === "OVERWORLD" || this.state === "DIALOGUE") {
        Audio.playMusic(lvl.music);
      }
    }

    saveGame() {
      const payload = {
        levelIdx: this.levelIdx,
        px: this.px,
        py: this.py,
        player: {
          name: this.player.name,
          lv: this.player.lv,
          xp: this.player.xp,
          gold: this.player.gold,
          maxHp: this.player.maxHp,
          hp: this.player.hp,
          baseAtk: this.player.baseAtk,
          baseDef: this.player.baseDef,
          weapon: this.player.weapon,
          armor: this.player.armor,
          inventory: this.player.inventory,
          kills: this.player.kills,
          spares: this.player.spares
        },
        openedChests: Array.from(this.openedChests),
        clearedEnemies: Array.from(this.clearedEnemies)
      };
      localStorage.setItem(SAVE_KEY, JSON.stringify(payload));
      this.hasSave = true;
    }

    loadSavedGame() {
      try {
        const raw = localStorage.getItem(SAVE_KEY);
        if (!raw) return false;
        const data = JSON.parse(raw);
        Object.assign(this.player, data.player);
        this.openedChests = new Set(data.openedChests || []);
        this.clearedEnemies = new Set(data.clearedEnemies || []);
        this.loadLevel(data.levelIdx || 0, true);
        this.px = data.px;
        this.py = data.py;
        return true;
      } catch {
        return false;
      }
    }

    startNewGame() {
      this.player.reset();
      this.openedChests.clear();
      this.clearedEnemies.clear();
      this.loadLevel(0, false);
      this.state = "OVERWORLD";
      Audio.playMusic(Data.LEVELS[0].music);
      this.startDialogue([
        "* Long ago, three guardians sealed the Underground beneath Whispering Ruins.",
        "* Move with [WASD], interact with [E / Enter / Space], and open Menu with [C].",
        "* Defeat or Spare monsters to earn EXP & GOLD, level up your SOUL, and reach the Surface!"
      ], "default");
    }

    confirmTitle() {
      Audio.sfx.select();
      if (this.hasSave && this.titleIdx === 1) {
        if (this.loadSavedGame()) {
          this.state = "OVERWORLD";
          Audio.playMusic(Data.LEVELS[this.levelIdx].music);
          return;
        }
      }
      this.startNewGame();
    }

    openMenu() {
      this.state = "MENU";
      this.menuIdx = 0;
      this.menuNotice = "";
      Audio.sfx.select();
    }

    startDialogue(lines, voice = "default", callback = null) {
      this.state = "DIALOGUE";
      this.dialogueLines = lines;
      this.dialogueIdx = 0;
      this.dialogueChar = 0;
      this.dialogueTimer = 0;
      this.dialogueVoice = voice;
      this.dialogueCallback = callback;
    }

    advanceDialogue() {
      const current = this.dialogueLines[this.dialogueIdx];
      if (this.dialogueChar < current.length) {
        this.dialogueChar = current.length;
        return;
      }
      Audio.sfx.select();
      this.dialogueIdx++;
      if (this.dialogueIdx >= this.dialogueLines.length) {
        const cb = this.dialogueCallback;
        this.dialogueCallback = null;
        this.state = "OVERWORLD";
        if (cb) cb();
      } else {
        this.dialogueChar = 0;
        this.dialogueTimer = 0;
      }
    }

    triggerBattle(enemyEntity, firstStrike = false) {
      const enemyDef = Data.ENEMIES[enemyEntity.enemyId];
      if (!enemyDef) return;

      const beginFlash = () => {
        this.state = "ENCOUNTER_FLASH";
        this.flashTimer = 0.55;
        Audio.sfx.encounter();
        this.pendingBattle = { enemyDef, overworldId: enemyEntity.id, firstStrike };
      };

      if (!firstStrike && enemyEntity.preDialogue && enemyEntity.preDialogue.length > 0) {
        this.startDialogue(enemyEntity.preDialogue, enemyDef.voice, beginFlash);
      } else {
        beginFlash();
      }
    }

    performOverworldStrike() {
      if (this.slashCooldown > 0) return;
      const w = Data.ITEMS[this.player.weapon] || Data.ITEMS.stick;
      this.slashCooldown = 0.35;
      this.slashAnim = {
        dir: this.dir,
        color: w.color || "#ffffff",
        style: w.slashStyle || "slash",
        timer: 0.24,
        max: 0.24
      };
      Audio.sfx.slash();

      const offsets = {
        up: [0, -28],
        down: [0, 28],
        left: [-28, 0],
        right: [28, 0]
      };
      const [ox, oy] = offsets[this.dir] || [0, 28];
      const hitX = this.px + ox;
      const hitY = this.py + oy;

      for (const e of this.enemyEntities) {
        if (Math.hypot(hitX - e.wx, hitY - e.wy) < (e.isBoss ? 52 : 44)) {
          this.triggerBattle(e, true);
          return;
        }
      }
    }

    onBattleEnd(outcome) {
      const lvl = Data.LEVELS[this.levelIdx];
      if (outcome.result === "gameover") {
        this.state = "GAMEOVER";
        this.gameOverIdx = 0;
        Audio.stopMusic();
        Audio.sfx.hurt();
        return;
      }

      if (outcome.result === "win_fight" || outcome.result === "win_spare") {
        if (outcome.result === "win_fight") this.player.kills++;
        else this.player.spares++;

        if (outcome.overworldId) {
          this.clearedEnemies.add(outcome.overworldId);
          this.enemyEntities = this.enemyEntities.filter((e) => e.id !== outcome.overworldId);
        }
        this.player.gold += outcome.gold;
        const levelUps = this.player.addXp(outcome.xp);

        if (levelUps.length > 0) {
          const latest = levelUps[levelUps.length - 1];
          this.levelUpInfo = {
            ...latest,
            count: levelUps.length,
            wasBoss: outcome.isBoss
          };
          this.state = "LEVELUP";
          Audio.playMusic(lvl.music);
          Audio.sfx.levelUp();
          return;
        }

        this.state = "OVERWORLD";
        Audio.playMusic(lvl.music);
        if (outcome.isBoss) {
          this.onBossCleared();
        }
        return;
      }

      // Flee
      this.encounterGrace = 2.0;
      this.state = "OVERWORLD";
      Audio.playMusic(lvl.music);
    }

    closeLevelUp() {
      Audio.sfx.select();
      const wasBoss = this.levelUpInfo && this.levelUpInfo.wasBoss;
      this.levelUpInfo = null;
      this.state = "OVERWORLD";
      if (wasBoss) {
        this.onBossCleared();
      }
    }

    onBossCleared() {
      const lvl = Data.LEVELS[this.levelIdx];
      if (this.levelIdx === Data.LEVELS.length - 1) {
        // Beat the final boss!
        this.startDialogue([
          "* The golden barrier behind King Malakor shimmers open!",
          "* Step into the Portal on the right to reach the Sunlit Surface!"
        ], "vesper");
      } else {
        this.startDialogue([
          `* The Gatekeeper's seal dissolves! The portal to ${lvl.portal.label} is now open!`
        ], "default");
      }
    }

    onKeyDown(key) {
      if (key === "m") {
        const m = Audio.toggleMute();
        document.getElementById("btn-mute").textContent = m ? "[M] SOUND: OFF" : "[M] SOUND: ON";
        return;
      }

      const confirm = key === "e" || key === "enter" || key === " ";
      const cancel = key === "x" || key === "shift" || key === "backspace";

      if (this.state === "TITLE") {
        if (this.hasSave && (key === "w" || key === "s" || key === "arrowup" || key === "arrowdown")) {
          this.titleIdx = (this.titleIdx + 1) % 2;
          Audio.sfx.move();
        } else if (confirm) {
          this.confirmTitle();
        }
      } else if (this.state === "OVERWORLD") {
        if (confirm) {
          this.tryInteract();
        } else if (key === "f") {
          this.performOverworldStrike();
        } else if (key === "q") {
          if (this.player.cycleWeapon()) {
            Audio.sfx.select();
            const w = Data.ITEMS[this.player.weapon];
            this.toast = { text: `Equipped: ${w.name} (+${w.atk} ATK)`, timer: 2.0, color: w.color || "#ffff55" };
          } else {
            Audio.sfx.cancel();
            this.toast = { text: "Find or buy more Weapons in [C] -> WEAPONS!", timer: 2.0, color: "#aaa" };
          }
        } else if (key === "c" || key === "tab") {
          this.openMenu();
        }
      } else if (this.state === "DIALOGUE") {
        if (confirm) {
          this.advanceDialogue();
        } else if (cancel) {
          const current = this.dialogueLines[this.dialogueIdx];
          this.dialogueChar = current.length;
        }
      } else if (this.state === "MENU") {
        this.handleMenuKey(key);
      } else if (this.state === "BATTLE" && this.battle) {
        this.battle.handleKeyDown(key, this.input);
      } else if (this.state === "LEVELUP") {
        if (confirm || cancel) {
          this.closeLevelUp();
        }
      } else if (this.state === "GAMEOVER") {
        if (key === "a" || key === "d" || key === "w" || key === "s" || key.startsWith("arrow")) {
          this.gameOverIdx = (this.gameOverIdx + 1) % 2;
          Audio.sfx.move();
        } else if (confirm) {
          Audio.sfx.select();
          if (this.gameOverIdx === 0) {
            // Retry from saved game or current level start
            if (!this.loadSavedGame()) {
              this.player.hp = this.player.maxHp;
              this.loadLevel(this.levelIdx, false);
            }
            this.state = "OVERWORLD";
            Audio.playMusic(Data.LEVELS[this.levelIdx].music);
          } else {
            this.state = "TITLE";
          }
        }
      } else if (this.state === "VICTORY") {
        if (confirm) {
          Audio.sfx.select();
          this.state = "TITLE";
          this.titleIdx = 0;
          Audio.stopMusic();
        }
      }
    }

    getMenuList() {
      if (this.menuTab === 0) {
        // Consumable items
        return this.player.inventory.map((id, idx) => ({ id, invIdx: idx, item: Data.ITEMS[id] }))
          .filter((entry) => entry.item && entry.item.type === "heal");
      }
      if (this.menuTab === 1) {
        // Equipment
        return this.player.inventory.map((id, idx) => ({ id, invIdx: idx, item: Data.ITEMS[id] }))
          .filter((entry) => entry.item && (entry.item.type === "weapon" || entry.item.type === "armor"));
      }
      if (this.menuTab === 2) {
        // Snack Shop
        return SHOP_STOCK.map((s) => ({ ...s, item: Data.ITEMS[s.id] }));
      }
      // Weapon Shop
      return WEAPON_SHOP_STOCK.map((s) => ({ ...s, item: Data.ITEMS[s.id] }));
    }

    handleMenuKey(key) {
      const confirm = key === "e" || key === "enter" || key === " ";
      const cancel = key === "x" || key === "shift" || key === "c" || key === "tab" || key === "escape";

      if (cancel) {
        Audio.sfx.cancel();
        this.state = "OVERWORLD";
        return;
      }
      if (key === "a" || key === "arrowleft") {
        this.menuTab = (this.menuTab + 3) % 4;
        this.menuIdx = 0;
        this.menuNotice = "";
        Audio.sfx.move();
        return;
      }
      if (key === "d" || key === "arrowright") {
        this.menuTab = (this.menuTab + 1) % 4;
        this.menuIdx = 0;
        this.menuNotice = "";
        Audio.sfx.move();
        return;
      }

      const list = this.getMenuList();
      if (list.length === 0) return;

      if (key === "w" || key === "arrowup") {
        this.menuIdx = (this.menuIdx + list.length - 1) % list.length;
        Audio.sfx.move();
      } else if (key === "s" || key === "arrowdown") {
        this.menuIdx = (this.menuIdx + 1) % list.length;
        Audio.sfx.move();
      } else if (confirm) {
        const entry = list[this.menuIdx];
        if (!entry) return;
        if (this.menuTab === 0) {
          // Use heal item
          this.player.inventory.splice(entry.invIdx, 1);
          const prev = this.player.hp;
          this.player.hp = Math.min(this.player.maxHp, this.player.hp + entry.item.heal);
          Audio.sfx.heal();
          this.menuNotice = `Ate ${entry.item.name}! Recovered ${this.player.hp - prev} HP.`;
          this.menuIdx = Math.min(this.menuIdx, Math.max(0, this.getMenuList().length - 1));
        } else if (this.menuTab === 1) {
          // Equip weapon or armor (swap with current)
          if (entry.item.type === "weapon") {
            const old = this.player.weapon;
            this.player.weapon = entry.id;
            this.player.inventory.splice(entry.invIdx, 1);
            if (old) this.player.inventory.push(old);
            Audio.sfx.select();
            this.menuNotice = `Equipped ${entry.item.name}! (+${entry.item.atk} ATK)`;
          } else if (entry.item.type === "armor") {
            const old = this.player.armor;
            this.player.armor = entry.id;
            this.player.inventory.splice(entry.invIdx, 1);
            if (old) this.player.inventory.push(old);
            Audio.sfx.select();
            this.menuNotice = `Equipped ${entry.item.name}! (+${entry.item.def} DEF)`;
          }
          this.menuIdx = Math.min(this.menuIdx, Math.max(0, this.getMenuList().length - 1));
        } else if (this.menuTab === 2) {
          // Buy snack
          if (this.player.gold >= entry.price) {
            if (this.player.inventory.length >= 16) {
              Audio.sfx.cancel();
              this.menuNotice = "Inventory full (max 16 items)!";
            } else {
              this.player.gold -= entry.price;
              this.player.inventory.push(entry.id);
              Audio.sfx.heal();
              this.menuNotice = `Bought ${entry.item.name} for ${entry.price}G!`;
            }
          } else {
            Audio.sfx.cancel();
            this.menuNotice = "Not enough GOLD!";
          }
        } else if (this.menuTab === 3) {
          // Buy & immediately equip weapon
          const alreadyOwned = this.player.weapon === entry.id || this.player.inventory.includes(entry.id);
          if (alreadyOwned) {
            Audio.sfx.cancel();
            this.menuNotice = `You already own ${entry.item.name}!`;
          } else if (this.player.gold >= entry.price) {
            this.player.gold -= entry.price;
            const old = this.player.weapon;
            this.player.weapon = entry.id;
            if (old) this.player.inventory.push(old);
            Audio.sfx.levelUp();
            this.menuNotice = `Bought & equipped ${entry.item.name}! (+${entry.item.atk} ATK)`;
          } else {
            Audio.sfx.cancel();
            this.menuNotice = "Not enough GOLD!";
          }
        }
      }
    }

    handleMenuClick(cx, cy) {
      if (cy >= 56 && cy <= 96 && cx >= 314 && cx <= 756) {
        const tabIdx = Math.floor((cx - 320) / 108);
        if (tabIdx >= 0 && tabIdx < 4) {
          this.menuTab = tabIdx;
          this.menuIdx = 0;
          this.menuNotice = "";
          Audio.sfx.move();
        }
        return;
      }
      const list = this.getMenuList().slice(0, 8);
      for (let i = 0; i < list.length; i++) {
        const y = 114 + i * 36;
        if (cx >= 325 && cx <= 745 && cy >= y && cy <= y + 30) {
          this.menuIdx = i;
          this.handleMenuKey("enter");
          return;
        }
      }
    }

    tryInteract() {
      const lvl = Data.LEVELS[this.levelIdx];
      const interactDist = 48;

      // 1. SAVE Star
      const sx = lvl.savePoint.x * Data.TILE_SIZE + Data.TILE_SIZE / 2;
      const sy = lvl.savePoint.y * Data.TILE_SIZE + Data.TILE_SIZE / 2;
      if (Math.hypot(this.px - sx, this.py - sy) < interactDist) {
        this.player.hp = this.player.maxHp;
        this.saveGame();
        Audio.sfx.save();
        const needed = Data.xpForNextLevel(this.player.lv) - this.player.xp;
        this.startDialogue([
          "* (The golden star fills your SOUL with warmth.)",
          `* HP fully restored! File saved at ${lvl.name}.`,
          `* LV ${this.player.lv}  |  EXP to next LV: ${needed}  |  GOLD: ${this.player.gold}G`
        ], "default");
        return;
      }

      // 2. NPCs
      for (const npc of lvl.npcs) {
        const nx = npc.x * Data.TILE_SIZE + Data.TILE_SIZE / 2;
        const ny = npc.y * Data.TILE_SIZE + Data.TILE_SIZE / 2;
        if (Math.hypot(this.px - nx, this.py - ny) < interactDist) {
          this.startDialogue(npc.lines, npc.voice || "npc");
          return;
        }
      }

      // 3. Chests
      for (const chest of lvl.chests) {
        const cx = chest.x * Data.TILE_SIZE + Data.TILE_SIZE / 2;
        const cy = chest.y * Data.TILE_SIZE + Data.TILE_SIZE / 2;
        if (Math.hypot(this.px - cx, this.py - cy) < interactDist) {
          if (this.openedChests.has(chest.id)) {
            this.startDialogue(["* (The chest is empty.)"]);
          } else {
            this.openedChests.add(chest.id);
            const qty = chest.qty || 1;
            for (let i = 0; i < qty; i++) this.player.inventory.push(chest.item);
            if (chest.bonusItem) this.player.inventory.push(chest.bonusItem);
            Audio.sfx.heal();
            this.startDialogue([chest.text]);
          }
          return;
        }
      }

      // 4. Enemies / Bosses nearby
      for (const e of this.enemyEntities) {
        if (Math.hypot(this.px - e.wx, this.py - e.wy) < 52) {
          this.triggerBattle(e);
          return;
        }
      }

      // 5. Portal
      const prtx = lvl.portal.x * Data.TILE_SIZE + Data.TILE_SIZE / 2;
      const prty = lvl.portal.y * Data.TILE_SIZE + Data.TILE_SIZE / 2;
      if (Math.hypot(this.px - prtx, this.py - prty) < interactDist) {
        this.enterPortal();
      }
    }

    enterPortal() {
      const lvl = Data.LEVELS[this.levelIdx];
      const unlocked = this.clearedEnemies.has(lvl.portal.requiresBoss);
      if (!unlocked) {
        Audio.sfx.cancel();
        this.startDialogue(["* The portal is sealed by the Level Guardian's magic!"]);
        return;
      }
      Audio.sfx.save();
      if (this.levelIdx + 1 < Data.LEVELS.length) {
        const nextIdx = this.levelIdx + 1;
        this.loadLevel(nextIdx, false);
        this.saveGame();
        this.startDialogue([`* Entered ${Data.LEVELS[nextIdx].name}!`]);
      } else {
        this.state = "VICTORY";
        Audio.stopMusic();
        Audio.sfx.levelUp();
      }
    }

    isBlocked(wx, wy) {
      const lvl = Data.LEVELS[this.levelIdx];
      const r = 11;
      const points = [
        [wx - r, wy - 4],
        [wx + r, wy - 4],
        [wx - r, wy + 13],
        [wx + r, wy + 13]
      ];
      for (const [px, py] of points) {
        const tx = Math.floor(px / Data.TILE_SIZE);
        const ty = Math.floor(py / Data.TILE_SIZE);
        if (ty < 0 || ty >= lvl.map.length || tx < 0 || tx >= lvl.map[0].length) return true;
        const ch = lvl.map[ty][tx];
        if (ch === "#" || ch === "~" || ch === "P") return true;
      }
      return false;
    }

    update(dt) {
      this.time += dt;
      if (this.slashCooldown > 0) this.slashCooldown -= dt;
      if (this.slashAnim) {
        this.slashAnim.timer -= dt;
        if (this.slashAnim.timer <= 0) this.slashAnim = null;
      }
      if (this.toast) {
        this.toast.timer -= dt;
        if (this.toast.timer <= 0) this.toast = null;
      }

      if (this.state === "OVERWORLD") {
        if (this.encounterGrace > 0) this.encounterGrace -= dt;

        let mx = 0;
        let my = 0;
        if (this.input.isDown("a") || this.input.isDown("arrowleft")) mx -= 1;
        if (this.input.isDown("d") || this.input.isDown("arrowright")) mx += 1;
        if (this.input.isDown("w") || this.input.isDown("arrowup")) my -= 1;
        if (this.input.isDown("s") || this.input.isDown("arrowdown")) my += 1;

        this.isMoving = mx !== 0 || my !== 0;
        if (this.isMoving) {
          if (Math.abs(mx) >= Math.abs(my)) {
            this.dir = mx < 0 ? "left" : "right";
          } else {
            this.dir = my < 0 ? "up" : "down";
          }
          const len = Math.hypot(mx, my);
          mx /= len;
          my /= len;
          const speed = 165;
          const nx = this.px + mx * speed * dt;
          if (!this.isBlocked(nx, this.py)) this.px = nx;
          const ny = this.py + my * speed * dt;
          if (!this.isBlocked(this.px, ny)) this.py = ny;

          this.walkTimer += dt;
          if (this.walkTimer >= 0.16) {
            this.walkTimer = 0;
            this.walkFrame++;
          }
        }

        // Update patrolling enemies & check proximity encounter
        for (const e of this.enemyEntities) {
          if (e.patrol === "horizontal") {
            e.wx = e.originX + Math.sin(this.time * 1.6 + e.phase) * e.range * Data.TILE_SIZE * 0.55;
          } else if (e.patrol === "vertical") {
            e.wy = e.originY + Math.sin(this.time * 1.6 + e.phase) * e.range * Data.TILE_SIZE * 0.55;
          }
          if (this.encounterGrace <= 0 && Math.hypot(this.px - e.wx, this.py - e.wy) < (e.isBoss ? 32 : 26)) {
            this.triggerBattle(e);
            break;
          }
        }

        // Auto-enter unlocked portal if standing directly on it
        const lvl = Data.LEVELS[this.levelIdx];
        const prtx = lvl.portal.x * Data.TILE_SIZE + Data.TILE_SIZE / 2;
        const prty = lvl.portal.y * Data.TILE_SIZE + Data.TILE_SIZE / 2;
        if (this.clearedEnemies.has(lvl.portal.requiresBoss) && Math.hypot(this.px - prtx, this.py - prty) < 20) {
          this.enterPortal();
        }
      } else if (this.state === "DIALOGUE") {
        const line = this.dialogueLines[this.dialogueIdx];
        if (this.dialogueChar < line.length) {
          this.dialogueTimer += dt;
          while (this.dialogueTimer >= 0.024 && this.dialogueChar < line.length) {
            this.dialogueTimer -= 0.024;
            const ch = line[this.dialogueChar];
            this.dialogueChar++;
            if (ch !== " " && this.dialogueChar % 2 === 0) {
              Audio.sfx.blip(this.dialogueVoice);
            }
          }
        }
      } else if (this.state === "ENCOUNTER_FLASH") {
        this.flashTimer -= dt;
        if (this.flashTimer <= 0 && this.pendingBattle) {
          const { enemyDef, overworldId, firstStrike } = this.pendingBattle;
          this.pendingBattle = null;
          this.battle = new BattleSystem(this.player, enemyDef, overworldId, (res) => this.onBattleEnd(res), !!firstStrike);
          this.state = "BATTLE";
          Audio.playMusic(enemyDef.isBoss ? "boss" : "battle");
        }
      } else if (this.state === "BATTLE" && this.battle) {
        this.battle.update(dt, this.input);
      }
    }

    loop(now) {
      const dt = Math.min(0.05, (now - this.lastFrame) / 1000);
      this.lastFrame = now;
      this.update(dt);
      this.render();
      requestAnimationFrame((t) => this.loop(t));
    }

    getNearestPrompt() {
      const lvl = Data.LEVELS[this.levelIdx];
      const sx = lvl.savePoint.x * Data.TILE_SIZE + Data.TILE_SIZE / 2;
      const sy = lvl.savePoint.y * Data.TILE_SIZE + Data.TILE_SIZE / 2;
      if (Math.hypot(this.px - sx, this.py - sy) < 48) return "[E] SAVE & HEAL";

      for (const npc of lvl.npcs) {
        const nx = npc.x * Data.TILE_SIZE + Data.TILE_SIZE / 2;
        const ny = npc.y * Data.TILE_SIZE + Data.TILE_SIZE / 2;
        if (Math.hypot(this.px - nx, this.py - ny) < 48) return `[E] ${npc.name}`;
      }
      for (const chest of lvl.chests) {
        if (this.openedChests.has(chest.id)) continue;
        const cx = chest.x * Data.TILE_SIZE + Data.TILE_SIZE / 2;
        const cy = chest.y * Data.TILE_SIZE + Data.TILE_SIZE / 2;
        if (Math.hypot(this.px - cx, this.py - cy) < 48) return "[E] OPEN CHEST";
      }
      const prtx = lvl.portal.x * Data.TILE_SIZE + Data.TILE_SIZE / 2;
      const prty = lvl.portal.y * Data.TILE_SIZE + Data.TILE_SIZE / 2;
      if (Math.hypot(this.px - prtx, this.py - prty) < 48) {
        return this.clearedEnemies.has(lvl.portal.requiresBoss) ? `[E] ${lvl.portal.label}` : "SEALED BY BOSS";
      }
      return null;
    }

    renderOverworld(ctx) {
      const lvl = Data.LEVELS[this.levelIdx];
      const mapW = lvl.map[0].length * Data.TILE_SIZE;
      const mapH = lvl.map.length * Data.TILE_SIZE;
      const viewH = 516; // Top 516px world, bottom 84px HUD
      const camX = Math.max(0, Math.min(mapW - 800, this.px - 400));
      const camY = Math.max(0, Math.min(mapH - viewH, this.py - viewH / 2));

      ctx.fillStyle = "#000";
      ctx.fillRect(0, 0, 800, 600);

      ctx.save();
      ctx.beginPath();
      ctx.rect(0, 0, 800, viewH);
      ctx.clip();
      ctx.translate(-Math.round(camX), -Math.round(camY));

      // Tiles
      const pal = lvl.palette;
      for (let ty = 0; ty < lvl.map.length; ty++) {
        const row = lvl.map[ty];
        for (let tx = 0; tx < row.length; tx++) {
          const ch = row[tx];
          const x = tx * Data.TILE_SIZE;
          const y = ty * Data.TILE_SIZE;

          if (ch === "#") {
            ctx.fillStyle = pal.wallFace;
            ctx.fillRect(x, y, Data.TILE_SIZE, Data.TILE_SIZE);
            ctx.fillStyle = pal.wallTop;
            ctx.fillRect(x, y, Data.TILE_SIZE, Data.TILE_SIZE - 10);
            ctx.strokeStyle = "rgba(0,0,0,0.35)";
            ctx.strokeRect(x + 0.5, y + 0.5, Data.TILE_SIZE - 1, Data.TILE_SIZE - 1);
          } else if (ch === "~") {
            ctx.fillStyle = pal.liquid;
            ctx.fillRect(x, y, Data.TILE_SIZE, Data.TILE_SIZE);
            ctx.fillStyle = "rgba(255,255,255,0.14)";
            const wave = Math.sin(this.time * 2.5 + tx + ty) * 4;
            ctx.fillRect(x + 6, y + 16 + wave, 14, 3);
            ctx.fillRect(x + 20, y + 26 - wave, 12, 3);
          } else {
            ctx.fillStyle = (tx + ty) % 2 === 0 ? pal.floorA : pal.floorB;
            ctx.fillRect(x, y, Data.TILE_SIZE, Data.TILE_SIZE);
            if (ch === ",") {
              ctx.fillStyle = pal.decor;
              ctx.fillRect(x + 4, y + 4, Data.TILE_SIZE - 8, Data.TILE_SIZE - 8);
            } else if (ch === "P") {
              ctx.fillStyle = "#000";
              ctx.fillRect(x + 6, y + 4, Data.TILE_SIZE - 12, Data.TILE_SIZE - 6);
              ctx.fillStyle = pal.pillar;
              ctx.fillRect(x + 8, y + 6, Data.TILE_SIZE - 16, Data.TILE_SIZE - 12);
              ctx.fillStyle = "rgba(255,255,255,0.22)";
              ctx.fillRect(x + 10, y + 8, 5, Data.TILE_SIZE - 16);
            }
          }
        }
      }

      // Portal
      const prtx = lvl.portal.x * Data.TILE_SIZE + Data.TILE_SIZE / 2;
      const prty = lvl.portal.y * Data.TILE_SIZE + Data.TILE_SIZE / 2;
      const portalOpen = this.clearedEnemies.has(lvl.portal.requiresBoss);
      ctx.save();
      ctx.translate(prtx, prty);
      ctx.strokeStyle = portalOpen ? pal.gate : "#555";
      ctx.lineWidth = 3;
      ctx.beginPath();
      ctx.arc(0, 0, 15 + Math.sin(this.time * 5) * 2, 0, Math.PI * 2);
      ctx.stroke();
      ctx.fillStyle = portalOpen ? pal.gate : "#222";
      ctx.globalAlpha = portalOpen ? 0.55 : 0.4;
      ctx.beginPath();
      ctx.arc(0, 0, 12, 0, Math.PI * 2);
      ctx.fill();
      ctx.restore();

      // SAVE Star
      const sx = lvl.savePoint.x * Data.TILE_SIZE + Data.TILE_SIZE / 2;
      const sy = lvl.savePoint.y * Data.TILE_SIZE + Data.TILE_SIZE / 2;
      Sprites.drawSaveStar(ctx, sx, sy, this.time);

      // Chests
      for (const chest of lvl.chests) {
        Sprites.drawChest(
          ctx,
          chest.x * Data.TILE_SIZE + Data.TILE_SIZE / 2,
          chest.y * Data.TILE_SIZE + Data.TILE_SIZE / 2,
          this.openedChests.has(chest.id)
        );
      }

      // NPCs
      for (const npc of lvl.npcs) {
        Sprites.drawNPC(
          ctx,
          npc.x * Data.TILE_SIZE + Data.TILE_SIZE / 2,
          npc.y * Data.TILE_SIZE + Data.TILE_SIZE / 2,
          npc.sprite,
          this.time
        );
      }

      // Enemies & Boss
      for (const e of this.enemyEntities) {
        const def = Data.ENEMIES[e.enemyId];
        Sprites.drawOverworldEnemy(ctx, e.wx, e.wy, def.sprite, !!e.isBoss, this.time);
      }

      // Player
      Sprites.drawPlayer(ctx, this.px, this.py, this.dir, this.walkFrame, this.isMoving);

      // Overworld Weapon Slash Arc ([F] key)
      if (this.slashAnim) {
        ctx.save();
        const prog = 1 - this.slashAnim.timer / this.slashAnim.max;
        const angles = {
          right: [-0.9, 0.9],
          left: [Math.PI - 0.9, Math.PI + 0.9],
          down: [Math.PI / 2 - 0.9, Math.PI / 2 + 0.9],
          up: [-Math.PI / 2 - 0.9, -Math.PI / 2 + 0.9]
        };
        const [a0, a1] = angles[this.slashAnim.dir] || angles.down;
        const curA = a0 + (a1 - a0) * prog;
        ctx.strokeStyle = this.slashAnim.color;
        ctx.lineWidth = 4;
        ctx.beginPath();
        ctx.arc(this.px, this.py, 26, a0, curA);
        ctx.stroke();
        ctx.beginPath();
        ctx.moveTo(this.px, this.py);
        ctx.lineTo(this.px + Math.cos(curA) * 32, this.py + Math.sin(curA) * 32);
        ctx.stroke();
        ctx.restore();
      }

      // Prompt bubble above player
      const prompt = this.state === "OVERWORLD" ? this.getNearestPrompt() : null;
      if (prompt) {
        ctx.font = "bold 12px 'Courier New', monospace";
        const tw = ctx.measureText(prompt).width + 14;
        ctx.fillStyle = "#000";
        ctx.fillRect(this.px - tw / 2, this.py - 46, tw, 20);
        ctx.strokeStyle = "#ffff55";
        ctx.lineWidth = 2;
        ctx.strokeRect(this.px - tw / 2, this.py - 46, tw, 20);
        ctx.fillStyle = "#ffff55";
        ctx.textAlign = "center";
        ctx.fillText(prompt, this.px, this.py - 32);
      }

      ctx.restore();

      // Structured 3-Panel Overworld HUD Strip (bottom 84px)
      ctx.fillStyle = "#000";
      ctx.fillRect(0, viewH, 800, 84);
      ctx.strokeStyle = "#fff";
      ctx.lineWidth = 3;
      ctx.beginPath();
      ctx.moveTo(0, viewH);
      ctx.lineTo(800, viewH);
      ctx.stroke();

      // Panel dividers
      ctx.strokeStyle = "#444";
      ctx.lineWidth = 2;
      ctx.strokeRect(10, viewH + 8, 256, 68);
      ctx.strokeRect(274, viewH + 8, 242, 68);
      ctx.strokeRect(524, viewH + 8, 266, 68);

      // Panel 1: Player, LV, HP
      ctx.textAlign = "left";
      ctx.font = "bold 17px 'Courier New', monospace";
      ctx.fillStyle = "#fff";
      ctx.fillText(`${this.player.name}   LV ${this.player.lv}`, 22, viewH + 30);

      ctx.font = "bold 14px 'Courier New', monospace";
      ctx.fillText("HP", 22, viewH + 58);
      ctx.fillStyle = "#ff2233";
      ctx.fillRect(48, viewH + 45, 128, 15);
      ctx.fillStyle = "#ffff00";
      ctx.fillRect(48, viewH + 45, Math.max(0, (this.player.hp / this.player.maxHp) * 128), 15);
      ctx.fillStyle = "#fff";
      ctx.fillText(`${this.player.hp}/${this.player.maxHp}`, 184, viewH + 58);

      // Panel 2: GOLD & EXP Progress
      const nextXp = Data.xpForNextLevel(this.player.lv);
      ctx.font = "bold 14px 'Courier New', monospace";
      ctx.fillStyle = "#ffd700";
      ctx.fillText(`GOLD: ${this.player.gold}G`, 284, viewH + 30);
      ctx.font = "bold 13px 'Courier New', monospace";
      ctx.fillStyle = "#ccc";
      ctx.fillText(`ATK ${this.player.getTotalAtk()} DEF ${this.player.getTotalDef()}`, 392, viewH + 30);

      ctx.font = "bold 13px 'Courier New', monospace";
      ctx.fillStyle = "#38e8ff";
      ctx.fillText("EXP", 286, viewH + 58);
      ctx.fillStyle = "#222";
      ctx.fillRect(320, viewH + 46, 120, 14);
      ctx.fillStyle = "#38e8ff";
      ctx.fillRect(320, viewH + 46, Math.min(120, (this.player.xp / nextXp) * 120), 14);
      ctx.fillStyle = "#fff";
      ctx.fillText(`${this.player.xp}/${nextXp}`, 446, viewH + 58);

      // Panel 3: Equipped Weapon, Armor, Quick Commands
      const wpn = Data.ITEMS[this.player.weapon] || Data.ITEMS.stick;
      const arm = Data.ITEMS[this.player.armor] || Data.ITEMS.bandage;
      ctx.font = "bold 13px 'Courier New', monospace";
      ctx.fillStyle = wpn.color || "#fff";
      ctx.fillText(`WPN: ${wpn.name} (${wpn.hits}-HIT)`, 534, viewH + 29);
      ctx.fillStyle = "#bbb";
      ctx.fillText(`ARM: ${arm.name}`, 534, viewH + 48);
      ctx.fillStyle = "#ffff55";
      ctx.font = "12px 'Courier New', monospace";
      ctx.fillText(`[F] Slash  [Q] Swap  [C] Shop`, 534, viewH + 67);

      // Top-left Goal Banner
      const bossCleared = this.clearedEnemies.has(lvl.portal.requiresBoss);
      ctx.fillStyle = "rgba(0,0,0,0.76)";
      ctx.fillRect(10, 10, 336, 26);
      ctx.strokeStyle = bossCleared ? "#38ff6a" : "#ff9900";
      ctx.lineWidth = 1.5;
      ctx.strokeRect(10, 10, 336, 26);
      ctx.font = "bold 12px 'Courier New', monospace";
      ctx.fillStyle = bossCleared ? "#38ff6a" : "#ffff55";
      ctx.fillText(
        bossCleared ? "* PORTAL OPEN! Head right to advance!" : "* GOAL: Explore & defeat/spare the Boss!",
        18,
        27
      );

      // Top-right Compact Minimap
      const mmScale = 6;
      const mmW = lvl.map[0].length * mmScale; // 144
      const mmH = lvl.map.length * mmScale;    // 84
      const mmX = 800 - mmW - 12;
      const mmY = 10;
      ctx.fillStyle = "rgba(0,0,0,0.8)";
      ctx.fillRect(mmX - 3, mmY - 3, mmW + 6, mmH + 6);
      ctx.strokeStyle = "#fff";
      ctx.lineWidth = 1.5;
      ctx.strokeRect(mmX - 3, mmY - 3, mmW + 6, mmH + 6);
      for (let ty = 0; ty < lvl.map.length; ty++) {
        for (let tx = 0; tx < lvl.map[ty].length; tx++) {
          const ch = lvl.map[ty][tx];
          if (ch === "#") ctx.fillStyle = pal.wallTop;
          else if (ch === "~") ctx.fillStyle = pal.liquid;
          else if (ch === "P") ctx.fillStyle = pal.pillar;
          else ctx.fillStyle = "#161622";
          ctx.fillRect(mmX + tx * mmScale, mmY + ty * mmScale, mmScale, mmScale);
        }
      }
      // SAVE Star dot
      ctx.fillStyle = "#ffff55";
      ctx.fillRect(mmX + lvl.savePoint.x * mmScale + 1, mmY + lvl.savePoint.y * mmScale + 1, 4, 4);
      // Chests
      for (const c of lvl.chests) {
        if (this.openedChests.has(c.id)) continue;
        ctx.fillStyle = "#ff9900";
        ctx.fillRect(mmX + c.x * mmScale + 1, mmY + c.y * mmScale + 1, 4, 4);
      }
      // Portal
      ctx.fillStyle = portalOpen ? "#38ff6a" : "#38e8ff";
      ctx.fillRect(mmX + lvl.portal.x * mmScale + 1, mmY + lvl.portal.y * mmScale + 1, 4, 4);
      // Enemies
      for (const e of this.enemyEntities) {
        ctx.fillStyle = e.isBoss ? "#d946ef" : "#ff2233";
        const ex = (e.wx / Data.TILE_SIZE) * mmScale;
        const ey = (e.wy / Data.TILE_SIZE) * mmScale;
        ctx.fillRect(mmX + ex - 2, mmY + ey - 2, e.isBoss ? 5 : 4, e.isBoss ? 5 : 4);
      }
      // Player dot
      ctx.fillStyle = "#ffffff";
      ctx.fillRect(mmX + (this.px / Data.TILE_SIZE) * mmScale - 2, mmY + (this.py / Data.TILE_SIZE) * mmScale - 2, 5, 5);

      // Toast notification
      if (this.toast) {
        ctx.font = "bold 14px 'Courier New', monospace";
        const tw = ctx.measureText(this.toast.text).width + 24;
        ctx.fillStyle = "rgba(0,0,0,0.9)";
        ctx.fillRect(400 - tw / 2, 46, tw, 28);
        ctx.strokeStyle = this.toast.color;
        ctx.lineWidth = 2;
        ctx.strokeRect(400 - tw / 2, 46, tw, 28);
        ctx.fillStyle = this.toast.color;
        ctx.textAlign = "center";
        ctx.fillText(this.toast.text, 400, 65);
      }
    }

    renderDialogue(ctx) {
      ctx.save();
      ctx.fillStyle = "#000";
      ctx.fillRect(45, 360, 710, 148);
      ctx.strokeStyle = "#fff";
      ctx.lineWidth = 4;
      ctx.strokeRect(45, 360, 710, 148);

      const full = this.dialogueLines[this.dialogueIdx] || "";
      const shown = full.slice(0, this.dialogueChar);
      ctx.font = "21px 'Courier New', monospace";
      ctx.fillStyle = "#fff";
      ctx.textAlign = "left";

      const words = shown.split(" ");
      let line = "";
      let y = 402;
      for (const w of words) {
        const test = line ? `${line} ${w}` : w;
        if (ctx.measureText(test).width > 650 && line) {
          ctx.fillText(line, 74, y);
          line = w;
          y += 30;
        } else {
          line = test;
        }
      }
      if (line) ctx.fillText(line, 74, y);

      if (this.dialogueChar >= full.length) {
        ctx.font = "13px 'Courier New', monospace";
        ctx.fillStyle = "#ffff55";
        ctx.textAlign = "right";
        ctx.fillText("[E / Enter] Continue", 736, 492);
      }
      ctx.restore();
    }

    renderMenu(ctx) {
      ctx.save();
      ctx.fillStyle = "rgba(0,0,0,0.72)";
      ctx.fillRect(0, 0, 800, 600);

      // Left Stats Box
      ctx.fillStyle = "#000";
      ctx.fillRect(40, 48, 250, 430);
      ctx.strokeStyle = "#fff";
      ctx.lineWidth = 4;
      ctx.strokeRect(40, 48, 250, 430);

      ctx.textAlign = "left";
      ctx.font = "bold 20px 'Courier New', monospace";
      ctx.fillStyle = "#ffff55";
      ctx.fillText(`* ${this.player.name}`, 62, 86);

      ctx.font = "16px 'Courier New', monospace";
      ctx.fillStyle = "#fff";
      const nextXp = Data.xpForNextLevel(this.player.lv);
      const lines = [
        `LV:    ${this.player.lv}`,
        `HP:    ${this.player.hp} / ${this.player.maxHp}`,
        `EXP:   ${this.player.xp}`,
        `NEXT:  ${nextXp - this.player.xp}`,
        `ATK:   ${this.player.getTotalAtk()}`,
        `DEF:   ${this.player.getTotalDef()}`,
        `GOLD:  ${this.player.gold} G`,
        ``,
        `WEAPON:`,
        ` ${Data.ITEMS[this.player.weapon].name}`,
        `ARMOR:`,
        ` ${Data.ITEMS[this.player.armor].name}`,
        ``,
        `DEFEATED: ${this.player.kills}`,
        `SPARED:   ${this.player.spares}`
      ];
      lines.forEach((l, i) => {
        ctx.fillStyle = l.startsWith("GOLD") ? "#ffd700" : l.startsWith(" ") ? "#38e8ff" : "#fff";
        ctx.fillText(l, 62, 122 + i * 22);
      });

      // Right Tabbed Panel
      ctx.fillStyle = "#000";
      ctx.fillRect(310, 48, 450, 430);
      ctx.strokeStyle = "#fff";
      ctx.strokeRect(310, 48, 450, 430);

      const tabs = ["ITEMS", "GEAR", "SNACKS", "WEAPONS"];
      tabs.forEach((t, i) => {
        const tx = 326 + i * 108;
        ctx.fillStyle = this.menuTab === i ? "#ffff55" : "#888";
        ctx.font = "bold 14px 'Courier New', monospace";
        ctx.fillText(this.menuTab === i ? `[${t}]` : ` ${t}`, tx, 82);
      });
      ctx.strokeStyle = "#444";
      ctx.lineWidth = 2;
      ctx.beginPath();
      ctx.moveTo(314, 96);
      ctx.lineTo(756, 96);
      ctx.stroke();

      const list = this.getMenuList();
      ctx.font = "16px 'Courier New', monospace";
      if (list.length === 0) {
        ctx.fillStyle = "#888";
        ctx.fillText("* Nothing in this pocket.", 342, 142);
      } else {
        list.slice(0, 8).forEach((entry, i) => {
          const y = 136 + i * 36;
          const sel = i === this.menuIdx;
          ctx.fillStyle = sel ? "#ffff55" : "#fff";
          let label = entry.item.name;
          if (this.menuTab === 0) label += ` (+${entry.item.heal === 999 ? "FULL" : entry.item.heal} HP)`;
          if (this.menuTab === 1) {
            label += entry.item.type === "weapon" ? ` (+${entry.item.atk} ATK, ${entry.item.hits}-HIT)` : ` (+${entry.item.def} DEF)`;
          }
          if (this.menuTab === 2) label += ` - ${entry.price}G`;
          if (this.menuTab === 3) {
            const owned = this.player.weapon === entry.id || this.player.inventory.includes(entry.id);
            label += owned ? ` [OWNED]` : ` (+${entry.item.atk} ATK, ${entry.item.hits}-HIT) - ${entry.price}G`;
          }
          ctx.fillText(label, 366, y);
          if (sel) {
            Sprites.drawHeart(ctx, 342, y - 6, 13, "red", 1);
          }
        });

        const selected = list[this.menuIdx];
        if (selected) {
          ctx.font = "13px 'Courier New', monospace";
          ctx.fillStyle = "#aaa";
          const words = selected.item.desc.split(" ");
          let dLine = "";
          let dy = 420;
          for (const w of words) {
            const test = dLine ? `${dLine} ${w}` : w;
            if (ctx.measureText(test).width > 410 && dLine) {
              ctx.fillText(dLine, 330, dy);
              dLine = w;
              dy += 17;
            } else {
              dLine = test;
            }
          }
          if (dLine) ctx.fillText(dLine, 330, dy);
        }
      }

      if (this.menuNotice) {
        ctx.font = "bold 15px 'Courier New', monospace";
        ctx.fillStyle = "#38ff6a";
        ctx.fillText(`* ${this.menuNotice}`, 330, 464);
      }

      ctx.font = "13px 'Courier New', monospace";
      ctx.fillStyle = "#ccc";
      ctx.textAlign = "center";
      ctx.fillText("[A/D] Switch Tab   [W/S] Select   [E] Confirm   [X/C] Close", 400, 504);
      ctx.restore();
    }

    renderTitle(ctx) {
      ctx.fillStyle = "#000";
      ctx.fillRect(0, 0, 800, 600);

      // Subtle twinkling stars
      for (let i = 0; i < 36; i++) {
        const sx = ((i * 197) % 780) + 10;
        const sy = ((i * 113) % 580) + 10;
        const a = 0.25 + 0.5 * Math.abs(Math.sin(this.time * 1.5 + i));
        ctx.fillStyle = `rgba(255,255,255,${a})`;
        ctx.fillRect(sx, sy, 2, 2);
      }

      ctx.textAlign = "center";
      ctx.font = "bold 62px 'Courier New', monospace";
      ctx.fillStyle = "#fff";
      ctx.fillText("UNDERFALL", 400, 155);

      ctx.font = "bold 16px 'Courier New', monospace";
      ctx.fillStyle = "#ffff55";
      ctx.fillText("AN UNDERTALE-INSPIRED BULLET-HELL RPG", 400, 195);

      Sprites.drawHeart(ctx, 400, 260 + Math.sin(this.time * 3) * 5, 28, "red", 1);

      ctx.font = "bold 24px 'Courier New', monospace";
      ctx.fillStyle = this.titleIdx === 0 ? "#ffff55" : "#fff";
      ctx.fillText("NEW JOURNEY", 400, 355);
      if (this.titleIdx === 0) Sprites.drawHeart(ctx, 290, 347, 15, "red", 1);

      if (this.hasSave) {
        ctx.fillStyle = this.titleIdx === 1 ? "#ffff55" : "#fff";
        ctx.fillText("CONTINUE SAVED FILE", 400, 405);
        if (this.titleIdx === 1) Sprites.drawHeart(ctx, 240, 397, 15, "red", 1);
      }

      ctx.font = "15px 'Courier New', monospace";
      ctx.fillStyle = "#aaa";
      ctx.fillText("Move with [WASD]   |   Confirm / Interact with [E / Enter / Space]", 400, 495);
      ctx.fillStyle = "#38e8ff";
      ctx.fillText("3 Levels  •  6 Monsters  •  3 Boss Guardians  •  EXP & Level-Ups", 400, 526);
    }

    renderLevelUp(ctx) {
      const info = this.levelUpInfo;
      ctx.save();
      ctx.fillStyle = "rgba(0,0,0,0.82)";
      ctx.fillRect(0, 0, 800, 600);

      ctx.fillStyle = "#000";
      ctx.fillRect(150, 150, 500, 290);
      ctx.strokeStyle = "#ffff55";
      ctx.lineWidth = 5;
      ctx.strokeRect(150, 150, 500, 290);

      ctx.textAlign = "center";
      ctx.font = "bold 36px 'Courier New', monospace";
      ctx.fillStyle = "#ffff55";
      ctx.fillText("LEVEL UP!", 400, 210);

      ctx.font = "bold 22px 'Courier New', monospace";
      ctx.fillStyle = "#fff";
      ctx.fillText(`Your LOVE / Level rose to LV ${info.lv}!`, 400, 258);

      ctx.font = "18px 'Courier New', monospace";
      ctx.fillStyle = "#38ff6a";
      ctx.fillText(`MAX HP: ${this.player.maxHp}   (Full Heal!)`, 400, 305);
      ctx.fillStyle = "#ff9900";
      ctx.fillText(`ATK: ${info.atk}   |   DEF: ${info.def}`, 400, 338);

      ctx.font = "15px 'Courier New', monospace";
      ctx.fillStyle = "#ffff55";
      ctx.fillText("Press [E / Enter / Space] to continue", 400, 405);
      ctx.restore();
    }

    renderGameOver(ctx) {
      ctx.fillStyle = "#000";
      ctx.fillRect(0, 0, 800, 600);
      ctx.textAlign = "center";

      ctx.font = "bold 56px 'Courier New', monospace";
      ctx.fillStyle = "#ff2233";
      ctx.fillText("GAME OVER", 400, 180);

      ctx.font = "20px 'Courier New', monospace";
      ctx.fillStyle = "#fff";
      ctx.fillText("* You cannot give up just yet...", 400, 260);
      ctx.fillStyle = "#ffff55";
      ctx.fillText(`* ${this.player.name}! Stay determined!`, 400, 295);

      ctx.font = "bold 22px 'Courier New', monospace";
      ctx.fillStyle = this.gameOverIdx === 0 ? "#ffff55" : "#fff";
      ctx.fillText("RETRY", 320, 410);
      if (this.gameOverIdx === 0) Sprites.drawHeart(ctx, 265, 402, 15, "red", 1);

      ctx.fillStyle = this.gameOverIdx === 1 ? "#ffff55" : "#fff";
      ctx.fillText("TITLE", 480, 410);
      if (this.gameOverIdx === 1) Sprites.drawHeart(ctx, 425, 402, 15, "red", 1);
    }

    renderVictory(ctx) {
      ctx.fillStyle = "#070b18";
      ctx.fillRect(0, 0, 800, 600);

      // Sunlit horizon glow
      const grad = ctx.createLinearGradient(0, 240, 0, 600);
      grad.addColorStop(0, "rgba(255, 200, 90, 0.25)");
      grad.addColorStop(1, "rgba(255, 130, 50, 0.05)");
      ctx.fillStyle = grad;
      ctx.fillRect(0, 240, 800, 360);

      ctx.textAlign = "center";
      ctx.font = "bold 44px 'Courier New', monospace";
      ctx.fillStyle = "#ffff55";
      ctx.fillText("THE SURFACE AWAITS!", 400, 120);

      let route = "BALANCED TRAVELER (NEUTRAL)";
      if (this.player.kills === 0) route = "TRUE MERCY (PACIFIST)";
      else if (this.player.spares === 0) route = "IRON CONQUEROR (NO MERCY)";

      ctx.font = "bold 20px 'Courier New', monospace";
      ctx.fillStyle = "#38ff6a";
      ctx.fillText(`ENDING: ${route}`, 400, 180);

      ctx.fillStyle = "#fff";
      ctx.font = "18px 'Courier New', monospace";
      ctx.fillText(`Final Level: LV ${this.player.lv}   |   Gold: ${this.player.gold}G`, 400, 245);
      ctx.fillText(`Monsters Defeated: ${this.player.kills}   |   Monsters Spared: ${this.player.spares}`, 400, 280);
      ctx.fillText(`ATK: ${this.player.getTotalAtk()}   |   DEF: ${this.player.getTotalDef()}`, 400, 315);

      Sprites.drawHeart(ctx, 400, 390 + Math.sin(this.time * 3) * 5, 26, "red", 1);

      ctx.font = "bold 18px 'Courier New', monospace";
      ctx.fillStyle = "#ffff55";
      ctx.fillText("Press [E / Enter / Space] to Return to Title", 400, 490);
    }

    render() {
      const ctx = this.ctx;
      if (this.state === "TITLE") {
        this.renderTitle(ctx);
      } else if (this.state === "OVERWORLD" || this.state === "DIALOGUE" || this.state === "MENU" || this.state === "LEVELUP") {
        this.renderOverworld(ctx);
        if (this.state === "DIALOGUE") this.renderDialogue(ctx);
        if (this.state === "MENU") this.renderMenu(ctx);
        if (this.state === "LEVELUP") this.renderLevelUp(ctx);
      } else if (this.state === "ENCOUNTER_FLASH") {
        this.renderOverworld(ctx);
        if (Math.floor(this.flashTimer * 24) % 2 === 0) {
          ctx.fillStyle = "rgba(255,255,255,0.28)";
          ctx.fillRect(0, 0, 800, 600);
        }
        Sprites.drawHeart(ctx, 400, 300, 24, "red", 1);
      } else if (this.state === "BATTLE" && this.battle) {
        this.battle.render(ctx);
      } else if (this.state === "GAMEOVER") {
        this.renderGameOver(ctx);
      } else if (this.state === "VICTORY") {
        this.renderVictory(ctx);
      }
    }
  }

  window.addEventListener("DOMContentLoaded", () => {
    window.Underfall.game = new Game();
  });
})();
