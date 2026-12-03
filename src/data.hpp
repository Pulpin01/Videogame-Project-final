#pragma once

#include "renderer.hpp"
#include <string>
#include <vector>
#include <unordered_map>

namespace underfall {

constexpr int TILE_SIZE = 40;

int xpForNextLevel(int lv);

struct BaseStats {
  int maxHp;
  int baseAtk;
  int baseDef;
};

BaseStats statsForLevel(int lv);

enum class ItemType { Heal, Weapon, Armor };

struct ItemDef {
  std::string id;
  std::string name;
  ItemType type = ItemType::Heal;
  int heal = 0;
  int speedBoost = 0;
  int atk = 0;
  int def = 0;
  int hits = 1;
  float barSpeed = 420.0f;
  std::string slashStyle = "slash";
  Color color = rgb(255, 255, 255);
  int bonusMercy = 0;
  std::string desc;
};

struct ActOption {
  std::string name;
  int mercyGain = 0;
  int atkDrop = 0;
  std::string text;
};

struct EnemyDef {
  std::string id;
  std::string name;
  std::string sprite;
  std::string voice;
  int maxHp = 20;
  int atk = 5;
  int def = 2;
  int xpFight = 10;
  int xpSpare = 10;
  int gold = 10;
  bool isBoss = false;
  std::string intro;
  std::vector<std::string> flavor;
  std::vector<std::string> speech;
  int spareThreshold = 100;
  std::vector<std::string> patterns;
  std::vector<ActOption> acts;
};

struct LevelPalette {
  Color wallTop;
  Color wallFace;
  Color floorA;
  Color floorB;
  Color decor;
  Color liquid;
  Color pillar;
  Color gate;
};

struct NpcPlacement {
  std::string id;
  std::string name;
  std::string sprite;
  int x = 0;
  int y = 0;
  std::string voice = "npc";
  std::vector<std::string> lines;
};

struct ChestPlacement {
  std::string id;
  int x = 0;
  int y = 0;
  std::string item;
  int qty = 1;
  std::string text;
  std::string bonusItem;
};

struct EnemyPlacement {
  std::string id;
  std::string enemyId;
  int x = 0;
  int y = 0;
  std::string patrol = "none";
  float range = 0.0f;
  bool isBoss = false;
  std::vector<std::string> preDialogue;
};

struct PortalDef {
  int x = 0;
  int y = 0;
  std::string label;
  std::string requiresBoss;
};

struct LevelDef {
  int id = 0;
  std::string name;
  std::string music;
  LevelPalette palette;
  int spawnX = 0;
  int spawnY = 0;
  std::vector<std::string> map;
  int saveX = 0;
  int saveY = 0;
  PortalDef portal;
  std::vector<NpcPlacement> npcs;
  std::vector<ChestPlacement> chests;
  std::vector<EnemyPlacement> enemies;
};

struct ShopEntry {
  std::string id;
  int price = 0;
};

const std::unordered_map<std::string, ItemDef>& getItems();
const ItemDef* findItem(const std::string& id);
const std::unordered_map<std::string, EnemyDef>& getEnemies();
const EnemyDef* findEnemy(const std::string& id);
const std::vector<LevelDef>& getLevels();
const std::vector<ShopEntry>& getSnackShopStock();
const std::vector<ShopEntry>& getWeaponShopStock();

} // namespace underfall
