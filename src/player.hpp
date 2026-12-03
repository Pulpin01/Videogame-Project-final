#pragma once

#include "data.hpp"
#include <algorithm>
#include <string>
#include <vector>

namespace underfall {

struct InputState {
  bool left = false;
  bool right = false;
  bool up = false;
  bool down = false;
  bool slow = false; // X / Shift
};

struct LevelUpInfo {
  int lv = 1;
  int hpGain = 0;
  int atk = 10;
  int def = 10;
  int count = 1;
  bool wasBoss = false;
};

class PlayerState {
public:
  PlayerState() { reset(); }

  void reset() {
    name = "FRISK";
    lv = 1;
    xp = 0;
    gold = 20;
    BaseStats base = statsForLevel(1);
    maxHp = base.maxHp;
    hp = base.maxHp;
    baseAtk = base.baseAtk;
    baseDef = base.baseDef;
    weapon = "stick";
    armor = "bandage";
    inventory = {"monster_candy", "monster_candy", "spider_donut"};
    kills = 0;
    spares = 0;
  }

  int getTotalAtk() const {
    const auto* w = findItem(weapon);
    return baseAtk + (w ? w->atk : 0);
  }

  int getTotalDef() const {
    const auto* a = findItem(armor);
    return baseDef + (a ? a->def : 0);
  }

  bool cycleWeapon() {
    for (size_t i = 0; i < inventory.size(); ++i) {
      const auto* it = findItem(inventory[i]);
      if (it && it->type == ItemType::Weapon && inventory[i] != weapon) {
        std::string nextId = inventory[i];
        inventory.erase(inventory.begin() + static_cast<ptrdiff_t>(i));
        if (!weapon.empty()) inventory.push_back(weapon);
        weapon = nextId;
        return true;
      }
    }
    return false;
  }

  std::vector<LevelUpInfo> addXp(int amount) {
    xp += amount;
    std::vector<LevelUpInfo> gained;
    while (lv < 20 && xp >= xpForNextLevel(lv)) {
      xp -= xpForNextLevel(lv);
      lv++;
      BaseStats next = statsForLevel(lv);
      int hpGain = next.maxHp - maxHp;
      maxHp = next.maxHp;
      baseAtk = next.baseAtk;
      baseDef = next.baseDef;
      hp = maxHp;
      gained.push_back({lv, hpGain, getTotalAtk(), getTotalDef(), 1, false});
    }
    return gained;
  }

  std::string name;
  int lv = 1;
  int xp = 0;
  int gold = 20;
  int maxHp = 20;
  int hp = 20;
  int baseAtk = 10;
  int baseDef = 10;
  std::string weapon = "stick";
  std::string armor = "bandage";
  std::vector<std::string> inventory;
  int kills = 0;
  int spares = 0;
};

} // namespace underfall
