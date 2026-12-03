#include "game.hpp"
#include "sprites.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace underfall {

namespace {
constexpr float PI = 3.1415926535f;
}

Game::Game(HWND hwnd) : hwnd_(hwnd) {
  renderer_.init(hwnd);
  audio_.init();
  hasSave_ = saveExists();
  loadLevel(0, false);
}

Game::~Game() {
  audio_.shutdown();
}

std::string Game::getWindowTitle() const {
  const auto& levels = getLevels();
  std::string area = (levelIdx_ >= 0 && levelIdx_ < static_cast<int>(levels.size())) ? levels[static_cast<size_t>(levelIdx_)].name : "UNDERFALL";
  std::string snd = audio_.isMuted() ? "SOUND: OFF" : "SOUND: ON";
  return "UNDERFALL - " + area + "  |  [M] " + snd + "  |  [H / F1] HELP";
}

std::string Game::getSavePath() const {
  char buf[MAX_PATH]{};
  DWORD len = GetModuleFileNameA(nullptr, buf, MAX_PATH);
  std::string path(buf, len);
  size_t pos = path.find_last_of("\\/");
  std::string dir = (pos != std::string::npos) ? path.substr(0, pos + 1) : "";
  return dir + "underfall_save.dat";
}

bool Game::saveExists() const {
  std::ifstream f(getSavePath());
  return f.good();
}

void Game::saveGame() {
  std::ofstream out(getSavePath());
  if (!out) return;
  out << levelIdx_ << " " << px_ << " " << py_ << "\n";
  out << player_.lv << " " << player_.xp << " " << player_.gold << " "
      << player_.maxHp << " " << player_.hp << " " << player_.baseAtk << " " << player_.baseDef << " "
      << player_.kills << " " << player_.spares << "\n";
  out << player_.name << "\n";
  out << player_.weapon << "\n";
  out << player_.armor << "\n";
  out << player_.inventory.size() << "\n";
  for (const auto& item : player_.inventory) out << item << "\n";
  out << openedChests_.size() << "\n";
  for (const auto& c : openedChests_) out << c << "\n";
  out << clearedEnemies_.size() << "\n";
  for (const auto& e : clearedEnemies_) out << e << "\n";
  hasSave_ = true;
}

bool Game::loadSavedGame() {
  std::ifstream in(getSavePath());
  if (!in) return false;
  int savedLevel = 0;
  float savedPx = 80.0f, savedPy = 440.0f;
  if (!(in >> savedLevel >> savedPx >> savedPy)) return false;

  PlayerState p;
  if (!(in >> p.lv >> p.xp >> p.gold >> p.maxHp >> p.hp >> p.baseAtk >> p.baseDef >> p.kills >> p.spares)) return false;
  std::string dummy;
  std::getline(in, dummy);
  std::getline(in, p.name);
  std::getline(in, p.weapon);
  std::getline(in, p.armor);

  size_t invN = 0;
  if (!(in >> invN)) return false;
  std::getline(in, dummy);
  p.inventory.clear();
  for (size_t i = 0; i < invN; ++i) {
    std::string item;
    std::getline(in, item);
    if (!item.empty()) p.inventory.push_back(item);
  }

  size_t chestN = 0;
  if (!(in >> chestN)) return false;
  std::getline(in, dummy);
  openedChests_.clear();
  for (size_t i = 0; i < chestN; ++i) {
    std::string c;
    std::getline(in, c);
    if (!c.empty()) openedChests_.insert(c);
  }

  size_t enemyN = 0;
  if (!(in >> enemyN)) return false;
  std::getline(in, dummy);
  clearedEnemies_.clear();
  for (size_t i = 0; i < enemyN; ++i) {
    std::string e;
    std::getline(in, e);
    if (!e.empty()) clearedEnemies_.insert(e);
  }

  player_ = p;
  loadLevel(savedLevel, true);
  px_ = savedPx;
  py_ = savedPy;
  return true;
}

void Game::loadLevel(int idx, bool keepPos) {
  const auto& levels = getLevels();
  if (idx < 0 || idx >= static_cast<int>(levels.size())) idx = 0;
  levelIdx_ = idx;
  const auto& lvl = levels[static_cast<size_t>(idx)];
  if (!keepPos) {
    px_ = lvl.spawnX * TILE_SIZE + TILE_SIZE * 0.5f;
    py_ = lvl.spawnY * TILE_SIZE + TILE_SIZE * 0.5f;
  }
  encounterGrace_ = 1.2f;

  enemyEntities_.clear();
  for (const auto& e : lvl.enemies) {
    if (clearedEnemies_.count(e.id)) continue;
    EnemyEntity ent;
    ent.def = e;
    ent.wx = e.x * TILE_SIZE + TILE_SIZE * 0.5f;
    ent.wy = e.y * TILE_SIZE + TILE_SIZE * 0.5f;
    ent.originX = ent.wx;
    ent.originY = ent.wy;
    ent.phase = (static_cast<float>(std::rand()) / RAND_MAX) * PI * 2.0f;
    enemyEntities_.push_back(ent);
  }

  if (state_ == State::Overworld || state_ == State::Dialogue) {
    audio_.playMusic(lvl.music);
  }
}

void Game::startNewGame() {
  player_.reset();
  openedChests_.clear();
  clearedEnemies_.clear();
  loadLevel(0, false);
  state_ = State::Overworld;
  audio_.playMusic(getLevels()[0].music);
  startDialogue({
      "* Long ago, three guardians sealed the Underground beneath Whispering Ruins.",
      "* Move with [WASD], interact with [E / Enter / Space], and open Menu with [C].",
      "* Defeat or Spare monsters to earn EXP & GOLD, level up your SOUL, and reach the Surface!"
  }, "default");
}

void Game::confirmTitle() {
  audio_.sfxSelect();
  if (hasSave_ && titleIdx_ == 1) {
    if (loadSavedGame()) {
      state_ = State::Overworld;
      audio_.playMusic(getLevels()[static_cast<size_t>(levelIdx_)].music);
      return;
    }
  }
  startNewGame();
}

void Game::openMenu() {
  state_ = State::Menu;
  menuIdx_ = 0;
  menuNotice_.clear();
  audio_.sfxSelect();
}

void Game::startDialogue(const std::vector<std::string>& lines, const std::string& voice, std::function<void()> callback) {
  state_ = State::Dialogue;
  dialogueLines_ = lines;
  dialogueIdx_ = 0;
  dialogueChar_ = 0;
  dialogueTimer_ = 0.0f;
  dialogueVoice_ = voice;
  dialogueCallback_ = std::move(callback);
}

void Game::advanceDialogue() {
  if (dialogueIdx_ >= dialogueLines_.size()) return;
  const std::string& current = dialogueLines_[dialogueIdx_];
  if (dialogueChar_ < current.size()) {
    dialogueChar_ = current.size();
    return;
  }
  audio_.sfxSelect();
  dialogueIdx_++;
  if (dialogueIdx_ >= dialogueLines_.size()) {
    auto cb = std::move(dialogueCallback_);
    dialogueCallback_ = nullptr;
    state_ = State::Overworld;
    if (cb) cb();
  } else {
    dialogueChar_ = 0;
    dialogueTimer_ = 0.0f;
  }
}

void Game::triggerBattle(const EnemyEntity& e, bool firstStrike) {
  const auto* enemyDef = findEnemy(e.def.enemyId);
  if (!enemyDef) return;

  EnemyDef defCopy = *enemyDef;
  std::string eid = e.def.id;
  auto beginFlash = [this, defCopy, eid, firstStrike]() {
    state_ = State::EncounterFlash;
    flashTimer_ = 0.55f;
    audio_.sfxEncounter();
    pendingBattle_ = {true, defCopy, eid, firstStrike};
  };

  if (!firstStrike && !e.def.preDialogue.empty()) {
    startDialogue(e.def.preDialogue, enemyDef->voice, beginFlash);
  } else {
    beginFlash();
  }
}

void Game::performOverworldStrike() {
  if (slashCooldown_ > 0.0f) return;
  const auto* w = findItem(player_.weapon);
  slashCooldown_ = 0.35f;
  slashAnim_ = {true, dir_, w ? w->color : rgb(255, 255, 255), 0.24f, 0.24f};
  audio_.sfxSlash();

  float ox = 0.0f, oy = 28.0f;
  if (dir_ == "up") { ox = 0.0f; oy = -28.0f; }
  else if (dir_ == "left") { ox = -28.0f; oy = 0.0f; }
  else if (dir_ == "right") { ox = 28.0f; oy = 0.0f; }

  float hitX = px_ + ox;
  float hitY = py_ + oy;
  for (const auto& e : enemyEntities_) {
    float rad = e.def.isBoss ? 52.0f : 44.0f;
    if (std::hypot(hitX - e.wx, hitY - e.wy) < rad) {
      triggerBattle(e, true);
      return;
    }
  }
}

void Game::onBattleEnd(const BattleOutcome& outcome) {
  const auto& lvl = getLevels()[static_cast<size_t>(levelIdx_)];
  if (outcome.result == "gameover") {
    state_ = State::GameOver;
    gameOverIdx_ = 0;
    audio_.stopMusic();
    audio_.sfxHurt();
    return;
  }

  if (outcome.result == "win_fight" || outcome.result == "win_spare") {
    if (outcome.result == "win_fight") player_.kills++;
    else player_.spares++;

    if (!outcome.overworldId.empty()) {
      clearedEnemies_.insert(outcome.overworldId);
      enemyEntities_.erase(
          std::remove_if(enemyEntities_.begin(), enemyEntities_.end(), [&](const EnemyEntity& e) { return e.def.id == outcome.overworldId; }),
          enemyEntities_.end());
    }
    player_.gold += outcome.gold;
    auto levelUps = player_.addXp(outcome.xp);
    if (!levelUps.empty()) {
      levelUpInfo_ = levelUps.back();
      levelUpInfo_.count = static_cast<int>(levelUps.size());
      levelUpInfo_.wasBoss = outcome.isBoss;
      hasLevelUpInfo_ = true;
      state_ = State::LevelUp;
      audio_.playMusic(lvl.music);
      audio_.sfxLevelUp();
      return;
    }

    state_ = State::Overworld;
    audio_.playMusic(lvl.music);
    if (outcome.isBoss) {
      onBossCleared();
    }
    return;
  }

  encounterGrace_ = 2.0f;
  state_ = State::Overworld;
  audio_.playMusic(lvl.music);
}

void Game::closeLevelUp() {
  audio_.sfxSelect();
  bool wasBoss = hasLevelUpInfo_ && levelUpInfo_.wasBoss;
  hasLevelUpInfo_ = false;
  state_ = State::Overworld;
  if (wasBoss) {
    onBossCleared();
  }
}

void Game::onBossCleared() {
  const auto& levels = getLevels();
  const auto& lvl = levels[static_cast<size_t>(levelIdx_)];
  if (levelIdx_ == static_cast<int>(levels.size()) - 1) {
    startDialogue({
        "* The golden barrier behind King Malakor shimmers open!",
        "* Step into the Portal on the right to reach the Sunlit Surface!"
    }, "vesper");
  } else {
    startDialogue({
        "* The Gatekeeper's seal dissolves! The portal to " + lvl.portal.label + " is now open!"
    }, "default");
  }
}

void Game::onKeyDown(int vk) {
  if (vk == 'A' || vk == VK_LEFT) input_.left = true;
  if (vk == 'D' || vk == VK_RIGHT) input_.right = true;
  if (vk == 'W' || vk == VK_UP) input_.up = true;
  if (vk == 'S' || vk == VK_DOWN) input_.down = true;
  if (vk == 'X' || vk == VK_SHIFT) input_.slow = true;

  if (vk == 'M') {
    audio_.toggleMute();
    return;
  }

  if (vk == 'H' || vk == VK_F1) {
    if (state_ == State::Help) {
      state_ = stateBeforeHelp_;
      audio_.sfxCancel();
    } else if (state_ != State::Battle && state_ != State::EncounterFlash) {
      stateBeforeHelp_ = state_;
      state_ = State::Help;
      audio_.sfxSelect();
    }
    return;
  }

  bool confirm = (vk == 'E' || vk == VK_RETURN || vk == VK_SPACE);
  bool cancel = (vk == 'X' || vk == VK_SHIFT || vk == VK_BACK || vk == VK_ESCAPE);

  if (state_ == State::Help) {
    if (confirm || cancel) {
      state_ = stateBeforeHelp_;
      audio_.sfxCancel();
    }
    return;
  }

  if (state_ == State::Title) {
    if (hasSave_ && (vk == 'W' || vk == 'S' || vk == VK_UP || vk == VK_DOWN)) {
      titleIdx_ = (titleIdx_ + 1) % 2;
      audio_.sfxMove();
    } else if (confirm) {
      confirmTitle();
    }
  } else if (state_ == State::Overworld) {
    if (confirm) {
      tryInteract();
    } else if (vk == 'F') {
      performOverworldStrike();
    } else if (vk == 'Q') {
      if (player_.cycleWeapon()) {
        audio_.sfxSelect();
        const auto* w = findItem(player_.weapon);
        toast_ = {true, "Equipped: " + (w ? w->name : "Weapon") + " (+" + std::to_string(w ? w->atk : 0) + " ATK)", 2.0f, w ? w->color : rgb(255, 255, 85)};
      } else {
        audio_.sfxCancel();
        toast_ = {true, "Find or buy more Weapons in [C] -> WEAPONS!", 2.0f, rgb(170, 170, 170)};
      }
    } else if (vk == 'C' || vk == VK_TAB) {
      openMenu();
    }
  } else if (state_ == State::Dialogue) {
    if (confirm) {
      advanceDialogue();
    } else if (cancel && dialogueIdx_ < dialogueLines_.size()) {
      dialogueChar_ = dialogueLines_[dialogueIdx_].size();
    }
  } else if (state_ == State::Menu) {
    handleMenuKey(vk);
  } else if (state_ == State::Battle && battle_) {
    battle_->handleKeyDown(vk);
  } else if (state_ == State::LevelUp) {
    if (confirm || cancel) closeLevelUp();
  } else if (state_ == State::GameOver) {
    if (vk == 'A' || vk == 'D' || vk == 'W' || vk == 'S' || vk == VK_LEFT || vk == VK_RIGHT || vk == VK_UP || vk == VK_DOWN) {
      gameOverIdx_ = (gameOverIdx_ + 1) % 2;
      audio_.sfxMove();
    } else if (confirm) {
      audio_.sfxSelect();
      if (gameOverIdx_ == 0) {
        if (!loadSavedGame()) {
          player_.hp = player_.maxHp;
          loadLevel(levelIdx_, false);
        }
        state_ = State::Overworld;
        audio_.playMusic(getLevels()[static_cast<size_t>(levelIdx_)].music);
      } else {
        state_ = State::Title;
      }
    }
  } else if (state_ == State::Victory) {
    if (confirm) {
      audio_.sfxSelect();
      state_ = State::Title;
      titleIdx_ = 0;
      audio_.stopMusic();
    }
  }
}

void Game::onKeyUp(int vk) {
  if (vk == 'A' || vk == VK_LEFT) input_.left = false;
  if (vk == 'D' || vk == VK_RIGHT) input_.right = false;
  if (vk == 'W' || vk == VK_UP) input_.up = false;
  if (vk == 'S' || vk == VK_DOWN) input_.down = false;
  if (vk == 'X' || vk == VK_SHIFT) input_.slow = false;

  if (state_ == State::Battle && battle_) {
    battle_->handleKeyUp(vk);
  }
}

void Game::onClick(float cx, float cy) {
  if (state_ == State::Title) {
    confirmTitle();
  } else if (state_ == State::Help) {
    state_ = stateBeforeHelp_;
    audio_.sfxCancel();
  } else if (state_ == State::Battle && battle_) {
    battle_->handleClick(cx, cy);
  } else if (state_ == State::Dialogue) {
    advanceDialogue();
  } else if (state_ == State::Menu) {
    handleMenuClick(cx, cy);
  } else if (state_ == State::LevelUp) {
    closeLevelUp();
  }
}

std::vector<Game::MenuEntry> Game::getMenuList() const {
  std::vector<MenuEntry> out;
  if (menuTab_ == 0) {
    for (int i = 0; i < static_cast<int>(player_.inventory.size()); ++i) {
      const auto* it = findItem(player_.inventory[static_cast<size_t>(i)]);
      if (it && it->type == ItemType::Heal) out.push_back({it->id, i, 0, it});
    }
  } else if (menuTab_ == 1) {
    for (int i = 0; i < static_cast<int>(player_.inventory.size()); ++i) {
      const auto* it = findItem(player_.inventory[static_cast<size_t>(i)]);
      if (it && (it->type == ItemType::Weapon || it->type == ItemType::Armor)) out.push_back({it->id, i, 0, it});
    }
  } else if (menuTab_ == 2) {
    for (const auto& s : getSnackShopStock()) {
      const auto* it = findItem(s.id);
      if (it) out.push_back({s.id, -1, s.price, it});
    }
  } else {
    for (const auto& s : getWeaponShopStock()) {
      const auto* it = findItem(s.id);
      if (it) out.push_back({s.id, -1, s.price, it});
    }
  }
  return out;
}

void Game::handleMenuKey(int vk) {
  bool confirm = (vk == 'E' || vk == VK_RETURN || vk == VK_SPACE);
  bool cancel = (vk == 'X' || vk == VK_SHIFT || vk == 'C' || vk == VK_TAB || vk == VK_ESCAPE);

  if (cancel) {
    audio_.sfxCancel();
    state_ = State::Overworld;
    return;
  }
  if (vk == 'A' || vk == VK_LEFT) {
    menuTab_ = (menuTab_ + 3) % 4;
    menuIdx_ = 0;
    menuNotice_.clear();
    audio_.sfxMove();
    return;
  }
  if (vk == 'D' || vk == VK_RIGHT) {
    menuTab_ = (menuTab_ + 1) % 4;
    menuIdx_ = 0;
    menuNotice_.clear();
    audio_.sfxMove();
    return;
  }

  auto list = getMenuList();
  if (list.empty()) return;
  int count = static_cast<int>(list.size());

  if (vk == 'W' || vk == VK_UP) {
    menuIdx_ = (menuIdx_ + count - 1) % count;
    audio_.sfxMove();
  } else if (vk == 'S' || vk == VK_DOWN) {
    menuIdx_ = (menuIdx_ + 1) % count;
    audio_.sfxMove();
  } else if (confirm) {
    if (menuIdx_ < 0 || menuIdx_ >= count) return;
    const auto& entry = list[static_cast<size_t>(menuIdx_)];
    if (!entry.item) return;

    if (menuTab_ == 0) {
      player_.inventory.erase(player_.inventory.begin() + entry.invIdx);
      int prev = player_.hp;
      player_.hp = std::min(player_.maxHp, player_.hp + entry.item->heal);
      audio_.sfxHeal();
      menuNotice_ = "Ate " + entry.item->name + "! Recovered " + std::to_string(player_.hp - prev) + " HP.";
      int nextCount = static_cast<int>(getMenuList().size());
      menuIdx_ = std::min(menuIdx_, std::max(0, nextCount - 1));
    } else if (menuTab_ == 1) {
      if (entry.item->type == ItemType::Weapon) {
        std::string old = player_.weapon;
        player_.weapon = entry.id;
        player_.inventory.erase(player_.inventory.begin() + entry.invIdx);
        if (!old.empty()) player_.inventory.push_back(old);
        audio_.sfxSelect();
        menuNotice_ = "Equipped " + entry.item->name + "! (+" + std::to_string(entry.item->atk) + " ATK)";
      } else if (entry.item->type == ItemType::Armor) {
        std::string old = player_.armor;
        player_.armor = entry.id;
        player_.inventory.erase(player_.inventory.begin() + entry.invIdx);
        if (!old.empty()) player_.inventory.push_back(old);
        audio_.sfxSelect();
        menuNotice_ = "Equipped " + entry.item->name + "! (+" + std::to_string(entry.item->def) + " DEF)";
      }
      int nextCount = static_cast<int>(getMenuList().size());
      menuIdx_ = std::min(menuIdx_, std::max(0, nextCount - 1));
    } else if (menuTab_ == 2) {
      if (player_.gold >= entry.price) {
        if (player_.inventory.size() >= 16) {
          audio_.sfxCancel();
          menuNotice_ = "Inventory full (max 16 items)!";
        } else {
          player_.gold -= entry.price;
          player_.inventory.push_back(entry.id);
          audio_.sfxHeal();
          menuNotice_ = "Bought " + entry.item->name + " for " + std::to_string(entry.price) + "G!";
        }
      } else {
        audio_.sfxCancel();
        menuNotice_ = "Not enough GOLD!";
      }
    } else {
      bool alreadyOwned = (player_.weapon == entry.id) ||
                          (std::find(player_.inventory.begin(), player_.inventory.end(), entry.id) != player_.inventory.end());
      if (alreadyOwned) {
        audio_.sfxCancel();
        menuNotice_ = "You already own " + entry.item->name + "!";
      } else if (player_.gold >= entry.price) {
        player_.gold -= entry.price;
        std::string old = player_.weapon;
        player_.weapon = entry.id;
        if (!old.empty()) player_.inventory.push_back(old);
        audio_.sfxLevelUp();
        menuNotice_ = "Bought & equipped " + entry.item->name + "! (+" + std::to_string(entry.item->atk) + " ATK)";
      } else {
        audio_.sfxCancel();
        menuNotice_ = "Not enough GOLD!";
      }
    }
  }
}

void Game::handleMenuClick(float cx, float cy) {
  if (cy >= 56 && cy <= 96 && cx >= 314 && cx <= 756) {
    int tabIdx = static_cast<int>(std::floor((cx - 320.0f) / 108.0f));
    if (tabIdx >= 0 && tabIdx < 4) {
      menuTab_ = tabIdx;
      menuIdx_ = 0;
      menuNotice_.clear();
      audio_.sfxMove();
    }
    return;
  }
  auto list = getMenuList();
  int limit = std::min(8, static_cast<int>(list.size()));
  for (int i = 0; i < limit; ++i) {
    float y = 114.0f + i * 36.0f;
    if (cx >= 325 && cx <= 745 && cy >= y && cy <= y + 30) {
      menuIdx_ = i;
      handleMenuKey(VK_RETURN);
      return;
    }
  }
}

void Game::tryInteract() {
  const auto& lvl = getLevels()[static_cast<size_t>(levelIdx_)];
  const float interactDist = 48.0f;

  float sx = lvl.saveX * TILE_SIZE + TILE_SIZE * 0.5f;
  float sy = lvl.saveY * TILE_SIZE + TILE_SIZE * 0.5f;
  if (std::hypot(px_ - sx, py_ - sy) < interactDist) {
    player_.hp = player_.maxHp;
    saveGame();
    audio_.sfxSave();
    int needed = xpForNextLevel(player_.lv) - player_.xp;
    startDialogue({
        "* (The golden star fills your SOUL with warmth.)",
        "* HP fully restored! File saved at " + lvl.name + ".",
        "* LV " + std::to_string(player_.lv) + "  |  EXP to next LV: " + std::to_string(needed) + "  |  GOLD: " + std::to_string(player_.gold) + "G"
    }, "default");
    return;
  }

  for (const auto& npc : lvl.npcs) {
    float nx = npc.x * TILE_SIZE + TILE_SIZE * 0.5f;
    float ny = npc.y * TILE_SIZE + TILE_SIZE * 0.5f;
    if (std::hypot(px_ - nx, py_ - ny) < interactDist) {
      startDialogue(npc.lines, npc.voice);
      return;
    }
  }

  for (const auto& chest : lvl.chests) {
    float cx = chest.x * TILE_SIZE + TILE_SIZE * 0.5f;
    float cy = chest.y * TILE_SIZE + TILE_SIZE * 0.5f;
    if (std::hypot(px_ - cx, py_ - cy) < interactDist) {
      if (openedChests_.count(chest.id)) {
        startDialogue({"* (The chest is empty.)"});
      } else {
        openedChests_.insert(chest.id);
        for (int i = 0; i < chest.qty; ++i) player_.inventory.push_back(chest.item);
        if (!chest.bonusItem.empty()) player_.inventory.push_back(chest.bonusItem);
        audio_.sfxHeal();
        startDialogue({chest.text});
      }
      return;
    }
  }

  for (const auto& e : enemyEntities_) {
    if (std::hypot(px_ - e.wx, py_ - e.wy) < 52.0f) {
      triggerBattle(e);
      return;
    }
  }

  float prtx = lvl.portal.x * TILE_SIZE + TILE_SIZE * 0.5f;
  float prty = lvl.portal.y * TILE_SIZE + TILE_SIZE * 0.5f;
  if (std::hypot(px_ - prtx, py_ - prty) < interactDist) {
    enterPortal();
  }
}

void Game::enterPortal() {
  const auto& levels = getLevels();
  const auto& lvl = levels[static_cast<size_t>(levelIdx_)];
  if (!clearedEnemies_.count(lvl.portal.requiresBoss)) {
    audio_.sfxCancel();
    startDialogue({"* The portal is sealed by the Level Guardian's magic!"});
    return;
  }
  audio_.sfxSave();
  if (levelIdx_ + 1 < static_cast<int>(levels.size())) {
    int nextIdx = levelIdx_ + 1;
    loadLevel(nextIdx, false);
    saveGame();
    startDialogue({"* Entered " + levels[static_cast<size_t>(nextIdx)].name + "!"});
  } else {
    state_ = State::Victory;
    audio_.stopMusic();
    audio_.sfxLevelUp();
  }
}

bool Game::isBlocked(float wx, float wy) const {
  const auto& lvl = getLevels()[static_cast<size_t>(levelIdx_)];
  const float r = 11.0f;
  const float pts[4][2] = {{wx - r, wy - 4}, {wx + r, wy - 4}, {wx - r, wy + 13}, {wx + r, wy + 13}};
  for (const auto& p : pts) {
    int tx = static_cast<int>(std::floor(p[0] / TILE_SIZE));
    int ty = static_cast<int>(std::floor(p[1] / TILE_SIZE));
    if (ty < 0 || ty >= static_cast<int>(lvl.map.size()) || tx < 0 || tx >= static_cast<int>(lvl.map[0].size())) return true;
    char ch = lvl.map[static_cast<size_t>(ty)][static_cast<size_t>(tx)];
    if (ch == '#' || ch == '~' || ch == 'P') return true;
  }
  return false;
}

std::string Game::getNearestPrompt() const {
  const auto& lvl = getLevels()[static_cast<size_t>(levelIdx_)];
  float sx = lvl.saveX * TILE_SIZE + TILE_SIZE * 0.5f;
  float sy = lvl.saveY * TILE_SIZE + TILE_SIZE * 0.5f;
  if (std::hypot(px_ - sx, py_ - sy) < 48.0f) return "[E] SAVE & HEAL";

  for (const auto& npc : lvl.npcs) {
    float nx = npc.x * TILE_SIZE + TILE_SIZE * 0.5f;
    float ny = npc.y * TILE_SIZE + TILE_SIZE * 0.5f;
    if (std::hypot(px_ - nx, py_ - ny) < 48.0f) return "[E] " + npc.name;
  }
  for (const auto& chest : lvl.chests) {
    if (openedChests_.count(chest.id)) continue;
    float cx = chest.x * TILE_SIZE + TILE_SIZE * 0.5f;
    float cy = chest.y * TILE_SIZE + TILE_SIZE * 0.5f;
    if (std::hypot(px_ - cx, py_ - cy) < 48.0f) return "[E] OPEN CHEST";
  }
  float prtx = lvl.portal.x * TILE_SIZE + TILE_SIZE * 0.5f;
  float prty = lvl.portal.y * TILE_SIZE + TILE_SIZE * 0.5f;
  if (std::hypot(px_ - prtx, py_ - prty) < 48.0f) {
    return clearedEnemies_.count(lvl.portal.requiresBoss) ? ("[E] " + lvl.portal.label) : "SEALED BY BOSS";
  }
  return "";
}

void Game::update(float dt) {
  time_ += dt;
  if (slashCooldown_ > 0.0f) slashCooldown_ -= dt;
  if (slashAnim_.active) {
    slashAnim_.timer -= dt;
    if (slashAnim_.timer <= 0.0f) slashAnim_.active = false;
  }
  if (toast_.active) {
    toast_.timer -= dt;
    if (toast_.timer <= 0.0f) toast_.active = false;
  }

  if (state_ == State::Overworld) {
    if (encounterGrace_ > 0.0f) encounterGrace_ -= dt;
    float mx = (input_.right ? 1.0f : 0.0f) - (input_.left ? 1.0f : 0.0f);
    float my = (input_.down ? 1.0f : 0.0f) - (input_.up ? 1.0f : 0.0f);

    isMoving_ = (mx != 0.0f || my != 0.0f);
    if (isMoving_) {
      if (std::abs(mx) >= std::abs(my)) {
        dir_ = (mx < 0.0f) ? "left" : "right";
      } else {
        dir_ = (my < 0.0f) ? "up" : "down";
      }
      float len = std::hypot(mx, my);
      mx /= len;
      my /= len;
      const float speed = 165.0f;
      float nx = px_ + mx * speed * dt;
      if (!isBlocked(nx, py_)) px_ = nx;
      float ny = py_ + my * speed * dt;
      if (!isBlocked(px_, ny)) py_ = ny;

      walkTimer_ += dt;
      if (walkTimer_ >= 0.16f) {
        walkTimer_ = 0.0f;
        walkFrame_++;
      }
    }

    for (auto& e : enemyEntities_) {
      if (e.def.patrol == "horizontal") {
        e.wx = e.originX + std::sin(time_ * 1.6f + e.phase) * e.def.range * TILE_SIZE * 0.55f;
      } else if (e.def.patrol == "vertical") {
        e.wy = e.originY + std::sin(time_ * 1.6f + e.phase) * e.def.range * TILE_SIZE * 0.55f;
      }
      if (encounterGrace_ <= 0.0f && std::hypot(px_ - e.wx, py_ - e.wy) < (e.def.isBoss ? 32.0f : 26.0f)) {
        triggerBattle(e);
        break;
      }
    }

    const auto& lvl = getLevels()[static_cast<size_t>(levelIdx_)];
    float prtx = lvl.portal.x * TILE_SIZE + TILE_SIZE * 0.5f;
    float prty = lvl.portal.y * TILE_SIZE + TILE_SIZE * 0.5f;
    if (clearedEnemies_.count(lvl.portal.requiresBoss) && std::hypot(px_ - prtx, py_ - prty) < 20.0f) {
      enterPortal();
    }
  } else if (state_ == State::Dialogue) {
    if (dialogueIdx_ < dialogueLines_.size()) {
      const std::string& line = dialogueLines_[dialogueIdx_];
      if (dialogueChar_ < line.size()) {
        dialogueTimer_ += dt;
        while (dialogueTimer_ >= 0.024f && dialogueChar_ < line.size()) {
          dialogueTimer_ -= 0.024f;
          char ch = line[dialogueChar_];
          dialogueChar_++;
          if (ch != ' ' && dialogueChar_ % 2 == 0) {
            audio_.sfxBlip(dialogueVoice_);
          }
        }
      }
    }
  } else if (state_ == State::EncounterFlash) {
    flashTimer_ -= dt;
    if (flashTimer_ <= 0.0f && pendingBattle_.active) {
      PendingBattle pb = pendingBattle_;
      pendingBattle_.active = false;
      battle_ = std::make_unique<BattleSystem>(
          player_, audio_, pb.enemyDef, pb.overworldId,
          [this](const BattleOutcome& res) { onBattleEnd(res); },
          pb.firstStrike);
      state_ = State::Battle;
      audio_.playMusic(pb.enemyDef.isBoss ? "boss" : "battle");
    }
  } else if (state_ == State::Battle && battle_) {
    battle_->update(dt, input_);
  }
}

void Game::renderOverworld(Renderer& r) {
  const auto& lvl = getLevels()[static_cast<size_t>(levelIdx_)];
  int mapW = static_cast<int>(lvl.map[0].size()) * TILE_SIZE;
  int mapH = static_cast<int>(lvl.map.size()) * TILE_SIZE;
  const int viewH = 516;
  float camX = std::max(0.0f, std::min(static_cast<float>(mapW - 800), px_ - 400.0f));
  float camY = std::max(0.0f, std::min(static_cast<float>(mapH - viewH), py_ - viewH * 0.5f));
  float ox = -std::round(camX);
  float oy = -std::round(camY);

  r.clear(rgb(0, 0, 0));
  r.setClip(0, 0, 800, viewH);

  const auto& pal = lvl.palette;
  for (int ty = 0; ty < static_cast<int>(lvl.map.size()); ++ty) {
    const auto& row = lvl.map[static_cast<size_t>(ty)];
    for (int tx = 0; tx < static_cast<int>(row.size()); ++tx) {
      char ch = row[static_cast<size_t>(tx)];
      float x = ox + tx * TILE_SIZE;
      float y = oy + ty * TILE_SIZE;

      if (ch == '#') {
        r.fillRect(x, y, TILE_SIZE, TILE_SIZE, pal.wallFace);
        r.fillRect(x, y, TILE_SIZE, TILE_SIZE - 10, pal.wallTop);
        r.strokeRect(x + 0.5f, y + 0.5f, TILE_SIZE - 1, TILE_SIZE - 1, rgb(0, 0, 0, 90), 1.0f);
      } else if (ch == '~') {
        r.fillRect(x, y, TILE_SIZE, TILE_SIZE, pal.liquid);
        float wave = std::sin(time_ * 2.5f + tx + ty) * 4.0f;
        r.fillRect(x + 6, y + 16 + wave, 14, 3, rgb(255, 255, 255, 36));
        r.fillRect(x + 20, y + 26 - wave, 12, 3, rgb(255, 255, 255, 36));
      } else {
        r.fillRect(x, y, TILE_SIZE, TILE_SIZE, ((tx + ty) % 2 == 0) ? pal.floorA : pal.floorB);
        if (ch == ',') {
          r.fillRect(x + 4, y + 4, TILE_SIZE - 8, TILE_SIZE - 8, pal.decor);
        } else if (ch == 'P') {
          r.fillRect(x + 6, y + 4, TILE_SIZE - 12, TILE_SIZE - 6, rgb(0, 0, 0));
          r.fillRect(x + 8, y + 6, TILE_SIZE - 16, TILE_SIZE - 12, pal.pillar);
          r.fillRect(x + 10, y + 8, 5, TILE_SIZE - 16, rgb(255, 255, 255, 56));
        }
      }
    }
  }

  float prtx = ox + lvl.portal.x * TILE_SIZE + TILE_SIZE * 0.5f;
  float prty = oy + lvl.portal.y * TILE_SIZE + TILE_SIZE * 0.5f;
  bool portalOpen = clearedEnemies_.count(lvl.portal.requiresBoss) > 0;
  r.fillCircle(prtx, prty, 12.0f, portalOpen ? Color(pal.gate.r, pal.gate.g, pal.gate.b, 140) : rgb(34, 34, 34, 102));
  r.strokeCircle(prtx, prty, 15.0f + std::sin(time_ * 5.0f) * 2.0f, portalOpen ? pal.gate : rgb(85, 85, 85), 3.0f);

  sprites::drawSaveStar(r, ox + lvl.saveX * TILE_SIZE + TILE_SIZE * 0.5f, oy + lvl.saveY * TILE_SIZE + TILE_SIZE * 0.5f, time_);

  for (const auto& chest : lvl.chests) {
    sprites::drawChest(r, ox + chest.x * TILE_SIZE + TILE_SIZE * 0.5f, oy + chest.y * TILE_SIZE + TILE_SIZE * 0.5f, openedChests_.count(chest.id) > 0);
  }
  for (const auto& npc : lvl.npcs) {
    sprites::drawNPC(r, ox + npc.x * TILE_SIZE + TILE_SIZE * 0.5f, oy + npc.y * TILE_SIZE + TILE_SIZE * 0.5f, npc.sprite, time_);
  }
  for (const auto& e : enemyEntities_) {
    const auto* def = findEnemy(e.def.enemyId);
    if (def) sprites::drawOverworldEnemy(r, ox + e.wx, oy + e.wy, def->sprite, e.def.isBoss, time_);
  }

  sprites::drawPlayer(r, ox + px_, oy + py_, dir_, walkFrame_, isMoving_);

  if (slashAnim_.active) {
    float prog = 1.0f - slashAnim_.timer / slashAnim_.maxTime;
    float a0 = PI * 0.5f - 0.9f, a1 = PI * 0.5f + 0.9f;
    if (slashAnim_.dir == "right") { a0 = -0.9f; a1 = 0.9f; }
    else if (slashAnim_.dir == "left") { a0 = PI - 0.9f; a1 = PI + 0.9f; }
    else if (slashAnim_.dir == "up") { a0 = -PI * 0.5f - 0.9f; a1 = -PI * 0.5f + 0.9f; }
    float curA = a0 + (a1 - a0) * prog;
    r.drawArc(ox + px_, oy + py_, 26.0f, a0, curA, slashAnim_.color, 4.0f);
    r.drawLine(ox + px_, oy + py_, ox + px_ + std::cos(curA) * 32.0f, oy + py_ + std::sin(curA) * 32.0f, slashAnim_.color, 4.0f);
  }

  if (state_ == State::Overworld) {
    std::string prompt = getNearestPrompt();
    if (!prompt.empty()) {
      int tw = r.measureTextWidth(prompt, 12, true) + 14;
      r.fillRect(ox + px_ - tw * 0.5f, oy + py_ - 46, static_cast<float>(tw), 20, rgb(0, 0, 0));
      r.strokeRect(ox + px_ - tw * 0.5f, oy + py_ - 46, static_cast<float>(tw), 20, rgb(255, 255, 85), 2.0f);
      r.drawText(prompt, ox + px_, oy + py_ - 32, 12, true, rgb(255, 255, 85), TextAlign::Center);
    }
  }

  r.clearClip();

  // Bottom HUD Strip
  r.fillRect(0, viewH, 800, 84, rgb(0, 0, 0));
  r.drawLine(0, viewH, 800, viewH, rgb(255, 255, 255), 3.0f);
  r.strokeRect(10, viewH + 8, 256, 68, rgb(68, 68, 68), 2.0f);
  r.strokeRect(274, viewH + 8, 242, 68, rgb(68, 68, 68), 2.0f);
  r.strokeRect(524, viewH + 8, 266, 68, rgb(68, 68, 68), 2.0f);

  r.drawText(player_.name + "   LV " + std::to_string(player_.lv), 22, viewH + 30, 17, true, rgb(255, 255, 255), TextAlign::Left);
  r.drawText("HP", 22, viewH + 58, 14, true, rgb(255, 255, 255), TextAlign::Left);
  r.fillRect(48, viewH + 45, 128, 15, rgb(255, 34, 51));
  r.fillRect(48, viewH + 45, (static_cast<float>(player_.hp) / std::max(1, player_.maxHp)) * 128.0f, 15, rgb(255, 255, 0));
  r.drawText(std::to_string(player_.hp) + "/" + std::to_string(player_.maxHp), 184, viewH + 58, 14, true, rgb(255, 255, 255), TextAlign::Left);

  int nextXp = xpForNextLevel(player_.lv);
  r.drawText("GOLD: " + std::to_string(player_.gold) + "G", 284, viewH + 30, 14, true, rgb(255, 215, 0), TextAlign::Left);
  r.drawText("ATK " + std::to_string(player_.getTotalAtk()) + " DEF " + std::to_string(player_.getTotalDef()), 392, viewH + 30, 13, true, rgb(204, 204, 204), TextAlign::Left);
  r.drawText("EXP", 286, viewH + 58, 13, true, rgb(56, 232, 255), TextAlign::Left);
  r.fillRect(320, viewH + 46, 120, 14, rgb(34, 34, 34));
  r.fillRect(320, viewH + 46, std::min(120.0f, (static_cast<float>(player_.xp) / std::max(1, nextXp)) * 120.0f), 14, rgb(56, 232, 255));
  r.drawText(std::to_string(player_.xp) + "/" + std::to_string(nextXp), 446, viewH + 58, 13, true, rgb(255, 255, 255), TextAlign::Left);

  const auto* wpn = findItem(player_.weapon);
  const auto* arm = findItem(player_.armor);
  r.drawText("WPN: " + (wpn ? wpn->name : "Stick") + " (" + std::to_string(wpn ? wpn->hits : 1) + "-HIT)",
             534, viewH + 29, 13, true, wpn ? wpn->color : rgb(255, 255, 255), TextAlign::Left);
  r.drawText("ARM: " + (arm ? arm->name : "Bandage"), 534, viewH + 48, 13, true, rgb(187, 187, 187), TextAlign::Left);
  r.drawText("[F] Slash  [Q] Swap  [C] Shop", 534, viewH + 67, 12, false, rgb(255, 255, 85), TextAlign::Left);

  // Top-left Goal Banner
  bool bossCleared = clearedEnemies_.count(lvl.portal.requiresBoss) > 0;
  r.fillRect(10, 10, 336, 26, rgb(0, 0, 0, 194));
  r.strokeRect(10, 10, 336, 26, bossCleared ? rgb(56, 255, 106) : rgb(255, 153, 0), 1.5f);
  r.drawText(bossCleared ? "* PORTAL OPEN! Head right to advance!" : "* GOAL: Explore & defeat/spare the Boss!",
             18, 27, 12, true, bossCleared ? rgb(56, 255, 106) : rgb(255, 255, 85), TextAlign::Left);

  // Top-right Minimap
  const int mmScale = 6;
  int mmW = static_cast<int>(lvl.map[0].size()) * mmScale;
  int mmH = static_cast<int>(lvl.map.size()) * mmScale;
  int mmX = 800 - mmW - 12;
  int mmY = 10;
  r.fillRect(static_cast<float>(mmX - 3), static_cast<float>(mmY - 3), static_cast<float>(mmW + 6), static_cast<float>(mmH + 6), rgb(0, 0, 0, 204));
  r.strokeRect(static_cast<float>(mmX - 3), static_cast<float>(mmY - 3), static_cast<float>(mmW + 6), static_cast<float>(mmH + 6), rgb(255, 255, 255), 1.5f);
  for (int ty = 0; ty < static_cast<int>(lvl.map.size()); ++ty) {
    for (int tx = 0; tx < static_cast<int>(lvl.map[static_cast<size_t>(ty)].size()); ++tx) {
      char ch = lvl.map[static_cast<size_t>(ty)][static_cast<size_t>(tx)];
      Color mc = rgb(22, 22, 34);
      if (ch == '#') mc = pal.wallTop;
      else if (ch == '~') mc = pal.liquid;
      else if (ch == 'P') mc = pal.pillar;
      r.fillRect(static_cast<float>(mmX + tx * mmScale), static_cast<float>(mmY + ty * mmScale), mmScale, mmScale, mc);
    }
  }
  r.fillRect(static_cast<float>(mmX + lvl.saveX * mmScale + 1), static_cast<float>(mmY + lvl.saveY * mmScale + 1), 4, 4, rgb(255, 255, 85));
  for (const auto& c : lvl.chests) {
    if (openedChests_.count(c.id)) continue;
    r.fillRect(static_cast<float>(mmX + c.x * mmScale + 1), static_cast<float>(mmY + c.y * mmScale + 1), 4, 4, rgb(255, 153, 0));
  }
  r.fillRect(static_cast<float>(mmX + lvl.portal.x * mmScale + 1), static_cast<float>(mmY + lvl.portal.y * mmScale + 1), 4, 4, portalOpen ? rgb(56, 255, 106) : rgb(56, 232, 255));
  for (const auto& e : enemyEntities_) {
    float ex = (e.wx / TILE_SIZE) * mmScale;
    float ey = (e.wy / TILE_SIZE) * mmScale;
    float sz = e.def.isBoss ? 5.0f : 4.0f;
    r.fillRect(mmX + ex - 2, mmY + ey - 2, sz, sz, e.def.isBoss ? rgb(217, 70, 239) : rgb(255, 34, 51));
  }
  r.fillRect(mmX + (px_ / TILE_SIZE) * mmScale - 2, mmY + (py_ / TILE_SIZE) * mmScale - 2, 5, 5, rgb(255, 255, 255));

  if (toast_.active) {
    int tw = r.measureTextWidth(toast_.text, 14, true) + 24;
    r.fillRect(400 - tw * 0.5f, 46, static_cast<float>(tw), 28, rgb(0, 0, 0, 230));
    r.strokeRect(400 - tw * 0.5f, 46, static_cast<float>(tw), 28, toast_.color, 2.0f);
    r.drawText(toast_.text, 400, 65, 14, true, toast_.color, TextAlign::Center);
  }
}

void Game::renderDialogue(Renderer& r) {
  r.fillRect(45, 360, 710, 148, rgb(0, 0, 0));
  r.strokeRect(45, 360, 710, 148, rgb(255, 255, 255), 4.0f);

  std::string full = (dialogueIdx_ < dialogueLines_.size()) ? dialogueLines_[dialogueIdx_] : "";
  std::string shown = full.substr(0, dialogueChar_);
  r.drawWrappedText(shown, 74, 402, 650, 30, 21, false, rgb(255, 255, 255));
  if (dialogueChar_ >= full.size()) {
    r.drawText("[E / Enter] Continue", 736, 492, 13, false, rgb(255, 255, 85), TextAlign::Right);
  }
}

void Game::renderMenu(Renderer& r) {
  r.fillRect(0, 0, 800, 600, rgb(0, 0, 0, 184));
  r.fillRect(40, 48, 250, 430, rgb(0, 0, 0));
  r.strokeRect(40, 48, 250, 430, rgb(255, 255, 255), 4.0f);
  r.drawText("* " + player_.name, 62, 86, 20, true, rgb(255, 255, 85), TextAlign::Left);

  int nextXp = xpForNextLevel(player_.lv);
  const auto* wpn = findItem(player_.weapon);
  const auto* arm = findItem(player_.armor);
  std::vector<std::string> lines = {
      "LV:    " + std::to_string(player_.lv),
      "HP:    " + std::to_string(player_.hp) + " / " + std::to_string(player_.maxHp),
      "EXP:   " + std::to_string(player_.xp),
      "NEXT:  " + std::to_string(nextXp - player_.xp),
      "ATK:   " + std::to_string(player_.getTotalAtk()),
      "DEF:   " + std::to_string(player_.getTotalDef()),
      "GOLD:  " + std::to_string(player_.gold) + " G",
      "",
      "WEAPON:",
      " " + (wpn ? wpn->name : "Worn Stick"),
      "ARMOR:",
      " " + (arm ? arm->name : "Faded Bandage"),
      "",
      "DEFEATED: " + std::to_string(player_.kills),
      "SPARED:   " + std::to_string(player_.spares)
  };
  for (size_t i = 0; i < lines.size(); ++i) {
    const auto& l = lines[i];
    Color c = rgb(255, 255, 255);
    if (l.rfind("GOLD", 0) == 0) c = rgb(255, 215, 0);
    else if (!l.empty() && l[0] == ' ') c = rgb(56, 232, 255);
    r.drawText(l, 62, 122.0f + i * 22.0f, 16, false, c, TextAlign::Left);
  }

  r.fillRect(310, 48, 450, 430, rgb(0, 0, 0));
  r.strokeRect(310, 48, 450, 430, rgb(255, 255, 255), 4.0f);

  const char* tabs[4] = {"ITEMS", "GEAR", "SNACKS", "WEAPONS"};
  for (int i = 0; i < 4; ++i) {
    float tx = 326.0f + i * 108.0f;
    Color tc = (menuTab_ == i) ? rgb(255, 255, 85) : rgb(136, 136, 136);
    std::string lbl = (menuTab_ == i) ? ("[" + std::string(tabs[i]) + "]") : (" " + std::string(tabs[i]));
    r.drawText(lbl, tx, 82, 14, true, tc, TextAlign::Left);
  }
  r.drawLine(314, 96, 756, 96, rgb(68, 68, 68), 2.0f);

  auto list = getMenuList();
  if (list.empty()) {
    r.drawText("* Nothing in this pocket.", 342, 142, 16, false, rgb(136, 136, 136), TextAlign::Left);
  } else {
    int limit = std::min(8, static_cast<int>(list.size()));
    for (int i = 0; i < limit; ++i) {
      const auto& entry = list[static_cast<size_t>(i)];
      float y = 136.0f + i * 36.0f;
      bool sel = (i == menuIdx_);
      std::string label = entry.item->name;
      if (menuTab_ == 0) {
        label += " (+" + (entry.item->heal == 999 ? std::string("FULL") : std::to_string(entry.item->heal)) + " HP)";
      } else if (menuTab_ == 1) {
        if (entry.item->type == ItemType::Weapon) {
          label += " (+" + std::to_string(entry.item->atk) + " ATK, " + std::to_string(entry.item->hits) + "-HIT)";
        } else {
          label += " (+" + std::to_string(entry.item->def) + " DEF)";
        }
      } else if (menuTab_ == 2) {
        label += " - " + std::to_string(entry.price) + "G";
      } else {
        bool owned = (player_.weapon == entry.id) ||
                     (std::find(player_.inventory.begin(), player_.inventory.end(), entry.id) != player_.inventory.end());
        label += owned ? " [OWNED]" : (" (+" + std::to_string(entry.item->atk) + " ATK, " + std::to_string(entry.item->hits) + "-HIT) - " + std::to_string(entry.price) + "G");
      }
      r.drawText(label, 366, y, 16, false, sel ? rgb(255, 255, 85) : rgb(255, 255, 255), TextAlign::Left);
      if (sel) sprites::drawHeart(r, 342, y - 6, 13, "red", 255);
    }

    if (menuIdx_ >= 0 && menuIdx_ < static_cast<int>(list.size()) && list[static_cast<size_t>(menuIdx_)].item) {
      r.drawWrappedText(list[static_cast<size_t>(menuIdx_)].item->desc, 330, 420, 410, 17, 13, false, rgb(170, 170, 170));
    }
  }

  if (!menuNotice_.empty()) {
    r.drawText("* " + menuNotice_, 330, 464, 15, true, rgb(56, 255, 106), TextAlign::Left);
  }
  r.drawText("[A/D] Switch Tab   [W/S] Select   [E] Confirm   [X/C] Close", 400, 504, 13, false, rgb(204, 204, 204), TextAlign::Center);
}

void Game::renderHelp(Renderer& r) {
  r.fillRect(0, 0, 800, 600, rgb(0, 0, 0, 215));
  r.fillRect(70, 50, 660, 500, rgb(0, 0, 0));
  r.strokeRect(70, 50, 660, 500, rgb(255, 255, 255), 4.0f);

  r.drawText("* HOW TO PLAY UNDERFALL", 100, 92, 22, true, rgb(255, 255, 0), TextAlign::Left);
  r.drawWrappedText(
      "WASD / Arrow Keys: Walk in overworld, navigate menus, dodge bullets.\n"
      "E / Enter / Space: Interact with NPCs, chests, SAVE stars, confirm & time FIGHT.\n"
      "F: Swing weapon in overworld! Hitting an enemy grants a First-Strike hit.\n"
      "Q: Quickly cycle weapons in your inventory (even during battle!).\n"
      "X / Shift: Cancel/Back, fast-forward dialogue, or hold to slow SOUL dodging.\n"
      "C / Tab: Open Stats, Gear, Items, and Shops in the overworld.\n"
      "M: Toggle audio mute.   H / F1: Toggle this Help screen.",
      100, 132, 600, 24, 14, false, rgb(255, 255, 255));

  r.drawText("SOUL & BULLET RULES:", 100, 340, 16, true, rgb(255, 255, 85), TextAlign::Left);
  r.drawText("RED SOUL: Free 8-way WASD movement.", 114, 368, 14, true, rgb(255, 34, 51), TextAlign::Left);
  r.drawText("BLUE SOUL: Gravity applies! Press W / Up to jump.", 114, 392, 14, true, rgb(59, 130, 246), TextAlign::Left);
  r.drawText("CYAN / BLUE BULLETS: Stand completely STILL to pass safely!", 114, 416, 14, true, rgb(56, 232, 255), TextAlign::Left);
  r.drawText("ORANGE BULLETS: Keep MOVING to pass safely!", 114, 440, 14, true, rgb(255, 153, 0), TextAlign::Left);
  r.drawText("GREEN BULLETS: Touch to heal +3 HP!", 114, 464, 14, true, rgb(56, 255, 106), TextAlign::Left);

  r.drawText("Press [E / Enter / H / Esc] to close", 400, 524, 15, true, rgb(255, 255, 85), TextAlign::Center);
}

void Game::renderTitle(Renderer& r) {
  r.clear(rgb(0, 0, 0));
  for (int i = 0; i < 36; ++i) {
    float sx = static_cast<float>((i * 197) % 780 + 10);
    float sy = static_cast<float>((i * 113) % 580 + 10);
    uint8_t a = static_cast<uint8_t>((0.25f + 0.5f * std::abs(std::sin(time_ * 1.5f + i))) * 255.0f);
    r.fillRect(sx, sy, 2, 2, rgb(255, 255, 255, a));
  }

  r.drawText("UNDERFALL", 400, 155, 62, true, rgb(255, 255, 255), TextAlign::Center);
  r.drawText("AN UNDERTALE-INSPIRED BULLET-HELL RPG (C++ WIN32 EDITION)", 400, 195, 16, true, rgb(255, 255, 85), TextAlign::Center);
  sprites::drawHeart(r, 400, 260 + std::sin(time_ * 3.0f) * 5.0f, 28, "red", 255);

  r.drawText("NEW JOURNEY", 400, 355, 24, true, titleIdx_ == 0 ? rgb(255, 255, 85) : rgb(255, 255, 255), TextAlign::Center);
  if (titleIdx_ == 0) sprites::drawHeart(r, 290, 347, 15, "red", 255);

  if (hasSave_) {
    r.drawText("CONTINUE SAVED FILE", 400, 405, 24, true, titleIdx_ == 1 ? rgb(255, 255, 85) : rgb(255, 255, 255), TextAlign::Center);
    if (titleIdx_ == 1) sprites::drawHeart(r, 240, 397, 15, "red", 255);
  }

  r.drawText("Move with [WASD]   |   Confirm / Interact with [E / Enter / Space]", 400, 495, 15, false, rgb(170, 170, 170), TextAlign::Center);
  r.drawText("3 Levels  -  6 Monsters  -  3 Boss Guardians  -  EXP & Level-Ups", 400, 526, 15, false, rgb(56, 232, 255), TextAlign::Center);
}

void Game::renderLevelUp(Renderer& r) {
  r.fillRect(0, 0, 800, 600, rgb(0, 0, 0, 209));
  r.fillRect(150, 150, 500, 290, rgb(0, 0, 0));
  r.strokeRect(150, 150, 500, 290, rgb(255, 255, 85), 5.0f);

  r.drawText("LEVEL UP!", 400, 210, 36, true, rgb(255, 255, 85), TextAlign::Center);
  r.drawText("Your LOVE / Level rose to LV " + std::to_string(levelUpInfo_.lv) + "!", 400, 258, 22, true, rgb(255, 255, 255), TextAlign::Center);
  r.drawText("MAX HP: " + std::to_string(player_.maxHp) + "   (Full Heal!)", 400, 305, 18, false, rgb(56, 255, 106), TextAlign::Center);
  r.drawText("ATK: " + std::to_string(levelUpInfo_.atk) + "   |   DEF: " + std::to_string(levelUpInfo_.def), 400, 338, 18, false, rgb(255, 153, 0), TextAlign::Center);
  r.drawText("Press [E / Enter / Space] to continue", 400, 405, 15, false, rgb(255, 255, 85), TextAlign::Center);
}

void Game::renderGameOver(Renderer& r) {
  r.clear(rgb(0, 0, 0));
  r.drawText("GAME OVER", 400, 180, 56, true, rgb(255, 34, 51), TextAlign::Center);
  r.drawText("* You cannot give up just yet...", 400, 260, 20, false, rgb(255, 255, 255), TextAlign::Center);
  r.drawText("* " + player_.name + "! Stay determined!", 400, 295, 20, false, rgb(255, 255, 85), TextAlign::Center);

  r.drawText("RETRY", 320, 410, 22, true, gameOverIdx_ == 0 ? rgb(255, 255, 85) : rgb(255, 255, 255), TextAlign::Center);
  if (gameOverIdx_ == 0) sprites::drawHeart(r, 265, 402, 15, "red", 255);

  r.drawText("TITLE", 480, 410, 22, true, gameOverIdx_ == 1 ? rgb(255, 255, 85) : rgb(255, 255, 255), TextAlign::Center);
  if (gameOverIdx_ == 1) sprites::drawHeart(r, 425, 402, 15, "red", 255);
}

void Game::renderVictory(Renderer& r) {
  r.clear(rgb(7, 11, 24));
  r.fillGradientVertical(0, 240, 800, 360, rgb(255, 200, 90, 64), rgb(255, 130, 50, 14));
  r.drawText("THE SURFACE AWAITS!", 400, 120, 44, true, rgb(255, 255, 85), TextAlign::Center);

  std::string route = "BALANCED TRAVELER (NEUTRAL)";
  if (player_.kills == 0) route = "TRUE MERCY (PACIFIST)";
  else if (player_.spares == 0) route = "IRON CONQUEROR (NO MERCY)";
  r.drawText("ENDING: " + route, 400, 180, 20, true, rgb(56, 255, 106), TextAlign::Center);

  r.drawText("Final Level: LV " + std::to_string(player_.lv) + "   |   Gold: " + std::to_string(player_.gold) + "G", 400, 245, 18, false, rgb(255, 255, 255), TextAlign::Center);
  r.drawText("Monsters Defeated: " + std::to_string(player_.kills) + "   |   Monsters Spared: " + std::to_string(player_.spares), 400, 280, 18, false, rgb(255, 255, 255), TextAlign::Center);
  r.drawText("ATK: " + std::to_string(player_.getTotalAtk()) + "   |   DEF: " + std::to_string(player_.getTotalDef()), 400, 315, 18, false, rgb(255, 255, 255), TextAlign::Center);

  sprites::drawHeart(r, 400, 390 + std::sin(time_ * 3.0f) * 5.0f, 26, "red", 255);
  r.drawText("Press [E / Enter / Space] to Return to Title", 400, 490, 18, true, rgb(255, 255, 85), TextAlign::Center);
}

void Game::render() {
  if (state_ == State::Title) {
    renderTitle(renderer_);
  } else if (state_ == State::Overworld || state_ == State::Dialogue || state_ == State::Menu || state_ == State::LevelUp) {
    renderOverworld(renderer_);
    if (state_ == State::Dialogue) renderDialogue(renderer_);
    if (state_ == State::Menu) renderMenu(renderer_);
    if (state_ == State::LevelUp) renderLevelUp(renderer_);
  } else if (state_ == State::Help) {
    if (stateBeforeHelp_ == State::Title) renderTitle(renderer_);
    else renderOverworld(renderer_);
    renderHelp(renderer_);
  } else if (state_ == State::EncounterFlash) {
    renderOverworld(renderer_);
    if (static_cast<int>(std::floor(flashTimer_ * 24.0f)) % 2 == 0) {
      renderer_.fillRect(0, 0, 800, 600, rgb(255, 255, 255, 72));
    }
    sprites::drawHeart(renderer_, 400, 300, 24, "red", 255);
  } else if (state_ == State::Battle && battle_) {
    battle_->render(renderer_);
  } else if (state_ == State::GameOver) {
    renderGameOver(renderer_);
  } else if (state_ == State::Victory) {
    renderVictory(renderer_);
  }
}

void Game::present(HDC dc, int dstW, int dstH) {
  renderer_.present(dc, dstW, dstH);
}

} // namespace underfall
