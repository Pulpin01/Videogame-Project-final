(function () {
  "use strict";

  const Sprites = {
    drawHeart(ctx, x, y, size, mode = "red", alpha = 1) {
      ctx.save();
      ctx.globalAlpha = alpha;
      ctx.translate(Math.round(x), Math.round(y));
      const s = size / 16;
      ctx.fillStyle = mode === "blue" ? "#2d68ff" : "#ff1f2d";
      // Classic pixel heart blocks
      const blocks = [
        [-6, -6, 4, 4], [2, -6, 4, 4],
        [-8, -4, 7, 5], [1, -4, 7, 5],
        [-6, 0, 12, 3],
        [-4, 3, 8, 2],
        [-2, 5, 4, 2],
        [-1, 7, 2, 1]
      ];
      for (const [bx, by, bw, bh] of blocks) {
        ctx.fillRect(bx * s, by * s, bw * s, bh * s);
      }
      ctx.restore();
    },

    drawPlayer(ctx, x, y, dir, walkFrame, isMoving) {
      ctx.save();
      ctx.translate(Math.round(x), Math.round(y));
      const bob = isMoving ? (walkFrame % 2 === 0 ? -1 : 1) : 0;

      // Shadow
      ctx.fillStyle = "rgba(0,0,0,0.45)";
      ctx.fillRect(-10, 13, 20, 5);

      // Legs
      ctx.fillStyle = "#3c3f8a";
      const legOffset = isMoving ? (walkFrame % 2 === 0 ? 2 : -2) : 0;
      ctx.fillRect(-7, 7 + (legOffset > 0 ? -1 : 0), 5, 8);
      ctx.fillRect(2, 7 + (legOffset < 0 ? -1 : 0), 5, 8);

      // Boots
      ctx.fillStyle = "#5c341d";
      ctx.fillRect(-8, 13, 6, 3);
      ctx.fillRect(2, 13, 6, 3);

      // Torso (iconic striped sweater!)
      ctx.fillStyle = "#4c6ef5";
      ctx.fillRect(-9, -4 + bob, 18, 12);
      ctx.fillStyle = "#c94dff";
      ctx.fillRect(-9, 0 + bob, 18, 3);
      ctx.fillRect(-9, 5 + bob, 18, 2);

      // Arms
      ctx.fillStyle = "#4c6ef5";
      ctx.fillRect(-12, -3 + bob, 3, 9);
      ctx.fillRect(9, -3 + bob, 3, 9);
      ctx.fillStyle = "#f7d06b";
      ctx.fillRect(-12, 5 + bob, 3, 3);
      ctx.fillRect(9, 5 + bob, 3, 3);

      // Head
      ctx.fillStyle = "#f7d06b";
      ctx.fillRect(-9, -18 + bob, 18, 14);

      // Hair
      ctx.fillStyle = "#5a321a";
      ctx.fillRect(-10, -21 + bob, 20, 6);
      ctx.fillRect(-11, -18 + bob, 3, 9);
      ctx.fillRect(8, -18 + bob, 3, 9);
      if (dir === "up") {
        ctx.fillRect(-10, -18 + bob, 20, 12);
      }

      // Eyes (unless facing up)
      if (dir !== "up") {
        ctx.fillStyle = "#2b160a";
        const eyeShift = dir === "left" ? -2 : dir === "right" ? 2 : 0;
        ctx.fillRect(-5 + eyeShift, -12 + bob, 3, 2);
        ctx.fillRect(2 + eyeShift, -12 + bob, 3, 2);
        // Subtle smile
        ctx.fillRect(-2 + eyeShift, -7 + bob, 4, 1);
      }

      ctx.restore();
    },

    drawSaveStar(ctx, x, y, time) {
      ctx.save();
      ctx.translate(Math.round(x), Math.round(y));
      const pulse = 1 + Math.sin(time * 5) * 0.14;
      ctx.scale(pulse, pulse);
      ctx.fillStyle = "#fff566";
      // 4-point star
      ctx.fillRect(-2, -12, 4, 24);
      ctx.fillRect(-12, -2, 24, 4);
      ctx.fillRect(-6, -6, 12, 12);
      ctx.fillStyle = "#ffffff";
      ctx.fillRect(-3, -3, 6, 6);
      ctx.restore();
    },

    drawChest(ctx, x, y, opened) {
      ctx.save();
      ctx.translate(Math.round(x), Math.round(y));
      ctx.fillStyle = "#000";
      ctx.fillRect(-13, -10, 26, 22);
      ctx.fillStyle = opened ? "#5e4327" : "#a86b2d";
      ctx.fillRect(-11, -8, 22, 18);
      ctx.fillStyle = "#ffd700";
      ctx.fillRect(-11, -2, 22, 3);
      ctx.fillRect(-3, -4, 6, 7);
      if (opened) {
        ctx.fillStyle = "#1a110a";
        ctx.fillRect(-9, -7, 18, 5);
      }
      ctx.restore();
    },

    drawNPC(ctx, x, y, spriteId, time) {
      ctx.save();
      ctx.translate(Math.round(x), Math.round(y));
      const bob = Math.sin(time * 3) * 1.5;
      if (spriteId === "sign") {
        ctx.fillStyle = "#5c3b1e";
        ctx.fillRect(-3, 2, 6, 12);
        ctx.fillStyle = "#8a5a2e";
        ctx.fillRect(-13, -12, 26, 16);
        ctx.strokeStyle = "#fff";
        ctx.lineWidth = 2;
        ctx.strokeRect(-13, -12, 26, 16);
        ctx.fillStyle = "#e2cfa8";
        ctx.fillRect(-9, -7, 18, 2);
        ctx.fillRect(-9, -2, 14, 2);
      } else if (spriteId === "npc_frog") {
        ctx.fillStyle = "#ffffff";
        ctx.fillRect(-11, -8 + bob, 22, 18);
        ctx.fillRect(-9, -14 + bob, 6, 6);
        ctx.fillRect(3, -14 + bob, 6, 6);
        ctx.fillStyle = "#000";
        ctx.fillRect(-7, -12 + bob, 3, 3);
        ctx.fillRect(4, -12 + bob, 3, 3);
        ctx.fillRect(-6, -2 + bob, 12, 2);
      } else if (spriteId === "npc_snow") {
        ctx.fillStyle = "#7dd3fc";
        ctx.fillRect(-10, -6 + bob, 20, 18);
        ctx.fillStyle = "#e0f2fe";
        ctx.fillRect(-8, -16 + bob, 16, 12);
        ctx.fillStyle = "#f97316";
        ctx.fillRect(-11, -6 + bob, 22, 4);
        ctx.fillStyle = "#082f49";
        ctx.fillRect(-5, -12 + bob, 3, 3);
        ctx.fillRect(2, -12 + bob, 3, 3);
      } else {
        // Golden Echo
        ctx.fillStyle = "rgba(255, 225, 105, 0.85)";
        ctx.fillRect(-8, -12 + bob, 16, 22);
        ctx.fillStyle = "#ffffff";
        ctx.fillRect(-5, -16 + bob, 10, 10);
        ctx.fillStyle = "#222";
        ctx.fillRect(-3, -13 + bob, 2, 3);
        ctx.fillRect(1, -13 + bob, 2, 3);
      }
      ctx.restore();
    },

    drawOverworldEnemy(ctx, x, y, spriteId, isBoss, time) {
      ctx.save();
      ctx.translate(Math.round(x), Math.round(y));
      const bob = Math.sin(time * (isBoss ? 3 : 4.5)) * (isBoss ? 2.5 : 2);
      if (isBoss) {
        // Aura ring
        ctx.strokeStyle = spriteId === "malakor" ? "#ffd700" : spriteId === "cryo" ? "#38e8ff" : "#c084fc";
        ctx.lineWidth = 2;
        ctx.beginPath();
        ctx.arc(0, 2, 20 + Math.sin(time * 4) * 2, 0, Math.PI * 2);
        ctx.stroke();
      }
      this.drawMonsterArt(ctx, spriteId, 0, bob, isBoss ? 0.36 : 0.25, time, false, false);
      ctx.restore();
    },

    // Detailed black & white Undertale-style battle sprites (plus subtle boss accents)
    drawMonsterArt(ctx, spriteId, x, y, scale, time, isHurt, isSpareable) {
      ctx.save();
      const shakeX = isHurt ? (Math.random() - 0.5) * 10 : 0;
      const floatY = Math.sin(time * 3.2) * 4;
      ctx.translate(x + shakeX, y + (isHurt ? 0 : floatY));
      ctx.scale(scale, scale);

      const mainCol = isHurt ? "#ff4455" : isSpareable ? "#ffff66" : "#ffffff";
      ctx.strokeStyle = mainCol;
      ctx.fillStyle = mainCol;
      ctx.lineWidth = 4;

      switch (spriteId) {
        case "dust_mote": {
          // Cute floating hooded wisp with big eyes & sparks
          ctx.beginPath();
          ctx.arc(0, -10, 42, Math.PI, 0);
          ctx.lineTo(42, 34);
          ctx.lineTo(24, 22);
          ctx.lineTo(0, 38);
          ctx.lineTo(-24, 22);
          ctx.lineTo(-42, 34);
          ctx.closePath();
          ctx.fillStyle = "#000";
          ctx.fill();
          ctx.stroke();
          // Eyes
          ctx.fillStyle = mainCol;
          ctx.fillRect(-18, -14, 10, 14);
          ctx.fillRect(8, -14, 10, 14);
          // Floating motes
          ctx.fillRect(-56, Math.sin(time * 5) * 12, 8, 8);
          ctx.fillRect(48, Math.cos(time * 5) * 12, 8, 8);
          break;
        }
        case "bone_hound": {
          // Playful skeletal dog
          ctx.fillStyle = "#000";
          // Body
          ctx.fillRect(-44, 0, 74, 38);
          ctx.strokeRect(-44, 0, 74, 38);
          // Ribs
          ctx.fillStyle = mainCol;
          ctx.fillRect(-28, 8, 6, 22);
          ctx.fillRect(-12, 8, 6, 22);
          ctx.fillRect(4, 8, 6, 22);
          // Head
          ctx.fillStyle = "#000";
          ctx.fillRect(-54, -42, 48, 42);
          ctx.strokeRect(-54, -42, 48, 42);
          // Ears
          ctx.fillStyle = mainCol;
          ctx.fillRect(-52, -56, 12, 14);
          ctx.fillRect(-20, -56, 12, 14);
          // Happy eyes + snout
          ctx.fillRect(-44, -26, 8, 8);
          ctx.fillRect(-24, -26, 8, 8);
          ctx.fillRect(-48, -10, 26, 5);
          // Wagging tail
          const wag = Math.sin(time * 12) * 14;
          ctx.beginPath();
          ctx.moveTo(30, 8);
          ctx.lineTo(54, -12 + wag);
          ctx.stroke();
          // Legs
          ctx.fillRect(-38, 38, 10, 18);
          ctx.fillRect(12, 38, 10, 18);
          break;
        }
        case "vesper": {
          // Cloaked Gatekeeper holding glowing lantern
          // Cloak body
          ctx.beginPath();
          ctx.moveTo(0, -68);
          ctx.lineTo(58, 62);
          ctx.lineTo(-58, 62);
          ctx.closePath();
          ctx.fillStyle = "#000";
          ctx.fill();
          ctx.stroke();
          // Hood & Horns
          ctx.beginPath();
          ctx.arc(0, -48, 28, 0, Math.PI * 2);
          ctx.fill();
          ctx.stroke();
          // Eyes
          ctx.fillStyle = isSpareable ? "#ffff66" : "#d8b4fe";
          ctx.fillRect(-14, -52, 8, 6);
          ctx.fillRect(6, -52, 8, 6);
          // Scarf runes
          ctx.strokeStyle = mainCol;
          ctx.beginPath();
          ctx.moveTo(-26, -22);
          ctx.lineTo(26, -22);
          ctx.stroke();
          // Hanging Spirit Lantern
          const sway = Math.sin(time * 3) * 8;
          ctx.beginPath();
          ctx.moveTo(46, -10);
          ctx.lineTo(66 + sway, -10);
          ctx.lineTo(66 + sway, 14);
          ctx.stroke();
          ctx.fillStyle = "#ffff66";
          ctx.fillRect(54 + sway, 14, 24, 30);
          ctx.strokeRect(54 + sway, 14, 24, 30);
          break;
        }
        case "glacier_slime": {
          // Geometric ice cube slime with frozen fish
          ctx.fillStyle = "#000";
          ctx.fillRect(-48, -38, 96, 84);
          ctx.strokeStyle = isHurt ? "#ff4455" : "#7dd3fc";
          ctx.strokeRect(-48, -38, 96, 84);
          // Shine lines
          ctx.fillStyle = "#7dd3fc";
          ctx.fillRect(-38, -28, 12, 4);
          ctx.fillRect(-38, -28, 4, 16);
          // Eyes
          ctx.fillStyle = mainCol;
          ctx.fillRect(-24, -6, 10, 12);
          ctx.fillRect(14, -6, 10, 12);
          ctx.fillRect(-8, 14, 16, 4);
          break;
        }
        case "sentry_knight": {
          // Armored halberd sentry
          ctx.fillStyle = "#000";
          ctx.fillRect(-36, -16, 72, 68);
          ctx.strokeRect(-36, -16, 72, 68);
          // Helmet
          ctx.fillRect(-28, -62, 56, 44);
          ctx.strokeRect(-28, -62, 56, 44);
          // Plume
          ctx.fillStyle = "#ff9900";
          ctx.fillRect(-10, -80, 20, 18);
          // Visor slit
          ctx.fillStyle = "#38e8ff";
          ctx.fillRect(-18, -42, 36, 7);
          // Halberd
          ctx.strokeStyle = mainCol;
          ctx.beginPath();
          ctx.moveTo(52, -76);
          ctx.lineTo(52, 60);
          ctx.stroke();
          ctx.fillStyle = mainCol;
          ctx.beginPath();
          ctx.moveTo(52, -76);
          ctx.lineTo(74, -54);
          ctx.lineTo(52, -38);
          ctx.closePath();
          ctx.fill();
          break;
        }
        case "cryo": {
          // Commander Cryo — broad shouldered frost general
          // Cape
          ctx.fillStyle = "#000";
          ctx.beginPath();
          ctx.moveTo(-64, -20);
          ctx.lineTo(64, -20);
          ctx.lineTo(78, 72);
          ctx.lineTo(-78, 72);
          ctx.closePath();
          ctx.fill();
          ctx.stroke();
          // Chestplate
          ctx.fillRect(-44, -24, 88, 70);
          ctx.strokeRect(-44, -24, 88, 70);
          // Shoulder Pauldrons
          ctx.fillRect(-68, -32, 26, 26);
          ctx.strokeRect(-68, -32, 26, 26);
          ctx.fillRect(42, -32, 26, 26);
          ctx.strokeRect(42, -32, 26, 26);
          // Horned Helm
          ctx.fillRect(-28, -72, 56, 46);
          ctx.strokeRect(-28, -72, 56, 46);
          ctx.fillStyle = "#38e8ff";
          ctx.fillRect(-38, -86, 12, 24);
          ctx.fillRect(26, -86, 12, 24);
          ctx.fillRect(-18, -50, 36, 8);
          // Frost emblem
          ctx.fillRect(-6, 0, 12, 24);
          ctx.fillRect(-12, 6, 24, 12);
          break;
        }
        case "ash_wraith": {
          // Floating crowned spirit
          ctx.fillStyle = "#000";
          ctx.beginPath();
          ctx.arc(0, -24, 34, 0, Math.PI * 2);
          ctx.fill();
          ctx.stroke();
          // Trailing robe
          ctx.beginPath();
          ctx.moveTo(-30, 6);
          ctx.lineTo(30, 6);
          ctx.lineTo(18, 62);
          ctx.lineTo(0, 46);
          ctx.lineTo(-18, 62);
          ctx.closePath();
          ctx.fill();
          ctx.stroke();
          // Floating crown
          ctx.fillStyle = "#ff9900";
          ctx.fillRect(-20, -72, 8, 12);
          ctx.fillRect(-4, -76, 8, 16);
          ctx.fillRect(12, -72, 8, 12);
          ctx.fillStyle = mainCol;
          ctx.fillRect(-14, -30, 8, 10);
          ctx.fillRect(6, -30, 8, 10);
          break;
        }
        case "royal_guardlet": {
          // Golden-crested spear knight
          ctx.fillStyle = "#000";
          ctx.fillRect(-34, -22, 68, 72);
          ctx.strokeRect(-34, -22, 68, 72);
          ctx.fillRect(-24, -64, 48, 40);
          ctx.strokeRect(-24, -64, 48, 40);
          ctx.fillStyle = "#ffd700";
          ctx.fillRect(-12, -8, 24, 24);
          ctx.fillRect(-16, -46, 32, 6);
          // Spear
          ctx.strokeStyle = "#ffd700";
          ctx.beginPath();
          ctx.moveTo(-54, -80);
          ctx.lineTo(-54, 64);
          ctx.stroke();
          ctx.beginPath();
          ctx.moveTo(-64, -56);
          ctx.lineTo(-54, -84);
          ctx.lineTo(-44, -56);
          ctx.closePath();
          ctx.fill();
          break;
        }
        case "malakor": {
          // King Malakor, The Hollow Sovereign
          // Royal Mantle
          ctx.fillStyle = "#000";
          ctx.beginPath();
          ctx.moveTo(-76, -18);
          ctx.lineTo(76, -18);
          ctx.lineTo(94, 78);
          ctx.lineTo(-94, 78);
          ctx.closePath();
          ctx.fill();
          ctx.stroke();
          // Torso & Glowing Core
          ctx.fillRect(-46, -24, 92, 74);
          ctx.strokeRect(-46, -24, 92, 74);
          ctx.fillStyle = isSpareable ? "#ffff66" : "#ff3344";
          ctx.beginPath();
          ctx.arc(0, 12, 14 + Math.sin(time * 6) * 2, 0, Math.PI * 2);
          ctx.fill();
          // Head & Crown
          ctx.fillStyle = "#000";
          ctx.fillRect(-32, -74, 64, 48);
          ctx.strokeRect(-32, -74, 64, 48);
          ctx.fillStyle = "#ffd700";
          ctx.beginPath();
          ctx.moveTo(-34, -76);
          ctx.lineTo(-34, -98);
          ctx.lineTo(-16, -84);
          ctx.lineTo(0, -104);
          ctx.lineTo(16, -84);
          ctx.lineTo(34, -98);
          ctx.lineTo(34, -76);
          ctx.closePath();
          ctx.fill();
          // Eyes
          ctx.fillStyle = "#ffd700";
          ctx.fillRect(-18, -56, 10, 8);
          ctx.fillRect(8, -56, 10, 8);
          // Floating Greatblade
          const bladeY = Math.sin(time * 4) * 8;
          ctx.strokeStyle = "#ffd700";
          ctx.beginPath();
          ctx.moveTo(78, -68 + bladeY);
          ctx.lineTo(78, 56 + bladeY);
          ctx.stroke();
          ctx.fillStyle = "#ffd700";
          ctx.fillRect(64, 24 + bladeY, 28, 6);
          break;
        }
      }

      ctx.restore();
    }
  };

  window.Underfall = window.Underfall || {};
  window.Underfall.Sprites = Sprites;
})();
