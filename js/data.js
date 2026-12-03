(function () {
  "use strict";

  const TILE_SIZE = 40;

  // XP required to reach next level (from current LV)
  function xpForNextLevel(lv) {
    if (lv >= 20) return 99999;
    return Math.floor(20 + (lv - 1) * 28 + Math.pow(lv - 1, 1.5) * 12);
  }

  function statsForLevel(lv) {
    return {
      maxHp: 20 + (lv - 1) * 6,
      baseAtk: 10 + (lv - 1) * 3,
      baseDef: 10 + (lv - 1) * 2
    };
  }

  const ITEMS = {
    monster_candy: {
      id: "monster_candy",
      name: "Monster Candy",
      type: "heal",
      heal: 12,
      desc: "Has a distinct, non-licorice taste. Heals 12 HP."
    },
    spider_donut: {
      id: "spider_donut",
      name: "Spider Donut",
      type: "heal",
      heal: 18,
      desc: "A flaky pastry made with spider cider. Heals 18 HP."
    },
    cinnamon_bun: {
      id: "cinnamon_bun",
      name: "Cinnamon Bun",
      type: "heal",
      heal: 26,
      desc: "Warm and shaped like a smiling bunny. Heals 26 HP."
    },
    sea_tea: {
      id: "sea_tea",
      name: "Sea Tea",
      type: "heal",
      heal: 16,
      speedBoost: 45,
      desc: "Heals 16 HP and boosts SOUL dodge speed for the battle!"
    },
    star_pie: {
      id: "star_pie",
      name: "Starlight Pie",
      type: "heal",
      heal: 999,
      desc: "Baked with determination. Fully restores HP!"
    },
    stick: {
      id: "stick",
      name: "Worn Stick",
      type: "weapon",
      atk: 2,
      hits: 1,
      barSpeed: 420,
      slashStyle: "slash",
      color: "#ffffff",
      desc: "Sturdy branch. 1-bar classic strike. (+2 ATK)"
    },
    toy_knife: {
      id: "toy_knife",
      name: "Toy Knife",
      type: "weapon",
      atk: 6,
      hits: 1,
      barSpeed: 500,
      slashStyle: "dagger",
      color: "#38e8ff",
      desc: "Plastic edge with sharp precision. Fast 1-hit slash. (+6 ATK)"
    },
    notebook: {
      id: "notebook",
      name: "Torn Notebook",
      type: "weapon",
      atk: 9,
      hits: 2,
      barSpeed: 430,
      slashStyle: "runes",
      color: "#d8b4fe",
      bonusMercy: 12,
      desc: "Arcane notes. 2-bar rune strike + calms foes slightly! (+9 ATK)"
    },
    frost_edge: {
      id: "frost_edge",
      name: "Glacier Blade",
      type: "weapon",
      atk: 13,
      hits: 2,
      barSpeed: 460,
      slashStyle: "frost",
      color: "#60a5fa",
      desc: "Twin-bar icy cleave forged in Frostcore Cavern. (+13 ATK)"
    },
    burnt_pan: {
      id: "burnt_pan",
      name: "Burnt Pan",
      type: "weapon",
      atk: 16,
      hits: 3,
      barSpeed: 450,
      slashStyle: "pan",
      color: "#ff9900",
      desc: "3-bar heavy clang combo! Deals consistent impact. (+16 ATK)"
    },
    rune_sabre: {
      id: "rune_sabre",
      name: "Sovereign Blade",
      type: "weapon",
      atk: 22,
      hits: 3,
      barSpeed: 480,
      slashStyle: "starlight",
      color: "#ffd700",
      desc: "3-bar royal starlight cleave! Radiates golden shockwaves. (+22 ATK)"
    },
    bandage: {
      id: "bandage",
      name: "Faded Bandage",
      type: "armor",
      def: 2,
      desc: "It has already been used several times. (+2 DEF)"
    },
    ribbon: {
      id: "ribbon",
      name: "Star Ribbon",
      type: "armor",
      def: 5,
      desc: "If you look cute, monsters won't hit you as hard. (+5 DEF)"
    },
    iron_scarf: {
      id: "iron_scarf",
      name: "Woven Mail Scarf",
      type: "armor",
      def: 10,
      desc: "Keeps your neck warm and deflects frost shards. (+10 DEF)"
    },
    aegis_cloak: {
      id: "aegis_cloak",
      name: "Aegis Cloak",
      type: "armor",
      def: 16,
      desc: "Royal mantle woven from obsidian silk. (+16 DEF)"
    }
  };

  const ENEMIES = {
    dust_mote: {
      id: "dust_mote",
      name: "Dust Mote",
      sprite: "dust_mote",
      voice: "enemy",
      maxHp: 26,
      atk: 5,
      def: 2,
      xpFight: 18,
      xpSpare: 15,
      gold: 12,
      isBoss: false,
      intro: "* Dust Mote floats shyly into your path!",
      flavor: [
        "* Dust Mote trembles like a tiny lantern.",
        "* Dust Mote sneezes out a little spark.",
        "* Smells like old library shelves."
      ],
      speech: [
        "p-please don't sweep me...",
        "i just like floating...",
        "achoo! sorry!"
      ],
      spareThreshold: 100,
      patterns: ["rain_sparks", "side_drifters"],
      acts: [
        {
          name: "Check",
          mercyGain: 0,
          text: "* DUST MOTE - ATK 5 DEF 2\n* Shy and easily startled. Kindness calms it down."
        },
        {
          name: "Compliment",
          mercyGain: 60,
          text: "* You tell Dust Mote its glow is very cozy.\n* It blushes bright gold!"
        },
        {
          name: "Gentle Fan",
          mercyGain: 50,
          text: "* You wave a cool breeze instead of swinging.\n* Dust Mote does a happy spin!"
        }
      ]
    },

    bone_hound: {
      id: "bone_hound",
      name: "Bone Hound",
      sprite: "bone_hound",
      voice: "enemy",
      maxHp: 38,
      atk: 7,
      def: 4,
      xpFight: 24,
      xpSpare: 20,
      gold: 18,
      isBoss: false,
      intro: "* Bone Hound bounds over, wagging its rattling tail!",
      flavor: [
        "* Bone Hound is excitedly chewing on a pebble.",
        "* Bone Hound's ribs rattle to a jaunty beat.",
        "* Bone Hound looks at your pockets hopefully."
      ],
      speech: [
        "ARF! (i am a good boy!)",
        "*excited clacking*",
        "BORK! throw stick?"
      ],
      spareThreshold: 100,
      patterns: ["bone_hops", "orbit_bones"],
      acts: [
        {
          name: "Check",
          mercyGain: 0,
          text: "* BONE HOUND - ATK 7 DEF 4\n* Loves pets, fetch, and crunchy snacks."
        },
        {
          name: "Pet",
          mercyGain: 55,
          text: "* You pat Bone Hound's skull.\n* Its tail wags so fast it nearly lifts off!"
        },
        {
          name: "Play Fetch",
          mercyGain: 55,
          text: "* You pretend to throw a bone.\n* Bone Hound zooms around happily!"
        }
      ]
    },

    vesper: {
      id: "vesper",
      name: "Vesper, Gatekeeper",
      sprite: "vesper",
      voice: "vesper",
      maxHp: 110,
      atk: 10,
      def: 6,
      xpFight: 70,
      xpSpare: 65,
      gold: 60,
      isBoss: true,
      intro: "* Vesper, Keeper of the Gate, raises twin spirit lanterns!",
      flavor: [
        "* Vesper's cloak billows with quiet sorrow.",
        "* The gate chimes softly behind Vesper.",
        "* Vesper watches your SOUL with steady eyes."
      ],
      speech: [
        "None pass without proving their heart.",
        "The Ruins shelter those who wander...",
        "Show me the strength of your resolve!",
        "Wait... why do you hesitate to strike?"
      ],
      spareThreshold: 100,
      patterns: ["vesper_lanterns", "pillar_sweep", "spiral_ember", "vesper_cross"],
      acts: [
        {
          name: "Check",
          mercyGain: 0,
          text: "* VESPER - ATK 10 DEF 6\n* Guardian of the Whispering Ruins. Reason with her!"
        },
        {
          name: "Listen",
          mercyGain: 35,
          text: "* You listen quietly to Vesper's warning about the Cavern.\n* Vesper's shoulders relax slightly."
        },
        {
          name: "Promise",
          mercyGain: 40,
          atkDrop: 1,
          text: "* You promise to protect the gentle souls ahead.\n* Vesper's attacks soften! (-1 ATK)"
        },
        {
          name: "Reassure",
          mercyGain: 45,
          text: "* You lower your weapon and smile warmly.\n* Vesper nods with misty eyes."
        }
      ]
    },

    glacier_slime: {
      id: "glacier_slime",
      name: "Glacier Slime",
      sprite: "glacier_slime",
      voice: "enemy",
      maxHp: 56,
      atk: 11,
      def: 6,
      xpFight: 36,
      xpSpare: 32,
      gold: 26,
      isBoss: false,
      intro: "* Glacier Slime wobbles across the frost!",
      flavor: [
        "* Glacier Slime reflects your SOUL like a prism.",
        "* A tiny frozen fish is floating inside it.",
        "* It makes crisp slushy noises."
      ],
      speech: [
        "blub... brrr!",
        "am cube! very square!",
        "dont melt me pls"
      ],
      spareThreshold: 100,
      patterns: ["blue_ice_wave", "slime_bounce"],
      acts: [
        {
          name: "Check",
          mercyGain: 0,
          text: "* GLACIER SLIME - ATK 11 DEF 6\n* Uses BLUE attacks! Stand STILL when cyan shards pass!"
        },
        {
          name: "Warm Hands",
          mercyGain: 55,
          text: "* You hold out your hands at a polite distance.\n* Glacier Slime purrs like a fridge."
        },
        {
          name: "Admire Shape",
          mercyGain: 55,
          text: "* You compliment its immaculate 90-degree corners.\n* It jiggles proudly!"
        }
      ]
    },

    sentry_knight: {
      id: "sentry_knight",
      name: "Sentry Knight",
      sprite: "sentry_knight",
      voice: "cryo",
      maxHp: 74,
      atk: 13,
      def: 9,
      xpFight: 48,
      xpSpare: 42,
      gold: 35,
      isBoss: false,
      intro: "* Sentry Knight clanks to attention, halberd gleaming!",
      flavor: [
        "* Sentry Knight polishes its visor mid-battle.",
        "* Its armor hums with icy static.",
        "* Sentry Knight checks its shift schedule."
      ],
      speech: [
        "HALT! ...Wait, is it break time?",
        "ORANGE means MOVE, recruit!",
        "My armor is 100% frost-proof!"
      ],
      spareThreshold: 100,
      patterns: ["orange_sweep", "lance_rain"],
      acts: [
        {
          name: "Check",
          mercyGain: 0,
          text: "* SENTRY KNIGHT - ATK 13 DEF 9\n* Uses ORANGE attacks! Keep MOVING through orange waves!"
        },
        {
          name: "Salute",
          mercyGain: 55,
          text: "* You deliver a crisp, respectful salute.\n* Sentry Knight beams beneath its helmet!"
        },
        {
          name: "Discuss Break",
          mercyGain: 55,
          text: "* You remind Sentry Knight about hot cocoa breaks.\n* It starts packing its thermos."
        }
      ]
    },

    commander_cryo: {
      id: "commander_cryo",
      name: "Commander Cryo",
      sprite: "cryo",
      voice: "cryo",
      maxHp: 175,
      atk: 15,
      def: 10,
      xpFight: 115,
      xpSpare: 105,
      gold: 95,
      isBoss: true,
      intro: "* Commander Cryo slams his frost halberd! The cavern shudders!",
      flavor: [
        "* Frost spirals around Commander Cryo's cape.",
        "* Remember: BLUE = Still, ORANGE = Move!",
        "* Commander Cryo's visor glows ice-blue."
      ],
      speech: [
        "Stand firm, or be frozen solid!",
        "Blue frost spares the still. Orange flame spares the swift!",
        "Impressive footwork, traveler!",
        "Perhaps... you aren't our enemy after all."
      ],
      spareThreshold: 100,
      patterns: ["cryo_color_test", "cryo_blue_soul_lances", "cryo_blizzard", "cryo_cross_storm"],
      acts: [
        {
          name: "Check",
          mercyGain: 0,
          text: "* COMMANDER CRYO - ATK 15 DEF 10\n* Master of Blue & Orange frost magic and Blue SOUL gravity!"
        },
        {
          name: "Show Respect",
          mercyGain: 35,
          text: "* You bow before his honorable code.\n* Cryo nods approvingly."
        },
        {
          name: "Share Cocoa",
          mercyGain: 40,
          atkDrop: 2,
          text: "* You offer warm spice aroma from your pack.\n* Cryo's frost softens! (-2 ATK)"
        },
        {
          name: "Stand Tall",
          mercyGain: 45,
          text: "* You refuse to yield or strike in malice.\n* Cryo lowers his halberd!"
        }
      ]
    },

    ash_wraith: {
      id: "ash_wraith",
      name: "Ash Wraith",
      sprite: "ash_wraith",
      voice: "enemy",
      maxHp: 88,
      atk: 16,
      def: 10,
      xpFight: 60,
      xpSpare: 55,
      gold: 45,
      isBoss: false,
      intro: "* Ash Wraith drifts out of the obsidian brazier!",
      flavor: [
        "* Embers swirl inside its hollow crown.",
        "* Ash Wraith hums an ancient lullaby.",
        "* Warm sparks drift harmlessly near your feet."
      ],
      speech: [
        "do you remember the sun?",
        "embers fade... unless shared.",
        "so cold in the throne hall..."
      ],
      spareThreshold: 100,
      patterns: ["ember_ring", "wraith_crossfire"],
      acts: [
        {
          name: "Check",
          mercyGain: 0,
          text: "* ASH WRAITH - ATK 16 DEF 10\n* A lonely echo of old royal court musicians."
        },
        {
          name: "Hum Melody",
          mercyGain: 55,
          text: "* You hum a gentle tune.\n* Ash Wraith sways in harmony!"
        },
        {
          name: "Share Warmth",
          mercyGain: 55,
          text: "* You hold out your glowing SOUL.\n* Ash Wraith sighs peacefully."
        }
      ]
    },

    royal_guardlet: {
      id: "royal_guardlet",
      name: "Royal Guardlet",
      sprite: "royal_guardlet",
      voice: "vesper",
      maxHp: 105,
      atk: 18,
      def: 12,
      xpFight: 72,
      xpSpare: 65,
      gold: 55,
      isBoss: false,
      intro: "* Royal Guardlet blocks the red carpet with a golden spear!",
      flavor: [
        "* Royal Guardlet polishes its golden crest.",
        "* It secretly admires your determination.",
        "* The throne room echoes with drumbeats."
      ],
      speech: [
        "THE KING WATCHES THIS DUEL!",
        "DODGE THIS GOLDEN BARRAGE!",
        "WAIT... YOUR STYLE IS SO COOL!"
      ],
      spareThreshold: 100,
      patterns: ["spear_cage", "gold_stars"],
      acts: [
        {
          name: "Check",
          mercyGain: 0,
          text: "* ROYAL GUARDLET - ATK 18 DEF 12\n* Dedicated knight of the Obsidian Throne."
        },
        {
          name: "Praise Crest",
          mercyGain: 55,
          text: "* You admire the craftsmanship of its shield.\n* Guardlet grins under its helm!"
        },
        {
          name: "Encourage",
          mercyGain: 55,
          text: "* You tell it the King needs hope, not fear.\n* Guardlet lowers its spear!"
        }
      ]
    },

    king_malakor: {
      id: "king_malakor",
      name: "King Malakor",
      sprite: "malakor",
      voice: "malakor",
      maxHp: 280,
      atk: 20,
      def: 13,
      xpFight: 250,
      xpSpare: 250,
      gold: 300,
      isBoss: true,
      intro: "* King Malakor, The Hollow Sovereign, rises from the Obsidian Throne!",
      flavor: [
        "* Starlight and shadow clash across the chamber!",
        "* Your SOUL shines with unwavering determination.",
        "* The fate of the Underground rests on this moment."
      ],
      speech: [
        "So... you reached the final hall.",
        "I shattered my heart to keep this realm sealed.",
        "Show me if your SOUL can bear the weight of a crown!",
        "Your mercy... burns brighter than my blade!"
      ],
      spareThreshold: 100,
      patterns: ["malakor_stars", "malakor_blue_jump", "malakor_color_carousel", "malakor_final_storm"],
      acts: [
        {
          name: "Check",
          mercyGain: 0,
          text: "* KING MALAKOR - ATK 20 DEF 13\n* The Hollow Sovereign. Switches between RED & BLUE SOUL!"
        },
        {
          name: "Call Out",
          mercyGain: 30,
          text: "* You call Malakor's true name.\n* His crown flickers with forgotten memories."
        },
        {
          name: "Stand Ground",
          mercyGain: 35,
          atkDrop: 2,
          text: "* You face his tempest without hatred.\n* Malakor falters! (-2 ATK)"
        },
        {
          name: "Offer Peace",
          mercyGain: 45,
          text: "* You extend a hand to the weary king.\n* Golden light fills the throne room!"
        }
      ]
    }
  };

  // Tile legend:
  // '#' = Wall
  // '.' = Floor
  // ',' = Decor floor / carpet / moss
  // '~' = Chasm / Water / Crystal hazard border (impassable)
  // 'P' = Pillar (impassable)
  // 'G' = Boss Gate (unlocks when level boss is defeated/spared)
  const LEVELS = [
    {
      id: 0,
      name: "LEVEL 1: WHISPERING RUINS",
      music: "ruins",
      palette: {
        wallTop: "#4b2c5e",
        wallFace: "#2d183b",
        floorA: "#1b1026",
        floorB: "#221430",
        decor: "#362049",
        liquid: "#203354",
        pillar: "#623d7a",
        gate: "#c084fc"
      },
      spawn: { x: 2, y: 11 },
      map: [
        "########################",
        "#..........##..........#",
        "#.P..,,,,..##..,,,,..P.#",
        "#....,,,,......,,,,....#",
        "#..........##........###",
        "######..########..######",
        "#......................#",
        "#..~~....P....P....~~..#",
        "#..~~..............~~..#",
        "#..........##..........#",
        "###..####..##..####..###",
        "#..........##..........#",
        "#....,,,,......,,,,....#",
        "########################"
      ],
      // Let's place portal cleanly at right side top/middle
      // Actually let's refine portals & objects per level coordinates!
      savePoint: { x: 5, y: 6 },
      portal: { x: 22, y: 6, label: "TO FROSTCORE CAVERN", requiresBoss: "boss_vesper" },
      npcs: [
        {
          id: "npc_frog",
          name: "Ribbit Sage",
          sprite: "npc_frog",
          x: 4,
          y: 11,
          voice: "npc",
          lines: [
            "* Ribbit! Welcome to the Whispering Ruins, traveler.",
            "* Use WASD to walk around, and E / Enter / Space to interact.",
            "* Both FIGHTing and SPAREing enemies will earn you EXP and GOLD to Level Up!",
            "* Don't forget to touch the glowing SAVE Star ahead to heal and save."
          ]
        },
        {
          id: "npc_sign1",
          name: "Stone Sign",
          sprite: "sign",
          x: 10,
          y: 6,
          voice: "default",
          lines: [
            "* (An old stone plaque reads:)",
            "* 'Press [C] or [Tab] anytime to check your LV, equip Weapons/Armor, or eat snacks!'"
          ]
        }
      ],
      chests: [
        { id: "chest_ruins_1", x: 3, y: 2, item: "monster_candy", qty: 2, text: "* You opened the chest and found 2x Monster Candy!" },
        { id: "chest_ruins_2", x: 14, y: 2, item: "toy_knife", qty: 1, text: "* You found the Toy Knife (+6 ATK)! Equip it in [C] Menu!" },
        { id: "chest_ruins_3", x: 20, y: 11, item: "ribbon", qty: 1, text: "* You found the Star Ribbon (+5 DEF) and a Spider Donut!", bonusItem: "spider_donut" }
      ],
      enemies: [
        { id: "ruins_e1", enemyId: "dust_mote", x: 8, y: 11, patrol: "horizontal", range: 2 },
        { id: "ruins_e2", enemyId: "bone_hound", x: 8, y: 3, patrol: "horizontal", range: 2 },
        { id: "ruins_e3", enemyId: "dust_mote", x: 15, y: 6, patrol: "vertical", range: 1 },
        { id: "ruins_e4", enemyId: "bone_hound", x: 16, y: 12, patrol: "horizontal", range: 2 },
        { id: "boss_vesper", enemyId: "vesper", x: 20, y: 6, patrol: "none", isBoss: true,
          preDialogue: [
            "* Wait, small traveler.",
            "* Beyond this archway lies Frostcore Cavern—far colder and fiercer than these halls.",
            "* Before I open the gate, show me the strength of your SOUL!"
          ]
        }
      ]
    },

    {
      id: 1,
      name: "LEVEL 2: FROSTCORE CAVERN",
      music: "cavern",
      palette: {
        wallTop: "#1f4e6b",
        wallFace: "#122f42",
        floorA: "#0b1a26",
        floorB: "#102333",
        decor: "#1b3d54",
        liquid: "#197696",
        pillar: "#48a6c9",
        gate: "#38e8ff"
      },
      spawn: { x: 2, y: 7 },
      map: [
        "########################",
        "#......~~......~~......#",
        "#.P....~~..##..~~....P.#",
        "#..........##..........#",
        "#..,,,,..........,,,,..#",
        "#####..##########..#####",
        "#......................#",
        "#......P........P......#",
        "#......................#",
        "#####..##########..#####",
        "#..,,,,..........,,,,..#",
        "#......~~..##..~~......#",
        "#......~~..##..~~......#",
        "########################"
      ],
      savePoint: { x: 4, y: 7 },
      portal: { x: 22, y: 7, label: "TO OBSIDIAN THRONE", requiresBoss: "boss_cryo" },
      npcs: [
        {
          id: "npc_snow",
          name: "Ice Scholar",
          sprite: "npc_snow",
          x: 3,
          y: 6,
          voice: "npc",
          lines: [
            "* Brrr! Welcome to Frostcore Cavern!",
            "* Listen closely: monsters here use COLOR MAGIC!",
            "* When you see CYAN/BLUE bullets, freeze completely still to take zero damage.",
            "* When you see ORANGE bullets, keep moving with WASD!"
          ]
        }
      ],
      chests: [
        { id: "chest_cavern_1", x: 3, y: 2, item: "sea_tea", qty: 1, text: "* You found Sea Tea! Restores 16 HP and boosts dodge speed!" },
        { id: "chest_cavern_2", x: 10, y: 12, item: "iron_scarf", qty: 1, text: "* You found the Woven Mail Scarf (+10 DEF)!" },
        { id: "chest_cavern_3", x: 20, y: 2, item: "frost_edge", qty: 1, text: "* You pulled the Glacier Blade (+12 ATK) from the crystal!", bonusItem: "cinnamon_bun" }
      ],
      enemies: [
        { id: "cavern_e1", enemyId: "glacier_slime", x: 8, y: 7, patrol: "vertical", range: 1 },
        { id: "cavern_e2", enemyId: "glacier_slime", x: 11, y: 3, patrol: "horizontal", range: 2 },
        { id: "cavern_e3", enemyId: "sentry_knight", x: 15, y: 7, patrol: "vertical", range: 1 },
        { id: "cavern_e4", enemyId: "sentry_knight", x: 18, y: 11, patrol: "horizontal", range: 2 },
        { id: "boss_cryo", enemyId: "commander_cryo", x: 20, y: 7, patrol: "none", isBoss: true,
          preDialogue: [
            "* HALT, traveler!",
            "* I am Commander Cryo of the Cavern Guard.",
            "* Let us test whether your courage melts or shatters under frost!"
          ]
        }
      ]
    },

    {
      id: 2,
      name: "LEVEL 3: THE OBSIDIAN THRONE",
      music: "throne",
      palette: {
        wallTop: "#5c1f2e",
        wallFace: "#36111b",
        floorA: "#170b10",
        floorB: "#211017",
        decor: "#6e1a2a",
        liquid: "#a32c19",
        pillar: "#d4af37",
        gate: "#ffd700"
      },
      spawn: { x: 2, y: 7 },
      map: [
        "########################",
        "#..........##..........#",
        "#.P..~~....##....~~..P.#",
        "#....~~..........~~....#",
        "#..........##..........#",
        "####..############..####",
        "#..,,,,,,,,,,,,,,,,,,..#",
        "#..,,,,,,,,,,,,,,,,,,..#",
        "#..,,,,,,,,,,,,,,,,,,..#",
        "####..############..####",
        "#..........##..........#",
        "#....~~..........~~....#",
        "#.P..~~....##....~~..P.#",
        "########################"
      ],
      savePoint: { x: 4, y: 7 },
      portal: { x: 22, y: 7, label: "THE SUNLIT SURFACE", requiresBoss: "boss_malakor" },
      npcs: [
        {
          id: "npc_echo",
          name: "Golden Echo",
          sprite: "npc_echo",
          x: 3,
          y: 6,
          voice: "vesper",
          lines: [
            "* This is the final corridor—The Obsidian Throne.",
            "* King Malakor awaits at the end of the crimson carpet.",
            "* Stock up, equip your finest gear with [C], and heal at the SAVE Star!"
          ]
        }
      ],
      chests: [
        { id: "chest_throne_1", x: 3, y: 2, item: "star_pie", qty: 1, text: "* You found a Starlight Pie! Full HP recovery when needed!" },
        { id: "chest_throne_2", x: 3, y: 12, item: "aegis_cloak", qty: 1, text: "* You found the royal Aegis Cloak (+16 DEF)!" },
        { id: "chest_throne_3", x: 14, y: 2, item: "rune_sabre", qty: 1, text: "* You claimed the Sovereign Blade (+19 ATK)!", bonusItem: "cinnamon_bun" }
      ],
      enemies: [
        { id: "throne_e1", enemyId: "ash_wraith", x: 8, y: 7, patrol: "vertical", range: 1 },
        { id: "throne_e2", enemyId: "ash_wraith", x: 10, y: 3, patrol: "horizontal", range: 2 },
        { id: "throne_e3", enemyId: "royal_guardlet", x: 14, y: 11, patrol: "horizontal", range: 2 },
        { id: "throne_e4", enemyId: "royal_guardlet", x: 16, y: 7, patrol: "vertical", range: 1 },
        { id: "boss_malakor", enemyId: "king_malakor", x: 20, y: 7, patrol: "none", isBoss: true,
          preDialogue: [
            "* At last... footsteps echo in my throne hall again.",
            "* Whether you fought your way here or walked in mercy, one final trial remains.",
            "* Raise your SOUL, human! Let the starlight decide our dawn!"
          ]
        }
      ]
    }
  ];

  window.Underfall = window.Underfall || {};
  window.Underfall.Data = {
    TILE_SIZE,
    xpForNextLevel,
    statsForLevel,
    ITEMS,
    ENEMIES,
    LEVELS
  };
})();
