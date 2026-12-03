(function () {
  "use strict";

  const { Audio, Data, Sprites } = window.Underfall;

  class BattleSystem {
    constructor(player, enemyDef, overworldEnemyId, onComplete, firstStrike = false) {
      this.player = player;
      this.def = enemyDef;
      this.overworldEnemyId = overworldEnemyId;
      this.onComplete = onComplete;

      let startHp = enemyDef.maxHp;
      let introText = enemyDef.intro;
      if (firstStrike) {
        const bonus = Math.max(4, Math.floor(player.getTotalAtk() * 0.55));
        startHp = Math.max(1, enemyDef.maxHp - bonus);
        const w = Data.ITEMS[player.weapon];
        introText = `* FIRST STRIKE with ${w.name}! ${enemyDef.name} took ${bonus} ambush damage!`;
      }

      this.enemy = {
        hp: startHp,
        maxHp: enemyDef.maxHp,
        atk: enemyDef.atk,
        def: enemyDef.def,
        mercy: 0,
        turnCount: 0
      };

      // Substates: "MAIN", "FIGHT_TARGET", "FIGHT_ANIM", "ACT", "ITEM", "MERCY", "TEXT", "ENEMY_SPEECH", "DODGE", "END"
      this.state = "MAIN";
      this.mainIdx = 0; // 0:FIGHT, 1:ACT, 2:ITEM, 3:MERCY
      this.subIdx = 0;
      this.time = 0;

      // Typewriter text
      this.fullText = introText;
      this.charCount = 0;
      this.textTimer = 0;
      this.afterText = null;

      // Battle box geometry (lerps smoothly)
      this.box = { x: 60, y: 260, w: 680, h: 170 };
      this.targetBox = { x: 60, y: 260, w: 680, h: 170 };

      // Multi-bar weapon fight meter
      this.fightBars = [];
      this.fightAnimTimer = 0;
      this.lastDamage = 0;
      this.enemyHurtTimer = firstStrike ? 0.35 : 0;
      this.floatingText = null;
      this.activeSlashStyle = "slash";
      this.activeSlashColor = "#ff2233";

      // Soul
      this.soul = {
        x: 400,
        y: 350,
        vx: 0,
        vy: 0,
        mode: "red", // "red" or "blue"
        grounded: false,
        iframes: 0,
        speedBoost: 0,
        movedThisFrame: false
      };

      // Bullets & enemy speech
      this.bullets = [];
      this.dodgeTimer = 0;
      this.dodgeDuration = 6.5;
      this.patternName = "";
      this.patternClock = 0;
      this.speechText = "";
      this.speechTimer = 0;
      this.pendingOutcome = null;
      this.particles = [];
    }

    isSpareable() {
      return this.enemy.mercy >= this.def.spareThreshold || (this.enemy.hp <= this.enemy.maxHp * 0.25 && !this.def.isBoss);
    }

    setBox(x, y, w, h) {
      this.targetBox = { x, y, w, h };
    }

    showText(text, nextFn) {
      this.state = "TEXT";
      this.fullText = text;
      this.charCount = 0;
      this.textTimer = 0;
      this.afterText = nextFn;
      this.setBox(60, 260, 680, 170);
    }

    returnToMain() {
      this.state = "MAIN";
      this.setBox(60, 260, 680, 170);
      const flavors = this.def.flavor;
      this.fullText = this.isSpareable()
        ? `* ${this.def.name} doesn't seem eager to fight anymore.`
        : flavors[Math.floor(Math.random() * flavors.length)];
      this.charCount = 0;
      this.textTimer = 0;
    }

    getMainButtons() {
      return [
        { label: "FIGHT", color: "#ff7a1a" },
        { label: "ACT", color: "#ff7a1a" },
        { label: "ITEM", color: "#ff7a1a" },
        { label: "MERCY", color: "#ff7a1a" }
      ];
    }

    handleKeyDown(key, input) {
      const confirm = key === "e" || key === "enter" || key === " ";
      const cancel = key === "x" || key === "shift" || key === "backspace";
      const left = key === "a" || key === "arrowleft";
      const right = key === "d" || key === "arrowright";
      const up = key === "w" || key === "arrowup";
      const down = key === "s" || key === "arrowdown";

      if (key === "q" && (this.state === "MAIN" || this.state === "ACT" || this.state === "ITEM" || this.state === "MERCY")) {
        const swapped = this.player.cycleWeapon();
        if (swapped) {
          Audio.sfx.select();
          const w = Data.ITEMS[this.player.weapon];
          if (this.state === "MAIN") {
            this.fullText = `* Equipped ${w.name}! (+${w.atk} ATK, ${w.hits}-hit ${w.slashStyle})`;
            this.charCount = 0;
            this.textTimer = 0;
          }
        } else {
          Audio.sfx.cancel();
        }
        return;
      }

      if (this.state === "MAIN") {
        if (left) {
          this.mainIdx = (this.mainIdx + 3) % 4;
          Audio.sfx.move();
        } else if (right) {
          this.mainIdx = (this.mainIdx + 1) % 4;
          Audio.sfx.move();
        } else if (confirm) {
          Audio.sfx.select();
          this.activateMainOption();
        }
      } else if (this.state === "ACT") {
        const count = this.def.acts.length;
        if (up || left) {
          this.subIdx = (this.subIdx + count - 1) % count;
          Audio.sfx.move();
        } else if (down || right) {
          this.subIdx = (this.subIdx + 1) % count;
          Audio.sfx.move();
        } else if (cancel) {
          Audio.sfx.cancel();
          this.returnToMain();
        } else if (confirm) {
          Audio.sfx.select();
          this.executeAct(this.def.acts[this.subIdx]);
        }
      } else if (this.state === "ITEM") {
        const heals = this.getUsableItems();
        if (cancel) {
          Audio.sfx.cancel();
          this.returnToMain();
          return;
        }
        if (heals.length === 0) return;
        if (up) {
          this.subIdx = (this.subIdx + heals.length - 1) % heals.length;
          Audio.sfx.move();
        } else if (down) {
          this.subIdx = (this.subIdx + 1) % heals.length;
          Audio.sfx.move();
        } else if (confirm) {
          Audio.sfx.select();
          this.useBattleItem(heals[this.subIdx]);
        }
      } else if (this.state === "MERCY") {
        const options = this.def.isBoss ? 1 : 2;
        if (up || down) {
          this.subIdx = (this.subIdx + 1) % options;
          Audio.sfx.move();
        } else if (cancel) {
          Audio.sfx.cancel();
          this.returnToMain();
        } else if (confirm) {
          Audio.sfx.select();
          this.executeMercy(this.subIdx);
        }
      } else if (this.state === "FIGHT_TARGET") {
        if (confirm) {
          this.lockFightStrike();
        }
      } else if (this.state === "TEXT") {
        if (cancel && this.charCount < this.fullText.length) {
          this.charCount = this.fullText.length;
        } else if (confirm) {
          if (this.charCount < this.fullText.length) {
            this.charCount = this.fullText.length;
          } else if (this.afterText) {
            Audio.sfx.select();
            const fn = this.afterText;
            this.afterText = null;
            fn();
          }
        }
      } else if (this.state === "ENEMY_SPEECH") {
        if (confirm) {
          this.beginDodgePhase();
        }
      } else if (this.state === "DODGE" && this.soul.mode === "blue") {
        if ((key === "w" || key === "arrowup") && this.soul.grounded) {
          this.soul.vy = -360;
          this.soul.grounded = false;
          Audio.sfx.jump();
        }
      }
    }

    handleKeyUp(key) {
      if (this.state === "DODGE" && this.soul.mode === "blue") {
        if ((key === "w" || key === "arrowup") && this.soul.vy < -140) {
          this.soul.vy *= 0.52;
        }
      }
    }

    handleClick(cx, cy) {
      // Allow clicking the 4 bottom battle buttons in MAIN or submenu states
      if (this.state === "MAIN" || this.state === "ACT" || this.state === "ITEM" || this.state === "MERCY") {
        const btnW = 148;
        const gap = 22;
        const startX = 68;
        const btnY = 505;
        const btnH = 48;
        for (let i = 0; i < 4; i++) {
          const bx = startX + i * (btnW + gap);
          if (cx >= bx && cx <= bx + btnW && cy >= btnY && cy <= btnY + btnH) {
            this.mainIdx = i;
            Audio.sfx.select();
            this.activateMainOption();
            return;
          }
        }
      }

      if (this.state === "ACT") {
        for (let i = 0; i < this.def.acts.length; i++) {
          const col = i % 2;
          const row = Math.floor(i / 2);
          const ax = this.box.x + 30 + col * 310;
          const ay = this.box.y + 26 + row * 48;
          if (cx >= ax && cx <= ax + 290 && cy >= ay && cy <= ay + 38) {
            this.subIdx = i;
            Audio.sfx.select();
            this.executeAct(this.def.acts[i]);
            return;
          }
        }
      } else if (this.state === "ITEM") {
        const heals = this.getUsableItems().slice(0, 4);
        for (let i = 0; i < heals.length; i++) {
          const iy = this.box.y + 22 + i * 32;
          if (cx >= this.box.x + 20 && cx <= this.box.x + this.box.w - 20 && cy >= iy && cy <= iy + 28) {
            this.subIdx = i;
            Audio.sfx.select();
            this.useBattleItem(heals[i]);
            return;
          }
        }
      } else if (this.state === "MERCY") {
        const options = this.def.isBoss ? 1 : 2;
        for (let i = 0; i < options; i++) {
          const my = this.box.y + 30 + i * 48;
          if (cx >= this.box.x + 20 && cx <= this.box.x + 320 && cy >= my && cy <= my + 38) {
            this.subIdx = i;
            Audio.sfx.select();
            this.executeMercy(i);
            return;
          }
        }
      } else if (this.state === "FIGHT_TARGET") {
        this.lockFightStrike();
      } else if (this.state === "TEXT") {
        if (this.charCount < this.fullText.length) {
          this.charCount = this.fullText.length;
        } else if (this.afterText) {
          Audio.sfx.select();
          const fn = this.afterText;
          this.afterText = null;
          fn();
        }
      } else if (this.state === "ENEMY_SPEECH") {
        this.beginDodgePhase();
      }
    }

    activateMainOption() {
      this.subIdx = 0;
      if (this.mainIdx === 0) {
        this.state = "FIGHT_TARGET";
        const w = Data.ITEMS[this.player.weapon] || Data.ITEMS.stick;
        const hits = w.hits || 1;
        this.fightBars = [];
        for (let i = 0; i < hits; i++) {
          this.fightBars.push({
            x: 95 - i * 115,
            speed: w.barSpeed || 440,
            locked: false,
            accuracy: 0,
            missed: false
          });
        }
      } else if (this.mainIdx === 1) {
        this.state = "ACT";
      } else if (this.mainIdx === 2) {
        this.state = "ITEM";
      } else if (this.mainIdx === 3) {
        this.state = "MERCY";
      }
    }

    getUsableItems() {
      return this.player.inventory.filter((id) => Data.ITEMS[id] && Data.ITEMS[id].type === "heal");
    }

    lockFightStrike() {
      const bar = this.fightBars.find((b) => !b.locked && b.x >= 95);
      if (!bar) return;

      const center = 400;
      const dist = Math.abs(bar.x - center);
      const maxDist = 290;
      bar.accuracy = Math.max(0, 1 - dist / maxDist);
      bar.locked = true;
      Audio.sfx.slash();

      if (this.fightBars.every((b) => b.locked)) {
        this.resolveFightBars();
      }
    }

    resolveFightBars() {
      const w = Data.ITEMS[this.player.weapon] || Data.ITEMS.stick;
      const valid = this.fightBars.filter((b) => !b.missed && b.accuracy > 0);
      this.activeSlashStyle = w.slashStyle || "slash";
      this.activeSlashColor = w.color || "#ff2233";

      if (valid.length === 0) {
        this.lastDamage = 0;
        this.floatingText = { text: "MISS", x: 400, y: 120, vy: -25, color: "#bbbbbb" };
        this.state = "FIGHT_ANIM";
        this.fightAnimTimer = 0.55;
        return;
      }

      const avgAcc = valid.reduce((sum, b) => sum + b.accuracy, 0) / this.fightBars.length;
      const hitRatio = valid.length / this.fightBars.length;
      const totalAtk = this.player.getTotalAtk();
      const raw = Math.max(3, totalAtk - Math.floor(this.enemy.def * 0.45));
      const dmg = Math.max(2, Math.round(raw * (0.55 + avgAcc * 1.35) * (0.65 + 0.35 * hitRatio)));

      if (w.bonusMercy) {
        this.enemy.mercy = Math.min(100, this.enemy.mercy + w.bonusMercy);
      }

      this.lastDamage = dmg;
      this.state = "FIGHT_ANIM";
      this.fightAnimTimer = 0.72;
      this.enemyHurtTimer = 0.45;
      this.enemy.hp = Math.max(0, this.enemy.hp - dmg);
      const isCrit = avgAcc > 0.85 && hitRatio === 1;
      this.floatingText = {
        text: isCrit ? `${dmg}!` : `${dmg}`,
        x: 400,
        y: 120,
        vy: -35,
        color: isCrit ? "#ffff00" : this.activeSlashColor
      };
      setTimeout(() => {
        if (this.state === "FIGHT_ANIM") Audio.sfx.hit();
      }, 150);
    }

    executeAct(act) {
      if (act.mercyGain) {
        this.enemy.mercy = Math.min(100, this.enemy.mercy + act.mercyGain);
      }
      if (act.atkDrop) {
        this.enemy.atk = Math.max(4, this.enemy.atk - act.atkDrop);
      }
      let msg = act.text;
      if (this.isSpareable() && act.mercyGain > 0) {
        msg += `\n* (${this.def.name}'s name turned YELLOW! Use MERCY -> Spare!)`;
      }
      this.showText(msg, () => this.startEnemySpeech());
    }

    useBattleItem(itemId) {
      const item = Data.ITEMS[itemId];
      const idx = this.player.inventory.indexOf(itemId);
      if (idx >= 0) this.player.inventory.splice(idx, 1);

      const before = this.player.hp;
      this.player.hp = Math.min(this.player.maxHp, this.player.hp + item.heal);
      const healed = this.player.hp - before;
      if (item.speedBoost) {
        this.soul.speedBoost = item.speedBoost;
      }
      Audio.sfx.heal();
      const extra = item.speedBoost ? "\n* Your SOUL feels faster!" : "";
      const healLabel = this.player.hp >= this.player.maxHp ? "Your HP was maxed out!" : `You recovered ${healed} HP!`;
      this.showText(`* You ate the ${item.name}.\n* ${healLabel}${extra}`, () => this.startEnemySpeech());
    }

    executeMercy(idx) {
      if (idx === 0) {
        if (this.isSpareable()) {
          Audio.sfx.spare();
          this.pendingOutcome = {
            result: "win_spare",
            xp: this.def.xpSpare,
            gold: this.def.gold,
            overworldId: this.overworldEnemyId,
            isBoss: this.def.isBoss
          };
          this.showText(
            `* YOU WON (MERCY)!\n* You earned ${this.def.xpSpare} EXP and ${this.def.gold} GOLD!`,
            () => {
              this.state = "END";
              this.onComplete(this.pendingOutcome);
            }
          );
        } else {
          this.showText(`* ${this.def.name} isn't ready to be spared yet.\n* Try ACTing first!`, () => this.startEnemySpeech());
        }
      } else {
        // Flee
        if (Math.random() < 0.78) {
          this.pendingOutcome = { result: "flee", xp: 0, gold: 0, overworldId: null, isBoss: false };
          this.showText("* Escaped safely... You gained 0 EXP.", () => {
            this.state = "END";
            this.onComplete(this.pendingOutcome);
          });
        } else {
          this.showText("* Couldn't get away!", () => this.startEnemySpeech());
        }
      }
    }

    startEnemySpeech() {
      const speeches = this.def.speech;
      this.speechText = speeches[this.enemy.turnCount % speeches.length];
      this.state = "ENEMY_SPEECH";
      this.speechTimer = 1.35;
      // Pick next attack pattern
      const patterns = this.def.patterns;
      this.patternName = patterns[this.enemy.turnCount % patterns.length];
      this.enemy.turnCount++;

      // Resize box cleanly based on pattern
      if (this.patternName === "cryo_blue_soul_lances" || this.patternName === "malakor_blue_jump") {
        this.setBox(220, 245, 360, 190);
      } else {
        this.setBox(270, 240, 260, 195);
      }
    }

    beginDodgePhase() {
      this.state = "DODGE";
      this.bullets = [];
      this.patternClock = 0;
      this.dodgeTimer = 0;
      this.dodgeDuration = this.def.isBoss ? 7.2 : 5.6;

      const isBlueSoul = this.patternName === "cryo_blue_soul_lances" || this.patternName === "malakor_blue_jump";
      this.soul.mode = isBlueSoul ? "blue" : "red";
      this.soul.x = this.targetBox.x + this.targetBox.w / 2;
      this.soul.y = isBlueSoul ? this.targetBox.y + this.targetBox.h - 20 : this.targetBox.y + this.targetBox.h / 2;
      this.soul.vx = 0;
      this.soul.vy = 0;
      this.soul.grounded = isBlueSoul;
    }

    spawnBullet(b) {
      this.bullets.push(Object.assign({
        x: 400,
        y: 300,
        vx: 0,
        vy: 0,
        r: 7,
        w: 14,
        h: 14,
        shape: "circle", // "circle" or "rect"
        colorType: "white", // "white", "blue", "orange", "green"
        age: 0,
        life: 8,
        update: null
      }, b));
    }

    stepPattern(dt) {
      const bx = this.box.x;
      const by = this.box.y;
      const bw = this.box.w;
      const bh = this.box.h;
      const prev = this.patternClock;
      this.patternClock += dt;
      const tick = (interval) => Math.floor(this.patternClock / interval) > Math.floor(prev / interval);

      switch (this.patternName) {
        case "rain_sparks": {
          if (tick(0.28)) {
            this.spawnBullet({
              x: bx + 16 + Math.random() * (bw - 32),
              y: by - 14,
              vx: (Math.random() - 0.5) * 40,
              vy: 145 + Math.random() * 45,
              r: 6
            });
          }
          break;
        }
        case "side_drifters": {
          if (tick(0.36)) {
            const fromLeft = Math.random() < 0.5;
            this.spawnBullet({
              x: fromLeft ? bx - 12 : bx + bw + 12,
              y: by + 20 + Math.random() * (bh - 40),
              vx: fromLeft ? 135 : -135,
              vy: Math.sin(this.patternClock * 3) * 35,
              r: 7
            });
          }
          break;
        }
        case "bone_hops": {
          if (tick(0.62)) {
            const fromLeft = Math.floor(this.patternClock / 0.62) % 2 === 0;
            const h = 34 + Math.random() * 48;
            this.spawnBullet({
              shape: "rect",
              x: fromLeft ? bx - 14 : bx + bw + 14,
              y: by + bh - h / 2 - 4,
              w: 12,
              h: h,
              vx: fromLeft ? 165 : -165,
              vy: 0
            });
          }
          break;
        }
        case "orbit_bones": {
          if (tick(0.42)) {
            const angle = this.patternClock * 2.1;
            const cx = bx + bw / 2;
            const cy = by + bh / 2;
            const sx = cx + Math.cos(angle) * 145;
            const sy = cy + Math.sin(angle) * 120;
            const dx = cx - sx;
            const dy = cy - sy;
            const len = Math.hypot(dx, dy) || 1;
            this.spawnBullet({
              x: sx,
              y: sy,
              vx: (dx / len) * 135,
              vy: (dy / len) * 135,
              r: 7
            });
          }
          break;
        }
        case "vesper_lanterns": {
          if (tick(0.34)) {
            const lane = Math.floor(Math.random() * 4);
            const sx = bx + 32 + lane * ((bw - 64) / 3);
            this.spawnBullet({
              x: sx,
              y: by - 16,
              vx: 0,
              vy: 155,
              r: 8,
              colorType: Math.random() < 0.14 ? "green" : "white"
            });
          }
          break;
        }
        case "pillar_sweep": {
          if (tick(0.85)) {
            const fromLeft = Math.floor(this.patternClock / 0.85) % 2 === 0;
            const gapY = by + 40 + Math.random() * (bh - 80);
            // Top bar and bottom bar leaving a clear gap
            this.spawnBullet({
              shape: "rect",
              x: fromLeft ? bx - 16 : bx + bw + 16,
              y: (by + gapY - 28) / 2,
              w: 14,
              h: Math.max(18, gapY - 28 - by),
              vx: fromLeft ? 140 : -140,
              vy: 0
            });
            this.spawnBullet({
              shape: "rect",
              x: fromLeft ? bx - 16 : bx + bw + 16,
              y: (gapY + 28 + by + bh) / 2,
              w: 14,
              h: Math.max(18, by + bh - (gapY + 28)),
              vx: fromLeft ? 140 : -140,
              vy: 0
            });
          }
          break;
        }
        case "spiral_ember": {
          if (tick(0.22)) {
            const a = this.patternClock * 3.4;
            const ox = bx + bw / 2;
            const oy = by - 25;
            this.spawnBullet({
              x: ox,
              y: oy,
              vx: Math.cos(a) * 145,
              vy: Math.abs(Math.sin(a)) * 120 + 65,
              r: 6
            });
          }
          break;
        }
        case "vesper_cross": {
          if (tick(0.5)) {
            this.spawnBullet({
              x: bx + Math.random() * bw,
              y: by - 10,
              vx: (this.soul.x - (bx + bw / 2)) * 0.45,
              vy: 165,
              r: 7
            });
            this.spawnBullet({
              x: bx - 10,
              y: by + Math.random() * bh,
              vx: 155,
              vy: 0,
              r: 6
            });
          }
          break;
        }
        case "blue_ice_wave": {
          if (tick(0.95)) {
            const isBlue = Math.floor(this.patternClock / 0.95) % 2 === 1;
            this.spawnBullet({
              shape: "rect",
              x: bx + bw + 16,
              y: by + bh / 2,
              w: 18,
              h: bh - 12,
              vx: -175,
              vy: 0,
              colorType: isBlue ? "blue" : "white"
            });
            if (!isBlue) {
              // Give a small gap at top or bottom if white, actually let's shrink height when white!
              this.bullets[this.bullets.length - 1].h = bh * 0.52;
              this.bullets[this.bullets.length - 1].y = Math.random() < 0.5 ? by + bh * 0.28 : by + bh * 0.72;
            }
          }
          break;
        }
        case "slime_bounce": {
          if (tick(0.45)) {
            const startX = bx + 20 + Math.random() * (bw - 40);
            this.spawnBullet({
              x: startX,
              y: by - 10,
              vx: (Math.random() - 0.5) * 120,
              vy: 130,
              r: 7,
              update: (b, step) => {
                if (b.y > by + bh - 8) {
                  b.y = by + bh - 8;
                  b.vy = -Math.abs(b.vy) * 0.92;
                }
                if (b.x < bx + 8 || b.x > bx + bw - 8) b.vx *= -1;
                b.vy += 190 * step;
              }
            });
          }
          break;
        }
        case "orange_sweep": {
          if (tick(0.85)) {
            const idx = Math.floor(this.patternClock / 0.85);
            const isOrange = idx % 2 === 0;
            this.spawnBullet({
              shape: "rect",
              x: bx - 16,
              y: by + bh / 2,
              w: 18,
              h: isOrange ? bh - 10 : bh * 0.55,
              vx: 175,
              vy: 0,
              colorType: isOrange ? "orange" : "white"
            });
          }
          break;
        }
        case "lance_rain": {
          if (tick(0.32)) {
            this.spawnBullet({
              shape: "rect",
              x: bx + 16 + Math.random() * (bw - 32),
              y: by - 20,
              w: 8,
              h: 24,
              vx: 0,
              vy: 210,
              colorType: Math.random() < 0.25 ? "blue" : "white"
            });
          }
          break;
        }
        case "cryo_color_test": {
          if (tick(0.82)) {
            const seq = Math.floor(this.patternClock / 0.82) % 3;
            const cType = seq === 0 ? "blue" : seq === 1 ? "orange" : "white";
            const fromLeft = seq % 2 === 0;
            this.spawnBullet({
              shape: "rect",
              x: fromLeft ? bx - 16 : bx + bw + 16,
              y: cType === "white" ? by + bh * 0.65 : by + bh / 2,
              w: 20,
              h: cType === "white" ? bh * 0.55 : bh - 10,
              vx: fromLeft ? 195 : -195,
              vy: 0,
              colorType: cType
            });
          }
          break;
        }
        case "cryo_blue_soul_lances": {
          // Gravity platformer pattern! Jump with W over low ice spikes and duck under high ones
          if (tick(0.68)) {
            const low = Math.random() < 0.72;
            const fromLeft = Math.floor(this.patternClock / 0.68) % 2 === 0;
            const h = low ? 38 + Math.random() * 24 : 44;
            this.spawnBullet({
              shape: "rect",
              x: fromLeft ? bx - 16 : bx + bw + 16,
              y: low ? by + bh - h / 2 - 2 : by + 56,
              w: 14,
              h,
              vx: fromLeft ? 190 : -190,
              vy: 0,
              colorType: Math.random() < 0.14 ? "green" : "white"
            });
          }
          break;
        }
        case "cryo_blizzard": {
          if (tick(0.18)) {
            this.spawnBullet({
              x: bx + bw + 10,
              y: by + 10 + Math.random() * (bh - 20),
              vx: -170 - Math.random() * 55,
              vy: 35 + (Math.random() - 0.5) * 40,
              r: 6,
              colorType: Math.random() < 0.16 ? "blue" : "white"
            });
          }
          break;
        }
        case "cryo_cross_storm": {
          if (tick(0.35)) {
            const side = Math.floor(Math.random() * 4);
            let x, y, vx, vy;
            if (side === 0) { x = bx + Math.random() * bw; y = by - 12; vx = 0; vy = 165; }
            else if (side === 1) { x = bx + Math.random() * bw; y = by + bh + 12; vx = 0; vy = -165; }
            else if (side === 2) { x = bx - 12; y = by + Math.random() * bh; vx = 165; vy = 0; }
            else { x = bx + bw + 12; y = by + Math.random() * bh; vx = -165; vy = 0; }
            this.spawnBullet({
              x, y, vx, vy, r: 6,
              colorType: Math.random() < 0.2 ? "orange" : "white"
            });
          }
          break;
        }
        case "ember_ring": {
          if (tick(0.75)) {
            const cx = bx + bw / 2;
            const cy = by + bh / 2;
            const gapAngle = Math.random() * Math.PI * 2;
            for (let i = 0; i < 10; i++) {
              const a = (i / 10) * Math.PI * 2;
              if (Math.abs(Math.atan2(Math.sin(a - gapAngle), Math.cos(a - gapAngle))) < 0.45) continue;
              const dist = 145;
              this.spawnBullet({
                x: cx + Math.cos(a) * dist,
                y: cy + Math.sin(a) * dist,
                vx: -Math.cos(a) * 125,
                vy: -Math.sin(a) * 125,
                r: 6
              });
            }
          }
          break;
        }
        case "wraith_crossfire": {
          if (tick(0.28)) {
            const fromTop = Math.random() < 0.5;
            this.spawnBullet({
              x: fromTop ? bx + 14 + Math.random() * (bw - 28) : (Math.random() < 0.5 ? bx - 10 : bx + bw + 10),
              y: fromTop ? by - 10 : by + 14 + Math.random() * (bh - 28),
              vx: fromTop ? 0 : (Math.random() < 0.5 ? 165 : -165),
              vy: fromTop ? 165 : 0,
              r: 6
            });
          }
          break;
        }
        case "spear_cage": {
          if (tick(0.45)) {
            // Aimed golden spear from edges toward player's current spot
            const angle = Math.random() * Math.PI * 2;
            const sx = bx + bw / 2 + Math.cos(angle) * 165;
            const sy = by + bh / 2 + Math.sin(angle) * 145;
            const dx = this.soul.x - sx;
            const dy = this.soul.y - sy;
            const len = Math.hypot(dx, dy) || 1;
            this.spawnBullet({
              shape: "rect",
              x: sx,
              y: sy,
              w: 12,
              h: 12,
              vx: (dx / len) * 185,
              vy: (dy / len) * 185,
              colorType: Math.random() < 0.15 ? "orange" : "white"
            });
          }
          break;
        }
        case "gold_stars": {
          if (tick(0.24)) {
            this.spawnBullet({
              x: bx + Math.random() * bw,
              y: by - 12,
              vx: Math.sin(this.patternClock * 4) * 65,
              vy: 175,
              r: 7,
              colorType: Math.random() < 0.12 ? "green" : "white"
            });
          }
          break;
        }
        case "malakor_stars": {
          if (tick(0.22)) {
            const a = this.patternClock * 3.8;
            const cx = bx + bw / 2;
            const cy = by - 28;
            this.spawnBullet({
              x: cx + Math.cos(a) * 40,
              y: cy,
              vx: Math.cos(a) * 140,
              vy: 145,
              r: 7
            });
          }
          if (tick(1.1)) {
            this.spawnBullet({
              x: bx + bw / 2,
              y: by - 12,
              vx: 0,
              vy: 115,
              r: 8,
              colorType: "green"
            });
          }
          break;
        }
        case "malakor_blue_jump": {
          if (tick(0.58)) {
            const idx = Math.floor(this.patternClock / 0.58);
            const fromLeft = idx % 2 === 0;
            const isBlue = idx % 4 === 3;
            const h = isBlue ? bh - 12 : 42 + Math.random() * 24;
            this.spawnBullet({
              shape: "rect",
              x: fromLeft ? bx - 16 : bx + bw + 16,
              y: isBlue ? by + bh / 2 : by + bh - h / 2 - 2,
              w: 16,
              h,
              vx: fromLeft ? 205 : -205,
              vy: 0,
              colorType: isBlue ? "blue" : "white"
            });
          }
          break;
        }
        case "malakor_color_carousel": {
          if (tick(0.75)) {
            const idx = Math.floor(this.patternClock / 0.75);
            const cType = idx % 2 === 0 ? "orange" : "blue";
            const fromLeft = idx % 2 === 0;
            this.spawnBullet({
              shape: "rect",
              x: fromLeft ? bx - 16 : bx + bw + 16,
              y: by + bh / 2,
              w: 20,
              h: bh - 10,
              vx: fromLeft ? 195 : -195,
              vy: 0,
              colorType: cType
            });
          }
          if (tick(0.36)) {
            this.spawnBullet({
              x: bx + 16 + Math.random() * (bw - 32),
              y: by - 10,
              vx: 0,
              vy: 155,
              r: 6
            });
          }
          break;
        }
        case "malakor_final_storm": {
          if (tick(0.20)) {
            const cx = bx + bw / 2;
            const cy = by + bh / 2;
            const a = this.patternClock * 4.7;
            const sx = cx + Math.cos(a) * 165;
            const sy = cy + Math.sin(a) * 140;
            this.spawnBullet({
              x: sx,
              y: sy,
              vx: -Math.cos(a) * 155,
              vy: -Math.sin(a) * 155,
              r: 6,
              colorType: Math.random() < 0.14 ? "green" : "white"
            });
          }
          break;
        }
      }
    }

    update(dt, input) {
      this.time += dt;

      // Smooth battle box lerp
      const k = Math.min(1, dt * 12);
      this.box.x += (this.targetBox.x - this.box.x) * k;
      this.box.y += (this.targetBox.y - this.box.y) * k;
      this.box.w += (this.targetBox.w - this.box.w) * k;
      this.box.h += (this.targetBox.h - this.box.h) * k;

      if (this.enemyHurtTimer > 0) this.enemyHurtTimer -= dt;
      if (this.floatingText) {
        this.floatingText.y += this.floatingText.vy * dt;
      }

      // Particles
      for (let i = this.particles.length - 1; i >= 0; i--) {
        const p = this.particles[i];
        p.x += p.vx * dt;
        p.y += p.vy * dt;
        p.life -= dt;
        if (p.life <= 0) this.particles.splice(i, 1);
      }

      // Typewriter
      if ((this.state === "TEXT" || this.state === "MAIN") && this.charCount < this.fullText.length) {
        this.textTimer += dt;
        while (this.textTimer >= 0.024 && this.charCount < this.fullText.length) {
          this.textTimer -= 0.024;
          const ch = this.fullText[this.charCount];
          this.charCount++;
          if (ch !== " " && ch !== "\n" && this.charCount % 2 === 0) {
            Audio.sfx.blip("default");
          }
        }
      }

      if (this.state === "FIGHT_TARGET") {
        for (const bar of this.fightBars) {
          if (bar.locked) continue;
          bar.x += bar.speed * dt;
          if (bar.x > 695) {
            bar.locked = true;
            bar.missed = true;
            bar.accuracy = 0;
          }
        }
        if (this.fightBars.every((b) => b.locked)) {
          this.resolveFightBars();
        }
      } else if (this.state === "FIGHT_ANIM") {
        this.fightAnimTimer -= dt;
        if (this.fightAnimTimer <= 0) {
          this.floatingText = null;
          if (this.enemy.hp <= 0) {
            Audio.sfx.spare();
            this.pendingOutcome = {
              result: "win_fight",
              xp: this.def.xpFight,
              gold: this.def.gold,
              overworldId: this.overworldEnemyId,
              isBoss: this.def.isBoss
            };
            this.showText(
              `* YOU WON!\n* You earned ${this.def.xpFight} EXP and ${this.def.gold} GOLD!`,
              () => {
                this.state = "END";
                this.onComplete(this.pendingOutcome);
              }
            );
          } else {
            this.startEnemySpeech();
          }
        }
      } else if (this.state === "ENEMY_SPEECH") {
        this.speechTimer -= dt;
        if (this.speechTimer <= 0) {
          this.beginDodgePhase();
        }
      } else if (this.state === "DODGE") {
        this.updateDodge(dt, input);
      }
    }

    updateDodge(dt, input) {
      this.dodgeTimer += dt;
      if (this.soul.iframes > 0) this.soul.iframes -= dt;

      // Read WASD + Arrows
      let mx = 0;
      let my = 0;
      if (input.isDown("a") || input.isDown("arrowleft")) mx -= 1;
      if (input.isDown("d") || input.isDown("arrowright")) mx += 1;
      if (input.isDown("w") || input.isDown("arrowup")) my -= 1;
      if (input.isDown("s") || input.isDown("arrowdown")) my += 1;

      const slow = input.isDown("x") || input.isDown("shift") ? 0.56 : 1;
      const moveSpeed = (195 + this.soul.speedBoost) * slow;

      const prevX = this.soul.x;
      const prevY = this.soul.y;

      if (this.soul.mode === "red") {
        if (mx !== 0 && my !== 0) {
          mx *= 0.7071;
          my *= 0.7071;
        }
        this.soul.x += mx * moveSpeed * dt;
        this.soul.y += my * moveSpeed * dt;
      } else {
        // Blue soul gravity mode
        this.soul.x += mx * moveSpeed * dt;
        if ((input.isDown("w") || input.isDown("arrowup")) && this.soul.grounded) {
          this.soul.vy = -360;
          this.soul.grounded = false;
          Audio.sfx.jump();
        }
        this.soul.vy += 900 * dt;
        this.soul.y += this.soul.vy * dt;
      }

      // Clamp inside battle box
      const pad = 12;
      const minX = this.box.x + pad;
      const maxX = this.box.x + this.box.w - pad;
      const minY = this.box.y + pad;
      const maxY = this.box.y + this.box.h - pad;

      this.soul.x = Math.max(minX, Math.min(maxX, this.soul.x));
      if (this.soul.y >= maxY) {
        this.soul.y = maxY;
        this.soul.vy = 0;
        this.soul.grounded = true;
      } else if (this.soul.y < minY) {
        this.soul.y = minY;
        if (this.soul.vy < 0) this.soul.vy = 0;
      }

      const distMoved = Math.hypot(this.soul.x - prevX, this.soul.y - prevY);
      this.soul.movedThisFrame = distMoved > 0.35;

      // Spawn & update bullets
      this.stepPattern(dt);

      const soulR = 6.5;
      for (let i = this.bullets.length - 1; i >= 0; i--) {
        const b = this.bullets[i];
        b.age += dt;
        if (b.update) {
          b.update(b, dt);
        } else {
          b.x += b.vx * dt;
          b.y += b.vy * dt;
        }
        if (b.age > b.life || b.x < 100 || b.x > 700 || b.y < 100 || b.y > 540) {
          this.bullets.splice(i, 1);
          continue;
        }

        // Collision check
        let hit = false;
        if (b.shape === "rect") {
          const hw = b.w / 2;
          const hh = b.h / 2;
          const cx = Math.max(b.x - hw, Math.min(this.soul.x, b.x + hw));
          const cy = Math.max(b.y - hh, Math.min(this.soul.y, b.y + hh));
          hit = Math.hypot(this.soul.x - cx, this.soul.y - cy) < soulR;
        } else {
          hit = Math.hypot(this.soul.x - b.x, this.soul.y - b.y) < (soulR + b.r - 1);
        }

        if (hit) {
          if (b.colorType === "green") {
            this.player.hp = Math.min(this.player.maxHp, this.player.hp + 3);
            Audio.sfx.heal();
            this.bullets.splice(i, 1);
            continue;
          }
          const ruleHurt =
            b.colorType === "white" ||
            (b.colorType === "blue" && this.soul.movedThisFrame) ||
            (b.colorType === "orange" && !this.soul.movedThisFrame);

          if (ruleHurt && this.soul.iframes <= 0) {
            const defMitigation = Math.floor(this.player.getTotalDef() * 0.35);
            const dmg = Math.max(1, this.enemy.atk - defMitigation);
            this.player.hp = Math.max(0, this.player.hp - dmg);
            this.soul.iframes = 0.85;
            Audio.sfx.hurt();
            for (let k = 0; k < 8; k++) {
              this.particles.push({
                x: this.soul.x,
                y: this.soul.y,
                vx: (Math.random() - 0.5) * 180,
                vy: (Math.random() - 0.5) * 180,
                life: 0.35,
                color: "#ff2233"
              });
            }
            if (this.player.hp <= 0) {
              this.state = "END";
              this.onComplete({ result: "gameover" });
              return;
            }
          }
        }
      }

      if (this.dodgeTimer >= this.dodgeDuration) {
        this.bullets = [];
        this.soul.mode = "red";
        this.returnToMain();
      }
    }

    drawWrappedText(ctx, text, x, y, maxW, lineHeight) {
      const paragraphs = text.split("\n");
      let cy = y;
      for (const para of paragraphs) {
        const words = para.split(" ");
        let line = "";
        for (let i = 0; i < words.length; i++) {
          const test = line ? `${line} ${words[i]}` : words[i];
          if (ctx.measureText(test).width > maxW && line) {
            ctx.fillText(line, x, cy);
            line = words[i];
            cy += lineHeight;
          } else {
            line = test;
          }
        }
        if (line) {
          ctx.fillText(line, x, cy);
          cy += lineHeight;
        }
      }
    }

    render(ctx) {
      // Background
      ctx.fillStyle = "#000";
      ctx.fillRect(0, 0, 800, 600);

      // Subtle arena grid lines behind monster (classic Undertale green/gray vibe)
      ctx.strokeStyle = this.def.isBoss ? "#25142b" : "#15261a";
      ctx.lineWidth = 2;
      for (let gx = 40; gx <= 760; gx += 60) {
        ctx.beginPath();
        ctx.moveTo(gx, 16);
        ctx.lineTo(gx, 240);
        ctx.stroke();
      }
      ctx.strokeRect(40, 16, 720, 224);

      // Enemy Sprite
      Sprites.drawMonsterArt(
        ctx,
        this.def.sprite,
        400,
        135,
        this.def.isBoss ? 1.05 : 0.92,
        this.time,
        this.enemyHurtTimer > 0,
        this.isSpareable()
      );

      // Enemy Name & HP / Mercy indicator
      ctx.font = "bold 15px 'Courier New', monospace";
      ctx.textAlign = "center";
      ctx.fillStyle = this.isSpareable() ? "#ffff55" : "#ffffff";
      ctx.fillText(this.def.name.toUpperCase(), 400, 34);

      // Enemy HP bar
      ctx.fillStyle = "#333";
      ctx.fillRect(320, 42, 160, 8);
      ctx.fillStyle = "#38ff6a";
      ctx.fillRect(320, 42, Math.max(0, (this.enemy.hp / this.enemy.maxHp) * 160), 8);

      // Mercy progress mini-bar
      ctx.fillStyle = "#222";
      ctx.fillRect(320, 52, 160, 4);
      ctx.fillStyle = "#ffff44";
      ctx.fillRect(320, 52, Math.min(160, (this.enemy.mercy / this.def.spareThreshold) * 160), 4);

      // Enemy speech bubble during ENEMY_SPEECH or first 1.5s of DODGE
      if (this.state === "ENEMY_SPEECH" || (this.state === "DODGE" && this.dodgeTimer < 1.8)) {
        ctx.save();
        ctx.fillStyle = "#fff";
        ctx.fillRect(495, 72, 235, 68);
        ctx.beginPath();
        ctx.moveTo(495, 102);
        ctx.lineTo(474, 114);
        ctx.lineTo(495, 120);
        ctx.closePath();
        ctx.fill();
        ctx.fillStyle = "#000";
        ctx.font = "bold 13px 'Courier New', monospace";
        ctx.textAlign = "left";
        this.drawWrappedText(ctx, this.speechText, 507, 94, 210, 17);
        ctx.restore();
      }

      // Floating damage text & custom weapon slash
      if (this.state === "FIGHT_ANIM") {
        ctx.save();
        const p = 1 - Math.max(0, this.fightAnimTimer / 0.72);
        if (p < 0.55 && this.lastDamage > 0) {
          const prog = Math.min(1, p / 0.42);
          ctx.strokeStyle = this.activeSlashColor;
          ctx.fillStyle = this.activeSlashColor;
          ctx.lineWidth = 5;
          if (this.activeSlashStyle === "dagger") {
            ctx.beginPath();
            ctx.moveTo(355, 85);
            ctx.lineTo(355 + 90 * prog, 85 + 90 * prog);
            ctx.moveTo(445, 85);
            ctx.lineTo(445 - 90 * prog, 85 + 90 * prog);
            ctx.stroke();
          } else if (this.activeSlashStyle === "runes") {
            ctx.beginPath();
            ctx.arc(400, 130, 15 + prog * 65, 0, Math.PI * 2);
            ctx.stroke();
            ctx.strokeRect(365, 95, 70, 70);
          } else if (this.activeSlashStyle === "frost") {
            ctx.beginPath();
            ctx.moveTo(340, 100);
            ctx.lineTo(340 + 120 * prog, 100 + 60 * prog);
            ctx.moveTo(350, 160);
            ctx.lineTo(350 + 110 * prog, 160 - 70 * prog);
            ctx.stroke();
          } else if (this.activeSlashStyle === "pan") {
            ctx.lineWidth = 4;
            ctx.beginPath();
            ctx.arc(400, 130, 12 + prog * 55, 0, Math.PI * 2);
            ctx.stroke();
            ctx.beginPath();
            ctx.arc(400, 130, 6 + prog * 30, 0, Math.PI * 2);
            ctx.stroke();
          } else if (this.activeSlashStyle === "starlight") {
            ctx.lineWidth = 5;
            ctx.beginPath();
            ctx.moveTo(335, 75);
            ctx.lineTo(335 + 130 * prog, 75 + 110 * prog);
            ctx.moveTo(465, 75);
            ctx.lineTo(465 - 130 * prog, 75 + 110 * prog);
            ctx.moveTo(400, 60);
            ctx.lineTo(400, 60 + 140 * prog);
            ctx.stroke();
          } else {
            ctx.beginPath();
            ctx.moveTo(355, 85);
            ctx.lineTo(355 + 90 * prog, 85 + 95 * prog);
            ctx.stroke();
          }
        }
        if (this.floatingText) {
          ctx.font = "bold 28px 'Courier New', monospace";
          ctx.textAlign = "center";
          ctx.fillStyle = this.floatingText.color;
          ctx.fillText(this.floatingText.text, this.floatingText.x, this.floatingText.y);
        }
        ctx.restore();
      }

      // Top-left Weapon Badge inside Battle Arena
      const eqWpn = Data.ITEMS[this.player.weapon] || Data.ITEMS.stick;
      ctx.save();
      ctx.fillStyle = "rgba(0,0,0,0.75)";
      ctx.fillRect(52, 26, 224, 42);
      ctx.strokeStyle = eqWpn.color || "#fff";
      ctx.lineWidth = 1.5;
      ctx.strokeRect(52, 26, 224, 42);
      ctx.textAlign = "left";
      ctx.font = "bold 12px 'Courier New', monospace";
      ctx.fillStyle = eqWpn.color || "#fff";
      ctx.fillText(`WPN: ${eqWpn.name.toUpperCase()}`, 62, 43);
      ctx.fillStyle = "#aaa";
      ctx.fillText(`+${eqWpn.atk} ATK | ${eqWpn.hits}-HIT | [Q] Swap`, 62, 60);
      ctx.restore();

      // Battle Box
      ctx.fillStyle = "#000";
      ctx.fillRect(this.box.x, this.box.y, this.box.w, this.box.h);
      ctx.strokeStyle = "#ffffff";
      ctx.lineWidth = 5;
      ctx.strokeRect(this.box.x, this.box.y, this.box.w, this.box.h);

      // Battle Box Contents
      ctx.textAlign = "left";
      if (this.state === "MAIN" || this.state === "TEXT") {
        ctx.font = "20px 'Courier New', monospace";
        ctx.fillStyle = "#ffffff";
        const shown = this.fullText.slice(0, this.charCount);
        this.drawWrappedText(ctx, shown, this.box.x + 24, this.box.y + 40, this.box.w - 48, 28);
        if (this.state === "TEXT" && this.charCount >= this.fullText.length) {
          ctx.font = "13px 'Courier New', monospace";
          ctx.fillStyle = "#ffff55";
          ctx.textAlign = "right";
          ctx.fillText("[E / Enter] Continue", this.box.x + this.box.w - 18, this.box.y + this.box.h - 14);
        }
      } else if (this.state === "FIGHT_TARGET") {
        // Classic eye-shaped target zone
        ctx.save();
        ctx.strokeStyle = "#666";
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.ellipse(400, this.box.y + this.box.h / 2, 290, 56, 0, 0, Math.PI * 2);
        ctx.stroke();
        // Colored accuracy zones
        ctx.fillStyle = "rgba(255, 60, 60, 0.25)";
        ctx.fillRect(110, this.box.y + 22, 580, 126);
        ctx.fillStyle = "rgba(255, 210, 40, 0.35)";
        ctx.fillRect(280, this.box.y + 22, 240, 126);
        ctx.fillStyle = "rgba(60, 255, 110, 0.45)";
        ctx.fillRect(382, this.box.y + 22, 36, 126);
        // Center line
        ctx.fillStyle = "#fff";
        ctx.fillRect(399, this.box.y + 18, 2, 134);
        // Moving Weapon Strike Bars
        const eqWpn = Data.ITEMS[this.player.weapon] || Data.ITEMS.stick;
        for (const bar of this.fightBars) {
          if (bar.x < 95 || bar.x > 700) continue;
          ctx.fillStyle = bar.locked ? (bar.missed ? "#666" : "#ffff55") : (eqWpn.color || "#ffffff");
          ctx.fillRect(bar.x - 5, this.box.y + 16, 10, 138);
          ctx.strokeStyle = "#000";
          ctx.lineWidth = 2;
          ctx.strokeRect(bar.x - 5, this.box.y + 16, 10, 138);
        }

        ctx.font = "bold 14px 'Courier New', monospace";
        ctx.fillStyle = "#ffff55";
        ctx.textAlign = "center";
        const leftCount = this.fightBars.filter((b) => !b.locked).length;
        ctx.fillText(
          `${eqWpn.name.toUpperCase()} (${leftCount}/${this.fightBars.length} LEFT) — PRESS [E / ENTER / SPACE]!`,
          400,
          this.box.y + this.box.h - 10
        );
        ctx.restore();
      } else if (this.state === "ACT") {
        ctx.font = "20px 'Courier New', monospace";
        this.def.acts.forEach((act, i) => {
          const col = i % 2;
          const row = Math.floor(i / 2);
          const ax = this.box.x + 58 + col * 310;
          const ay = this.box.y + 50 + row * 48;
          ctx.fillStyle = i === this.subIdx ? "#ffff55" : "#ffffff";
          ctx.fillText(`* ${act.name}`, ax, ay);
          if (i === this.subIdx) {
            Sprites.drawHeart(ctx, ax - 20, ay - 6, 14, "red", 1);
          }
        });
        ctx.font = "13px 'Courier New', monospace";
        ctx.fillStyle = "#999";
        ctx.fillText("[E] Select   [X] Back", this.box.x + 24, this.box.y + this.box.h - 14);
      } else if (this.state === "ITEM") {
        const heals = this.getUsableItems();
        ctx.font = "19px 'Courier New', monospace";
        if (heals.length === 0) {
          ctx.fillStyle = "#aaaaaa";
          ctx.fillText("* Your healing pocket is empty!", this.box.x + 32, this.box.y + 52);
        } else {
          heals.slice(0, 4).forEach((itemId, i) => {
            const item = Data.ITEMS[itemId];
            const iy = this.box.y + 44 + i * 32;
            ctx.fillStyle = i === this.subIdx ? "#ffff55" : "#ffffff";
            ctx.fillText(`* ${item.name} (+${item.heal === 999 ? "FULL" : item.heal} HP)`, this.box.x + 58, iy);
            if (i === this.subIdx) {
              Sprites.drawHeart(ctx, this.box.x + 36, iy - 6, 14, "red", 1);
            }
          });
        }
        ctx.font = "13px 'Courier New', monospace";
        ctx.fillStyle = "#999";
        ctx.fillText("[E] Use   [X] Back", this.box.x + 24, this.box.y + this.box.h - 14);
      } else if (this.state === "MERCY") {
        ctx.font = "21px 'Courier New', monospace";
        const spareCol = this.isSpareable() ? "#ffff55" : "#ffffff";
        ctx.fillStyle = spareCol;
        ctx.fillText(this.isSpareable() ? "* Spare (READY!)" : "* Spare", this.box.x + 58, this.box.y + 54);
        if (this.subIdx === 0) Sprites.drawHeart(ctx, this.box.x + 36, this.box.y + 48, 14, "red", 1);

        if (!this.def.isBoss) {
          ctx.fillStyle = "#ffffff";
          ctx.fillText("* Flee", this.box.x + 58, this.box.y + 102);
          if (this.subIdx === 1) Sprites.drawHeart(ctx, this.box.x + 36, this.box.y + 96, 14, "red", 1);
        } else {
          ctx.font = "15px 'Courier New', monospace";
          ctx.fillStyle = "#777";
          ctx.fillText("* (You cannot flee from a Guardian.)", this.box.x + 58, this.box.y + 102);
        }
      } else if (this.state === "DODGE") {
        // Clip bullets to near the box
        ctx.save();
        ctx.beginPath();
        ctx.rect(this.box.x - 4, this.box.y - 4, this.box.w + 8, this.box.h + 8);
        ctx.clip();

        for (const b of this.bullets) {
          ctx.fillStyle =
            b.colorType === "blue" ? "#38e8ff" :
            b.colorType === "orange" ? "#ff9900" :
            b.colorType === "green" ? "#38ff6a" : "#ffffff";
          if (b.shape === "rect") {
            ctx.fillRect(b.x - b.w / 2, b.y - b.h / 2, b.w, b.h);
          } else {
            ctx.beginPath();
            ctx.arc(b.x, b.y, b.r, 0, Math.PI * 2);
            ctx.fill();
          }
        }

        // Draw SOUL
        const blink = this.soul.iframes > 0 && Math.floor(this.time * 18) % 2 === 0;
        if (!blink) {
          Sprites.drawHeart(ctx, this.soul.x, this.soul.y, 16, this.soul.mode, 1);
        }
        ctx.restore();

        // Hint above box for Blue/Orange/Jump
        ctx.font = "bold 13px 'Courier New', monospace";
        ctx.textAlign = "center";
        ctx.fillStyle = this.soul.mode === "blue" ? "#60a5fa" : "#aaaaaa";
        const hint = this.soul.mode === "blue"
          ? "BLUE SOUL: A/D Move, W Jump! (Cyan=Still, Orange=Move)"
          : "WASD: Dodge! (Cyan=Stand Still, Orange=Keep Moving, Green=Heal)";
        ctx.fillText(hint, 400, this.box.y - 10);
      }

      // Hit particles
      for (const p of this.particles) {
        ctx.fillStyle = p.color;
        ctx.fillRect(p.x - 2, p.y - 2, 4, 4);
      }

      // Player Status Strip
      ctx.textAlign = "left";
      ctx.font = "bold 18px 'Courier New', monospace";
      ctx.fillStyle = "#ffffff";
      ctx.fillText(`${this.player.name}   LV ${this.player.lv}`, 68, 472);

      ctx.fillStyle = "#ffffff";
      ctx.fillText("HP", 320, 472);
      const hpBarW = 140;
      ctx.fillStyle = "#ff2233";
      ctx.fillRect(356, 455, hpBarW, 20);
      ctx.fillStyle = "#ffff00";
      ctx.fillRect(356, 455, Math.max(0, (this.player.hp / this.player.maxHp) * hpBarW), 20);

      ctx.fillStyle = "#ffffff";
      ctx.fillText(`${this.player.hp} / ${this.player.maxHp}`, 510, 472);
      ctx.fillStyle = "#ffd700";
      ctx.fillText(`${this.player.gold} G`, 650, 472);

      // Bottom 4 Undertale Action Buttons
      const buttons = this.getMainButtons();
      const btnW = 148;
      const gap = 22;
      const startX = 68;
      const btnY = 505;
      const btnH = 48;

      buttons.forEach((btn, i) => {
        const bx = startX + i * (btnW + gap);
        const selected = this.state === "MAIN" && this.mainIdx === i;
        ctx.fillStyle = "#000";
        ctx.fillRect(bx, btnY, btnW, btnH);
        ctx.strokeStyle = selected ? "#ffff00" : btn.color;
        ctx.lineWidth = 3;
        ctx.strokeRect(bx, btnY, btnW, btnH);

        ctx.font = "bold 20px 'Courier New', monospace";
        ctx.fillStyle = selected ? "#ffff00" : btn.color;
        ctx.textAlign = "center";
        ctx.fillText(btn.label, bx + btnW / 2 + 10, btnY + 31);

        if (selected) {
          Sprites.drawHeart(ctx, bx + 24, btnY + 24, 15, "red", 1);
        }
      });
    }
  }

  window.Underfall = window.Underfall || {};
  window.Underfall.BattleSystem = BattleSystem;
})();
