#include "data.hpp"
#include <cmath>

namespace underfall {

int xpForNextLevel(int lv) {
  if (lv >= 20) return 99999;
  return static_cast<int>(std::floor(20.0 + (lv - 1) * 28.0 + std::pow(lv - 1, 1.5) * 12.0));
}

BaseStats statsForLevel(int lv) {
  return {
      20 + (lv - 1) * 6,
      10 + (lv - 1) * 3,
      10 + (lv - 1) * 2};
}

const std::unordered_map<std::string, ItemDef>& getItems() {
  static const std::unordered_map<std::string, ItemDef> items = {
      {"monster_candy", {"monster_candy", "Monster Candy", ItemType::Heal, 12, 0, 0, 0, 1, 420.0f, "slash", rgb(255, 255, 255), 0, "Has a distinct, non-licorice taste. Heals 12 HP."}},
      {"spider_donut", {"spider_donut", "Spider Donut", ItemType::Heal, 18, 0, 0, 0, 1, 420.0f, "slash", rgb(255, 255, 255), 0, "A flaky pastry made with spider cider. Heals 18 HP."}},
      {"cinnamon_bun", {"cinnamon_bun", "Cinnamon Bun", ItemType::Heal, 26, 0, 0, 0, 1, 420.0f, "slash", rgb(255, 255, 255), 0, "Warm and shaped like a smiling bunny. Heals 26 HP."}},
      {"sea_tea", {"sea_tea", "Sea Tea", ItemType::Heal, 16, 45, 0, 0, 1, 420.0f, "slash", rgb(255, 255, 255), 0, "Heals 16 HP and boosts SOUL dodge speed for the battle!"}},
      {"star_pie", {"star_pie", "Starlight Pie", ItemType::Heal, 999, 0, 0, 0, 1, 420.0f, "slash", rgb(255, 255, 255), 0, "Baked with determination. Fully restores HP!"}},

      {"stick", {"stick", "Worn Stick", ItemType::Weapon, 0, 0, 2, 0, 1, 470.0f, "slash", rgb(255, 255, 255), 0, "Sturdy branch. 1-bar classic strike. (+2 ATK)"}},
      {"toy_knife", {"toy_knife", "Toy Knife", ItemType::Weapon, 0, 0, 6, 0, 1, 555.0f, "dagger", rgb(56, 232, 255), 0, "Plastic edge with sharp precision. Fast 1-hit slash. (+6 ATK)"}},
      {"notebook", {"notebook", "Torn Notebook", ItemType::Weapon, 0, 0, 9, 0, 2, 485.0f, "runes", rgb(216, 180, 254), 12, "Arcane notes. 2-bar rune strike + calms foes slightly! (+9 ATK)"}},
      {"frost_edge", {"frost_edge", "Glacier Blade", ItemType::Weapon, 0, 0, 13, 0, 2, 515.0f, "frost", rgb(96, 165, 250), 0, "Twin-bar icy cleave forged in Frostcore Cavern. (+13 ATK)"}},
      {"burnt_pan", {"burnt_pan", "Burnt Pan", ItemType::Weapon, 0, 0, 16, 0, 3, 505.0f, "pan", rgb(255, 153, 0), 0, "3-bar heavy clang combo! Deals consistent impact. (+16 ATK)"}},
      {"rune_sabre", {"rune_sabre", "Sovereign Blade", ItemType::Weapon, 0, 0, 22, 0, 3, 540.0f, "starlight", rgb(255, 215, 0), 0, "3-bar royal starlight cleave! Radiates golden shockwaves. (+22 ATK)"}},

      {"bandage", {"bandage", "Faded Bandage", ItemType::Armor, 0, 0, 0, 2, 1, 420.0f, "slash", rgb(255, 255, 255), 0, "It has already been used several times. (+2 DEF)"}},
      {"ribbon", {"ribbon", "Star Ribbon", ItemType::Armor, 0, 0, 0, 5, 1, 420.0f, "slash", rgb(255, 255, 255), 0, "If you look cute, monsters won't hit you as hard. (+5 DEF)"}},
      {"iron_scarf", {"iron_scarf", "Woven Mail Scarf", ItemType::Armor, 0, 0, 0, 10, 1, 420.0f, "slash", rgb(255, 255, 255), 0, "Keeps your neck warm and deflects frost shards. (+10 DEF)"}},
      {"aegis_cloak", {"aegis_cloak", "Aegis Cloak", ItemType::Armor, 0, 0, 0, 16, 1, 420.0f, "slash", rgb(255, 255, 255), 0, "Royal mantle woven from obsidian silk. (+16 DEF)"}}
  };
  return items;
}

const ItemDef* findItem(const std::string& id) {
  const auto& items = getItems();
  auto it = items.find(id);
  return it != items.end() ? &it->second : nullptr;
}

const std::unordered_map<std::string, EnemyDef>& getEnemies() {
  static const std::unordered_map<std::string, EnemyDef> enemies = {
      {"dust_mote", {
          "dust_mote", "Dust Mote", "dust_mote", "enemy",
          26, 5, 2, 18, 15, 12, false,
          "* Dust Mote floats shyly into your path!",
          {"* Dust Mote trembles like a tiny lantern.", "* Dust Mote sneezes out a little spark.", "* Smells like old library shelves."},
          {"p-please don't sweep me...", "i just like floating...", "achoo! sorry!"},
          100,
          {"rain_sparks", "side_drifters"},
          {
              {"Check", 0, 0, "* DUST MOTE - ATK 5 DEF 2\n* Shy and easily startled. Kindness calms it down."},
              {"Compliment", 60, 0, "* You tell Dust Mote its glow is very cozy.\n* It blushes bright gold!"},
              {"Gentle Fan", 50, 0, "* You wave a cool breeze instead of swinging.\n* Dust Mote does a happy spin!"}
          }
      }},
      {"bone_hound", {
          "bone_hound", "Bone Hound", "bone_hound", "enemy",
          38, 7, 4, 24, 20, 18, false,
          "* Bone Hound bounds over, wagging its rattling tail!",
          {"* Bone Hound is excitedly chewing on a pebble.", "* Bone Hound's ribs rattle to a jaunty beat.", "* Bone Hound looks at your pockets hopefully."},
          {"ARF! (i am a good boy!)", "*excited clacking*", "BORK! throw stick?"},
          100,
          {"bone_hops", "orbit_bones"},
          {
              {"Check", 0, 0, "* BONE HOUND - ATK 7 DEF 4\n* Loves pets, fetch, and crunchy snacks."},
              {"Pet", 55, 0, "* You pat Bone Hound's skull.\n* Its tail wags so fast it nearly lifts off!"},
              {"Play Fetch", 55, 0, "* You pretend to throw a bone.\n* Bone Hound zooms around happily!"}
          }
      }},
      {"vesper", {
          "vesper", "Vesper, Gatekeeper", "vesper", "vesper",
          110, 10, 6, 70, 65, 60, true,
          "* Vesper, Keeper of the Gate, raises twin spirit lanterns!",
          {"* Vesper's cloak billows with quiet sorrow.", "* The gate chimes softly behind Vesper.", "* Vesper watches your SOUL with steady eyes."},
          {"None pass without proving their heart.", "The Ruins shelter those who wander...", "Show me the strength of your resolve!", "Wait... why do you hesitate to strike?"},
          100,
          {"vesper_lanterns", "pillar_sweep", "spiral_ember", "vesper_cross"},
          {
              {"Check", 0, 0, "* VESPER - ATK 10 DEF 6\n* Guardian of the Whispering Ruins. Reason with her!"},
              {"Listen", 35, 0, "* You listen quietly to Vesper's warning about the Cavern.\n* Vesper's shoulders relax slightly."},
              {"Promise", 40, 1, "* You promise to protect the gentle souls ahead.\n* Vesper's attacks soften! (-1 ATK)"},
              {"Reassure", 45, 0, "* You lower your weapon and smile warmly.\n* Vesper nods with misty eyes."}
          }
      }},
      {"glacier_slime", {
          "glacier_slime", "Glacier Slime", "glacier_slime", "enemy",
          56, 11, 6, 36, 32, 26, false,
          "* Glacier Slime wobbles across the frost!",
          {"* Glacier Slime reflects your SOUL like a prism.", "* A tiny frozen fish is floating inside it.", "* It makes crisp slushy noises."},
          {"blub... brrr!", "am cube! very square!", "dont melt me pls"},
          100,
          {"blue_ice_wave", "slime_bounce"},
          {
              {"Check", 0, 0, "* GLACIER SLIME - ATK 11 DEF 6\n* Uses BLUE attacks! Stand STILL when cyan shards pass!"},
              {"Warm Hands", 55, 0, "* You hold out your hands at a polite distance.\n* Glacier Slime purrs like a fridge."},
              {"Admire Shape", 55, 0, "* You compliment its immaculate 90-degree corners.\n* It jiggles proudly!"}
          }
      }},
      {"sentry_knight", {
          "sentry_knight", "Sentry Knight", "sentry_knight", "cryo",
          74, 13, 9, 48, 42, 35, false,
          "* Sentry Knight clanks to attention, halberd gleaming!",
          {"* Sentry Knight polishes its visor mid-battle.", "* Its armor hums with icy static.", "* Sentry Knight checks its shift schedule."},
          {"HALT! ...Wait, is it break time?", "ORANGE means MOVE, recruit!", "My armor is 100% frost-proof!"},
          100,
          {"orange_sweep", "lance_rain"},
          {
              {"Check", 0, 0, "* SENTRY KNIGHT - ATK 13 DEF 9\n* Uses ORANGE attacks! Keep MOVING through orange waves!"},
              {"Salute", 55, 0, "* You deliver a crisp, respectful salute.\n* Sentry Knight beams beneath its helmet!"},
              {"Discuss Break", 55, 0, "* You remind Sentry Knight about hot cocoa breaks.\n* It starts packing its thermos."}
          }
      }},
      {"commander_cryo", {
          "commander_cryo", "Commander Cryo", "cryo", "cryo",
          175, 15, 10, 115, 105, 95, true,
          "* Commander Cryo slams his frost halberd! The cavern shudders!",
          {"* Frost spirals around Commander Cryo's cape.", "* Remember: BLUE = Still, ORANGE = Move!", "* Commander Cryo's visor glows ice-blue."},
          {"Stand firm, or be frozen solid!", "Blue frost spares the still. Orange flame spares the swift!", "Impressive footwork, traveler!", "Perhaps... you aren't our enemy after all."},
          100,
          {"cryo_color_test", "cryo_blue_soul_lances", "cryo_blizzard", "cryo_cross_storm"},
          {
              {"Check", 0, 0, "* COMMANDER CRYO - ATK 15 DEF 10\n* Master of Blue & Orange frost magic and Blue SOUL gravity!"},
              {"Show Respect", 35, 0, "* You bow before his honorable code.\n* Cryo nods approvingly."},
              {"Share Cocoa", 40, 2, "* You offer warm spice aroma from your pack.\n* Cryo's frost softens! (-2 ATK)"},
              {"Stand Tall", 45, 0, "* You refuse to yield or strike in malice.\n* Cryo lowers his halberd!"}
          }
      }},
      {"ash_wraith", {
          "ash_wraith", "Ash Wraith", "ash_wraith", "enemy",
          88, 16, 10, 60, 55, 45, false,
          "* Ash Wraith drifts out of the obsidian brazier!",
          {"* Embers swirl inside its hollow crown.", "* Ash Wraith hums an ancient lullaby.", "* Warm sparks drift harmlessly near your feet."},
          {"do you remember the sun?", "embers fade... unless shared.", "so cold in the throne hall..."},
          100,
          {"ember_ring", "wraith_crossfire"},
          {
              {"Check", 0, 0, "* ASH WRAITH - ATK 16 DEF 10\n* A lonely echo of old royal court musicians."},
              {"Hum Melody", 55, 0, "* You hum a gentle tune.\n* Ash Wraith sways in harmony!"},
              {"Share Warmth", 55, 0, "* You hold out your glowing SOUL.\n* Ash Wraith sighs peacefully."}
          }
      }},
      {"royal_guardlet", {
          "royal_guardlet", "Royal Guardlet", "royal_guardlet", "vesper",
          105, 18, 12, 72, 65, 55, false,
          "* Royal Guardlet blocks the red carpet with a golden spear!",
          {"* Royal Guardlet polishes its golden crest.", "* It secretly admires your determination.", "* The throne room echoes with drumbeats."},
          {"THE KING WATCHES THIS DUEL!", "DODGE THIS GOLDEN BARRAGE!", "WAIT... YOUR STYLE IS SO COOL!"},
          100,
          {"spear_cage", "gold_stars"},
          {
              {"Check", 0, 0, "* ROYAL GUARDLET - ATK 18 DEF 12\n* Dedicated knight of the Obsidian Throne."},
              {"Praise Crest", 55, 0, "* You admire the craftsmanship of its shield.\n* Guardlet grins under its helm!"},
              {"Encourage", 55, 0, "* You tell it the King needs hope, not fear.\n* Guardlet lowers its spear!"}
          }
      }},
      {"king_malakor", {
          "king_malakor", "King Malakor", "malakor", "malakor",
          280, 20, 13, 250, 250, 300, true,
          "* King Malakor, The Hollow Sovereign, rises from the Obsidian Throne!",
          {"* Starlight and shadow clash across the chamber!", "* Your SOUL shines with unwavering determination.", "* The fate of the Underground rests on this moment."},
          {"So... you reached the final hall.", "I shattered my heart to keep this realm sealed.", "Show me if your SOUL can bear the weight of a crown!", "Your mercy... burns brighter than my blade!"},
          100,
          {"malakor_stars", "malakor_blue_jump", "malakor_color_carousel", "malakor_final_storm"},
          {
              {"Check", 0, 0, "* KING MALAKOR - ATK 20 DEF 13\n* The Hollow Sovereign. Switches between RED & BLUE SOUL!"},
              {"Call Out", 30, 0, "* You call Malakor's true name.\n* His crown flickers with forgotten memories."},
              {"Stand Ground", 35, 2, "* You face his tempest without hatred.\n* Malakor falters! (-2 ATK)"},
              {"Offer Peace", 45, 0, "* You extend a hand to the weary king.\n* Golden light fills the throne room!"}
          }
      }}
  };
  return enemies;
}

const EnemyDef* findEnemy(const std::string& id) {
  const auto& enemies = getEnemies();
  auto it = enemies.find(id);
  return it != enemies.end() ? &it->second : nullptr;
}

const std::vector<LevelDef>& getLevels() {
  static const std::vector<LevelDef> levels = {
      {
          0,
          "LEVEL 1: WHISPERING RUINS",
          "ruins",
          {rgb(75, 44, 94), rgb(45, 24, 59), rgb(27, 16, 38), rgb(34, 20, 48), rgb(54, 32, 73), rgb(32, 51, 84), rgb(98, 61, 122), rgb(192, 132, 252)},
          2, 11,
          {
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
          },
          5, 6,
          {22, 6, "TO FROSTCORE CAVERN", "boss_vesper"},
          {
              {"npc_frog", "Ribbit Sage", "npc_frog", 4, 11, "npc", {
                  "* Ribbit! Welcome to the Whispering Ruins, traveler.",
                  "* Use WASD to walk around, and E / Enter / Space to interact.",
                  "* Both FIGHTing and SPAREing enemies will earn you EXP and GOLD to Level Up!",
                  "* Don't forget to touch the glowing SAVE Star ahead to heal and save."
              }},
              {"npc_sign1", "Stone Sign", "sign", 10, 6, "default", {
                  "* (An old stone plaque reads:)",
                  "* 'Press [C] or [Tab] anytime to check your LV, equip Weapons/Armor, or eat snacks!'"
              }}
          },
          {
              {"chest_ruins_1", 3, 2, "monster_candy", 2, "* You opened the chest and found 2x Monster Candy!", ""},
              {"chest_ruins_2", 14, 2, "toy_knife", 1, "* You found the Toy Knife (+6 ATK)! Equip it in [C] Menu!", ""},
              {"chest_ruins_3", 20, 11, "ribbon", 1, "* You found the Star Ribbon (+5 DEF) and a Spider Donut!", "spider_donut"}
          },
          {
              {"ruins_e1", "dust_mote", 8, 11, "horizontal", 2.0f, false, {}},
              {"ruins_e2", "bone_hound", 8, 3, "horizontal", 2.0f, false, {}},
              {"ruins_e3", "dust_mote", 15, 6, "vertical", 1.0f, false, {}},
              {"ruins_e4", "bone_hound", 16, 12, "horizontal", 2.0f, false, {}},
              {"boss_vesper", "vesper", 20, 6, "none", 0.0f, true, {
                  "* Wait, small traveler.",
                  "* Beyond this archway lies Frostcore Cavern - far colder and fiercer than these halls.",
                  "* Before I open the gate, show me the strength of your SOUL!"
              }}
          }
      },
      {
          1,
          "LEVEL 2: FROSTCORE CAVERN",
          "cavern",
          {rgb(31, 78, 107), rgb(18, 47, 66), rgb(11, 26, 38), rgb(16, 35, 51), rgb(27, 61, 84), rgb(25, 118, 150), rgb(72, 166, 201), rgb(56, 232, 255)},
          2, 7,
          {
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
          },
          4, 7,
          {22, 7, "TO OBSIDIAN THRONE", "boss_cryo"},
          {
              {"npc_snow", "Ice Scholar", "npc_snow", 3, 6, "npc", {
                  "* Brrr! Welcome to Frostcore Cavern!",
                  "* Listen closely: monsters here use COLOR MAGIC!",
                  "* When you see CYAN/BLUE bullets, freeze completely still to take zero damage.",
                  "* When you see ORANGE bullets, keep moving with WASD!"
              }}
          },
          {
              {"chest_cavern_1", 3, 2, "sea_tea", 1, "* You found Sea Tea! Restores 16 HP and boosts dodge speed!", ""},
              {"chest_cavern_2", 10, 12, "iron_scarf", 1, "* You found the Woven Mail Scarf (+10 DEF)!", ""},
              {"chest_cavern_3", 20, 2, "frost_edge", 1, "* You pulled the Glacier Blade (+13 ATK) from the crystal!", "cinnamon_bun"}
          },
          {
              {"cavern_e1", "glacier_slime", 8, 7, "vertical", 1.0f, false, {}},
              {"cavern_e2", "glacier_slime", 11, 3, "horizontal", 2.0f, false, {}},
              {"cavern_e3", "sentry_knight", 15, 7, "vertical", 1.0f, false, {}},
              {"cavern_e4", "sentry_knight", 18, 11, "horizontal", 2.0f, false, {}},
              {"boss_cryo", "commander_cryo", 20, 7, "none", 0.0f, true, {
                  "* HALT, traveler!",
                  "* I am Commander Cryo of the Cavern Guard.",
                  "* Let us test whether your courage melts or shatters under frost!"
              }}
          }
      },
      {
          2,
          "LEVEL 3: THE OBSIDIAN THRONE",
          "throne",
          {rgb(92, 31, 46), rgb(54, 17, 27), rgb(23, 11, 16), rgb(33, 16, 23), rgb(110, 26, 42), rgb(163, 44, 25), rgb(212, 175, 55), rgb(255, 215, 0)},
          2, 7,
          {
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
          },
          4, 7,
          {22, 7, "THE SUNLIT SURFACE", "boss_malakor"},
          {
              {"npc_echo", "Golden Echo", "npc_echo", 3, 6, "vesper", {
                  "* This is the final corridor - The Obsidian Throne.",
                  "* King Malakor awaits at the end of the crimson carpet.",
                  "* Stock up, equip your finest gear with [C], and heal at the SAVE Star!"
              }}
          },
          {
              {"chest_throne_1", 3, 2, "star_pie", 1, "* You found a Starlight Pie! Full HP recovery when needed!", ""},
              {"chest_throne_2", 3, 12, "aegis_cloak", 1, "* You found the royal Aegis Cloak (+16 DEF)!", ""},
              {"chest_throne_3", 14, 2, "rune_sabre", 1, "* You claimed the Sovereign Blade (+22 ATK)!", "cinnamon_bun"}
          },
          {
              {"throne_e1", "ash_wraith", 8, 7, "vertical", 1.0f, false, {}},
              {"throne_e2", "ash_wraith", 10, 3, "horizontal", 2.0f, false, {}},
              {"throne_e3", "royal_guardlet", 14, 11, "horizontal", 2.0f, false, {}},
              {"throne_e4", "royal_guardlet", 16, 7, "vertical", 1.0f, false, {}},
              {"boss_malakor", "king_malakor", 20, 7, "none", 0.0f, true, {
                  "* At last... footsteps echo in my throne hall again.",
                  "* Whether you fought your way here or walked in mercy, one final trial remains.",
                  "* Raise your SOUL, human! Let the starlight decide our dawn!"
              }}
          }
      }
  };
  return levels;
}

const std::vector<ShopEntry>& getSnackShopStock() {
  static const std::vector<ShopEntry> stock = {
      {"monster_candy", 15},
      {"spider_donut", 25},
      {"sea_tea", 35},
      {"cinnamon_bun", 45},
      {"star_pie", 90}
  };
  return stock;
}

const std::vector<ShopEntry>& getWeaponShopStock() {
  static const std::vector<ShopEntry> stock = {
      {"toy_knife", 35},
      {"notebook", 55},
      {"frost_edge", 95},
      {"burnt_pan", 135},
      {"rune_sabre", 200}
  };
  return stock;
}

} // namespace underfall
