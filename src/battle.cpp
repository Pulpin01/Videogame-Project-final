#include "battle.hpp"
#include "sprites.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace underfall {

namespace {
float rand01() {
  return static_cast<float>(std::rand()) / static_cast<float>(RAND_MAX);
}
constexpr float PI = 3.1415926535f;
} // namespace

BattleSystem::BattleSystem(PlayerState& player, AudioSystem& audio, const EnemyDef& enemyDef,
                           const std::string& overworldId, std::function<void(const BattleOutcome&)> onComplete,
                           bool firstStrike)
    : player_(player),
      audio_(audio),
      def_(enemyDef),
      overworldEnemyId_(overworldId),
      onComplete_(std::move(onComplete)) {
  int startHp = enemyDef.maxHp;
  std::string introText = enemyDef.intro;
  if (firstStrike) {
    int bonus = std::max(4, static_cast<int>(std::floor(player_.getTotalAtk() * 0.55f)));
    startHp = std::max(1, enemyDef.maxHp - bonus);
    const auto* w = findItem(player_.weapon);
    std::string wName = w ? w->name : "Worn Stick";
    introText = "* FIRST STRIKE with " + wName + "! " + enemyDef.name + " took " + std::to_string(bonus) + " ambush damage!";
    enemyHurtTimer_ = 0.35f;
  }

  enemyHp_ = startHp;
  enemyMaxHp_ = enemyDef.maxHp;
  enemyAtk_ = enemyDef.atk;
  enemyDef_ = enemyDef.def;
  fullText_ = introText;
}

bool BattleSystem::isSpareable() const {
  return enemyMercy_ >= def_.spareThreshold || (enemyHp_ <= enemyMaxHp_ * 0.25f && !def_.isBoss);
}

void BattleSystem::setBox(float x, float y, float w, float h) {
  targetBox_ = {x, y, w, h};
}

void BattleSystem::showText(const std::string& text, std::function<void()> nextFn) {
  state_ = State::Text;
  fullText_ = text;
  charCount_ = 0;
  textTimer_ = 0.0f;
  afterText_ = std::move(nextFn);
  setBox(60, 260, 680, 170);
}

void BattleSystem::returnToMain() {
  state_ = State::Main;
  setBox(60, 260, 680, 170);
  if (isSpareable()) {
    fullText_ = "* " + def_.name + " doesn't seem eager to fight anymore.";
  } else if (!def_.flavor.empty()) {
    fullText_ = def_.flavor[static_cast<size_t>(std::rand()) % def_.flavor.size()];
  }
  charCount_ = 0;
  textTimer_ = 0.0f;
}

void BattleSystem::handleKeyDown(int vk) {
  bool confirm = (vk == 'E' || vk == VK_RETURN || vk == VK_SPACE);
  bool cancel = (vk == 'X' || vk == VK_SHIFT || vk == VK_BACK);
  bool left = (vk == 'A' || vk == VK_LEFT);
  bool right = (vk == 'D' || vk == VK_RIGHT);
  bool up = (vk == 'W' || vk == VK_UP);
  bool down = (vk == 'S' || vk == VK_DOWN);

  if (vk == 'Q' && (state_ == State::Main || state_ == State::Act || state_ == State::Item || state_ == State::Mercy)) {
    if (player_.cycleWeapon()) {
      audio_.sfxSelect();
      const auto* w = findItem(player_.weapon);
      if (state_ == State::Main && w) {
        fullText_ = "* Equipped " + w->name + "! (+" + std::to_string(w->atk) + " ATK, " + std::to_string(w->hits) + "-hit " + w->slashStyle + ")";
        charCount_ = 0;
        textTimer_ = 0.0f;
      }
    } else {
      audio_.sfxCancel();
    }
    return;
  }

  if (state_ == State::Main) {
    if (left) {
      mainIdx_ = (mainIdx_ + 3) % 4;
      audio_.sfxMove();
    } else if (right) {
      mainIdx_ = (mainIdx_ + 1) % 4;
      audio_.sfxMove();
    } else if (confirm) {
      audio_.sfxSelect();
      activateMainOption();
    }
  } else if (state_ == State::Act) {
    int count = static_cast<int>(def_.acts.size());
    if (count == 0) return;
    if (up || left) {
      subIdx_ = (subIdx_ + count - 1) % count;
      audio_.sfxMove();
    } else if (down || right) {
      subIdx_ = (subIdx_ + 1) % count;
      audio_.sfxMove();
    } else if (cancel) {
      audio_.sfxCancel();
      returnToMain();
    } else if (confirm) {
      audio_.sfxSelect();
      executeAct(def_.acts[static_cast<size_t>(subIdx_)]);
    }
  } else if (state_ == State::Item) {
    auto heals = getUsableItems();
    if (cancel) {
      audio_.sfxCancel();
      returnToMain();
      return;
    }
    if (heals.empty()) return;
    int count = static_cast<int>(heals.size());
    if (up) {
      subIdx_ = (subIdx_ + count - 1) % count;
      audio_.sfxMove();
    } else if (down) {
      subIdx_ = (subIdx_ + 1) % count;
      audio_.sfxMove();
    } else if (confirm) {
      audio_.sfxSelect();
      useBattleItem(heals[static_cast<size_t>(subIdx_)]);
    }
  } else if (state_ == State::Mercy) {
    int options = def_.isBoss ? 1 : 2;
    if (up || down) {
      subIdx_ = (subIdx_ + 1) % options;
      audio_.sfxMove();
    } else if (cancel) {
      audio_.sfxCancel();
      returnToMain();
    } else if (confirm) {
      audio_.sfxSelect();
      executeMercy(subIdx_);
    }
  } else if (state_ == State::FightTarget) {
    if (confirm) {
      lockFightStrike();
    }
  } else if (state_ == State::Text) {
    if (cancel && charCount_ < fullText_.size()) {
      charCount_ = fullText_.size();
    } else if (confirm) {
      if (charCount_ < fullText_.size()) {
        charCount_ = fullText_.size();
      } else if (afterText_) {
        audio_.sfxSelect();
        auto fn = std::move(afterText_);
        afterText_ = nullptr;
        fn();
      }
    }
  } else if (state_ == State::EnemySpeech) {
    if (confirm) {
      beginDodgePhase();
    }
  } else if (state_ == State::Dodge && soulMode_ == "blue") {
    if ((vk == 'W' || vk == VK_UP) && soulGrounded_) {
      soulVy_ = -360.0f;
      soulGrounded_ = false;
      audio_.sfxJump();
    }
  }
}

void BattleSystem::handleKeyUp(int vk) {
  if (state_ == State::Dodge && soulMode_ == "blue") {
    if ((vk == 'W' || vk == VK_UP) && soulVy_ < -140.0f) {
      soulVy_ *= 0.52f;
    }
  }
}

void BattleSystem::handleClick(float cx, float cy) {
  if (state_ == State::Main || state_ == State::Act || state_ == State::Item || state_ == State::Mercy) {
    float btnW = 148.0f, gap = 22.0f, startX = 68.0f, btnY = 505.0f, btnH = 48.0f;
    for (int i = 0; i < 4; ++i) {
      float bx = startX + i * (btnW + gap);
      if (cx >= bx && cx <= bx + btnW && cy >= btnY && cy <= btnY + btnH) {
        mainIdx_ = i;
        audio_.sfxSelect();
        activateMainOption();
        return;
      }
    }
  }

  if (state_ == State::Act) {
    for (int i = 0; i < static_cast<int>(def_.acts.size()); ++i) {
      int col = i % 2;
      int row = i / 2;
      float ax = box_.x + 30.0f + col * 310.0f;
      float ay = box_.y + 26.0f + row * 48.0f;
      if (cx >= ax && cx <= ax + 290.0f && cy >= ay && cy <= ay + 38.0f) {
        subIdx_ = i;
        audio_.sfxSelect();
        executeAct(def_.acts[static_cast<size_t>(i)]);
        return;
      }
    }
  } else if (state_ == State::Item) {
    auto heals = getUsableItems();
    int limit = std::min(4, static_cast<int>(heals.size()));
    for (int i = 0; i < limit; ++i) {
      float iy = box_.y + 22.0f + i * 32.0f;
      if (cx >= box_.x + 20.0f && cx <= box_.x + box_.w - 20.0f && cy >= iy && cy <= iy + 28.0f) {
        subIdx_ = i;
        audio_.sfxSelect();
        useBattleItem(heals[static_cast<size_t>(i)]);
        return;
      }
    }
  } else if (state_ == State::Mercy) {
    int options = def_.isBoss ? 1 : 2;
    for (int i = 0; i < options; ++i) {
      float my = box_.y + 30.0f + i * 48.0f;
      if (cx >= box_.x + 20.0f && cx <= box_.x + 320.0f && cy >= my && cy <= my + 38.0f) {
        subIdx_ = i;
        audio_.sfxSelect();
        executeMercy(i);
        return;
      }
    }
  } else if (state_ == State::FightTarget) {
    lockFightStrike();
  } else if (state_ == State::Text) {
    if (charCount_ < fullText_.size()) {
      charCount_ = fullText_.size();
    } else if (afterText_) {
      audio_.sfxSelect();
      auto fn = std::move(afterText_);
      afterText_ = nullptr;
      fn();
    }
  } else if (state_ == State::EnemySpeech) {
    beginDodgePhase();
  }
}

void BattleSystem::activateMainOption() {
  subIdx_ = 0;
  if (mainIdx_ == 0) {
    state_ = State::FightTarget;
    const auto* w = findItem(player_.weapon);
    int hits = w ? w->hits : 1;
    float spd = w ? w->barSpeed : 440.0f;
    fightBars_.clear();
    for (int i = 0; i < hits; ++i) {
      fightBars_.push_back({95.0f - i * 115.0f, spd, false, 0.0f, false});
    }
  } else if (mainIdx_ == 1) {
    state_ = State::Act;
  } else if (mainIdx_ == 2) {
    state_ = State::Item;
  } else if (mainIdx_ == 3) {
    state_ = State::Mercy;
  }
}

std::vector<std::string> BattleSystem::getUsableItems() const {
  std::vector<std::string> out;
  for (const auto& id : player_.inventory) {
    const auto* it = findItem(id);
    if (it && it->type == ItemType::Heal) out.push_back(id);
  }
  return out;
}

void BattleSystem::lockFightStrike() {
  for (auto& bar : fightBars_) {
    if (!bar.locked && bar.x >= 95.0f) {
      float dist = std::abs(bar.x - 400.0f);
      bar.accuracy = std::max(0.0f, 1.0f - dist / 265.0f);
      bar.locked = true;
      audio_.sfxSlash();
      break;
    }
  }
  bool allLocked = std::all_of(fightBars_.begin(), fightBars_.end(), [](const FightBar& b) { return b.locked; });
  if (allLocked) {
    resolveFightBars();
  }
}

void BattleSystem::resolveFightBars() {
  const auto* w = findItem(player_.weapon);
  activeSlashStyle_ = w ? w->slashStyle : "slash";
  activeSlashColor_ = w ? w->color : rgb(255, 34, 51);

  int validCount = 0;
  float sumAcc = 0.0f;
  for (const auto& b : fightBars_) {
    if (!b.missed && b.accuracy > 0.0f) {
      validCount++;
      sumAcc += b.accuracy;
    }
  }

  if (validCount == 0) {
    lastDamage_ = 0;
    floatingText_ = {true, "MISS", 400.0f, 120.0f, -25.0f, rgb(187, 187, 187)};
    state_ = State::FightAnim;
    fightAnimTimer_ = 0.55f;
    hitSfxTimer_ = -1.0f;
    return;
  }

  float totalBars = static_cast<float>(fightBars_.size());
  float avgAcc = sumAcc / totalBars;
  float hitRatio = static_cast<float>(validCount) / totalBars;
  int totalAtk = player_.getTotalAtk();
  float raw = static_cast<float>(std::max(3, totalAtk - static_cast<int>(std::floor(enemyDef_ * 0.45f))));
  int dmg = std::max(2, static_cast<int>(std::round(raw * (0.55f + avgAcc * 1.35f) * (0.65f + 0.35f * hitRatio))));

  if (w && w->bonusMercy > 0) {
    enemyMercy_ = std::min(100, enemyMercy_ + w->bonusMercy);
  }

  lastDamage_ = dmg;
  state_ = State::FightAnim;
  fightAnimTimer_ = 0.72f;
  enemyHurtTimer_ = 0.45f;
  enemyHp_ = std::max(0, enemyHp_ - dmg);
  bool isCrit = (avgAcc > 0.86f && hitRatio == 1.0f);
  floatingText_ = {
      true,
      isCrit ? (std::to_string(dmg) + "!") : std::to_string(dmg),
      400.0f, 120.0f, -35.0f,
      isCrit ? rgb(255, 255, 0) : activeSlashColor_};
  hitSfxTimer_ = 0.15f;
}

void BattleSystem::executeAct(const ActOption& act) {
  if (act.mercyGain > 0) {
    enemyMercy_ = std::min(100, enemyMercy_ + act.mercyGain);
  }
  if (act.atkDrop > 0) {
    enemyAtk_ = std::max(4, enemyAtk_ - act.atkDrop);
  }
  std::string msg = act.text;
  if (isSpareable() && act.mercyGain > 0) {
    msg += "\n* (" + def_.name + "'s name turned YELLOW! Use MERCY -> Spare!)";
  }
  showText(msg, [this]() { startEnemySpeech(); });
}

void BattleSystem::useBattleItem(const std::string& itemId) {
  const auto* item = findItem(itemId);
  if (!item) return;
  auto it = std::find(player_.inventory.begin(), player_.inventory.end(), itemId);
  if (it != player_.inventory.end()) player_.inventory.erase(it);

  int before = player_.hp;
  player_.hp = std::min(player_.maxHp, player_.hp + item->heal);
  int healed = player_.hp - before;
  if (item->speedBoost > 0) {
    soulSpeedBoost_ = static_cast<float>(item->speedBoost);
  }
  audio_.sfxHeal();
  std::string extra = item->speedBoost > 0 ? "\n* Your SOUL feels faster!" : "";
  std::string healLabel = (player_.hp >= player_.maxHp)
                              ? "Your HP was maxed out!"
                              : ("You recovered " + std::to_string(healed) + " HP!");
  showText("* You ate the " + item->name + ".\n* " + healLabel + extra, [this]() { startEnemySpeech(); });
}

void BattleSystem::executeMercy(int idx) {
  if (idx == 0) {
    if (isSpareable()) {
      audio_.sfxSpare();
      pendingOutcome_ = {"win_spare", def_.xpSpare, def_.gold, overworldEnemyId_, def_.isBoss};
      showText(
          "* YOU WON (MERCY)!\n* You earned " + std::to_string(def_.xpSpare) + " EXP and " + std::to_string(def_.gold) + " GOLD!",
          [this]() {
            state_ = State::End;
            onComplete_(pendingOutcome_);
          });
    } else {
      showText("* " + def_.name + " isn't ready to be spared yet.\n* Try ACTing first!", [this]() { startEnemySpeech(); });
    }
  } else {
    if (rand01() < 0.78f) {
      pendingOutcome_ = {"flee", 0, 0, "", false};
      showText("* Escaped safely... You gained 0 EXP.", [this]() {
        state_ = State::End;
        onComplete_(pendingOutcome_);
      });
    } else {
      showText("* Couldn't get away!", [this]() { startEnemySpeech(); });
    }
  }
}

void BattleSystem::startEnemySpeech() {
  if (!def_.speech.empty()) {
    speechText_ = def_.speech[static_cast<size_t>(enemyTurnCount_) % def_.speech.size()];
  }
  state_ = State::EnemySpeech;
  speechTimer_ = 1.35f;
  if (!def_.patterns.empty()) {
    patternName_ = def_.patterns[static_cast<size_t>(enemyTurnCount_) % def_.patterns.size()];
  }
  enemyTurnCount_++;

  if (patternName_ == "cryo_blue_soul_lances" || patternName_ == "malakor_blue_jump") {
    setBox(220, 245, 360, 190);
  } else {
    setBox(270, 240, 260, 195);
  }
}

void BattleSystem::beginDodgePhase() {
  state_ = State::Dodge;
  bullets_.clear();
  patternClock_ = 0.0f;
  dodgeTimer_ = 0.0f;
  dodgeDuration_ = def_.isBoss ? 7.6f : 6.0f;

  bool isBlueSoul = (patternName_ == "cryo_blue_soul_lances" || patternName_ == "malakor_blue_jump");
  soulMode_ = isBlueSoul ? "blue" : "red";
  soulX_ = targetBox_.x + targetBox_.w / 2.0f;
  soulY_ = isBlueSoul ? (targetBox_.y + targetBox_.h - 20.0f) : (targetBox_.y + targetBox_.h / 2.0f);
  soulVx_ = 0.0f;
  soulVy_ = 0.0f;
  soulGrounded_ = isBlueSoul;
}

void BattleSystem::spawnBullet(const Bullet& b) {
  bullets_.push_back(b);
}

void BattleSystem::stepPattern(float dt) {
  float bx = box_.x, by = box_.y, bw = box_.w, bh = box_.h;
  float prev = patternClock_;
  patternClock_ += dt;
  auto tick = [prev, this](float interval) {
    return std::floor(patternClock_ / interval) > std::floor(prev / interval);
  };

  if (patternName_ == "rain_sparks") {
    if (tick(0.24f)) {
      Bullet b;
      b.x = bx + 16 + rand01() * (bw - 32);
      b.y = by - 14;
      b.vx = (rand01() - 0.5f) * 50.0f;
      b.vy = 165.0f + rand01() * 50.0f;
      b.r = 6.0f;
      spawnBullet(b);
    }
  } else if (patternName_ == "side_drifters") {
    if (tick(0.30f)) {
      bool fromLeft = rand01() < 0.5f;
      Bullet b;
      b.x = fromLeft ? bx - 12 : bx + bw + 12;
      b.y = by + 20 + rand01() * (bh - 40);
      b.vx = fromLeft ? 155.0f : -155.0f;
      b.vy = std::sin(patternClock_ * 3.5f) * 48.0f;
      b.r = 7.0f;
      spawnBullet(b);
    }
  } else if (patternName_ == "bone_hops") {
    if (tick(0.54f)) {
      bool fromLeft = static_cast<int>(std::floor(patternClock_ / 0.54f)) % 2 == 0;
      float h = 36.0f + rand01() * 48.0f;
      Bullet b;
      b.isRect = true;
      b.x = fromLeft ? bx - 14 : bx + bw + 14;
      b.y = by + bh - h / 2.0f - 4.0f;
      b.w = 12.0f;
      b.h = h;
      b.vx = fromLeft ? 190.0f : -190.0f;
      spawnBullet(b);
    }
  } else if (patternName_ == "orbit_bones") {
    if (tick(0.36f)) {
      float angle = patternClock_ * 2.4f;
      float cx = bx + bw / 2.0f;
      float cy = by + bh / 2.0f;
      float sx = cx + std::cos(angle) * 145.0f;
      float sy = cy + std::sin(angle) * 120.0f;
      float dx = cx - sx, dy = cy - sy;
      float len = std::max(1.0f, std::hypot(dx, dy));
      Bullet b;
      b.x = sx; b.y = sy;
      b.vx = (dx / len) * 155.0f;
      b.vy = (dy / len) * 155.0f;
      b.r = 7.0f;
      spawnBullet(b);
    }
  } else if (patternName_ == "vesper_lanterns") {
    if (tick(0.29f)) {
      int lane = std::rand() % 4;
      Bullet b;
      b.x = bx + 32.0f + lane * ((bw - 64.0f) / 3.0f);
      b.y = by - 16.0f;
      b.vx = (rand01() - 0.5f) * 28.0f;
      b.vy = 178.0f;
      b.r = 8.0f;
      b.colorType = (rand01() < 0.14f) ? "green" : "white";
      spawnBullet(b);
    }
  } else if (patternName_ == "pillar_sweep") {
    if (tick(0.74f)) {
      bool fromLeft = static_cast<int>(std::floor(patternClock_ / 0.74f)) % 2 == 0;
      float gapY = by + 40.0f + rand01() * (bh - 80.0f);
      Bullet top, bot;
      top.isRect = true;
      top.x = fromLeft ? bx - 16 : bx + bw + 16;
      top.y = (by + gapY - 26.0f) / 2.0f;
      top.w = 14.0f;
      top.h = std::max(18.0f, gapY - 26.0f - by);
      top.vx = fromLeft ? 162.0f : -162.0f;
      spawnBullet(top);

      bot.isRect = true;
      bot.x = top.x;
      bot.y = (gapY + 26.0f + by + bh) / 2.0f;
      bot.w = 14.0f;
      bot.h = std::max(18.0f, by + bh - (gapY + 26.0f));
      bot.vx = top.vx;
      spawnBullet(bot);
    }
  } else if (patternName_ == "spiral_ember") {
    if (tick(0.19f)) {
      float a = patternClock_ * 3.8f;
      Bullet b;
      b.x = bx + bw / 2.0f;
      b.y = by - 25.0f;
      b.vx = std::cos(a) * 162.0f;
      b.vy = std::abs(std::sin(a)) * 135.0f + 75.0f;
      b.r = 6.0f;
      spawnBullet(b);
    }
  } else if (patternName_ == "vesper_cross") {
    if (tick(0.42f)) {
      Bullet b1, b2;
      b1.x = bx + rand01() * bw;
      b1.y = by - 10.0f;
      b1.vx = (soulX_ - (bx + bw / 2.0f)) * 0.55f;
      b1.vy = 185.0f;
      b1.r = 7.0f;
      spawnBullet(b1);

      bool fromLeft = rand01() < 0.5f;
      b2.x = fromLeft ? (bx - 10.0f) : (bx + bw + 10.0f);
      b2.y = by + rand01() * bh;
      b2.vx = fromLeft ? 175.0f : -175.0f;
      b2.r = 6.0f;
      spawnBullet(b2);
    }
  } else if (patternName_ == "blue_ice_wave") {
    if (tick(0.82f)) {
      bool isBlue = static_cast<int>(std::floor(patternClock_ / 0.82f)) % 2 == 1;
      Bullet b;
      b.isRect = true;
      b.x = bx + bw + 16.0f;
      b.y = isBlue ? (by + bh / 2.0f) : (rand01() < 0.5f ? by + bh * 0.28f : by + bh * 0.72f);
      b.w = 18.0f;
      b.h = isBlue ? (bh - 12.0f) : (bh * 0.52f);
      b.vx = -200.0f;
      b.colorType = isBlue ? "blue" : "white";
      spawnBullet(b);
    }
  } else if (patternName_ == "slime_bounce") {
    if (tick(0.38f)) {
      Bullet b;
      b.x = bx + 20.0f + rand01() * (bw - 40.0f);
      b.y = by - 10.0f;
      b.vx = (rand01() - 0.5f) * 140.0f;
      b.vy = 148.0f;
      b.r = 7.0f;
      b.bounceMode = true;
      spawnBullet(b);
    }
  } else if (patternName_ == "orange_sweep") {
    if (tick(0.74f)) {
      int idx = static_cast<int>(std::floor(patternClock_ / 0.74f));
      bool isOrange = (idx % 2 == 0);
      Bullet b;
      b.isRect = true;
      b.x = bx - 16.0f;
      b.y = by + bh / 2.0f;
      b.w = 18.0f;
      b.h = isOrange ? (bh - 10.0f) : (bh * 0.55f);
      b.vx = 200.0f;
      b.colorType = isOrange ? "orange" : "white";
      spawnBullet(b);
    }
  } else if (patternName_ == "lance_rain") {
    if (tick(0.27f)) {
      Bullet b;
      b.isRect = true;
      b.x = bx + 16.0f + rand01() * (bw - 32.0f);
      b.y = by - 20.0f;
      b.w = 8.0f;
      b.h = 24.0f;
      b.vy = 235.0f;
      b.colorType = (rand01() < 0.25f) ? "blue" : "white";
      spawnBullet(b);
    }
  } else if (patternName_ == "cryo_color_test") {
    if (tick(0.72f)) {
      int seq = static_cast<int>(std::floor(patternClock_ / 0.72f)) % 3;
      std::string cType = (seq == 0) ? "blue" : (seq == 1 ? "orange" : "white");
      bool fromLeft = (seq % 2 == 0);
      Bullet b;
      b.isRect = true;
      b.x = fromLeft ? bx - 16.0f : bx + bw + 16.0f;
      b.y = (cType == "white") ? (by + bh * 0.65f) : (by + bh / 2.0f);
      b.w = 20.0f;
      b.h = (cType == "white") ? (bh * 0.55f) : (bh - 10.0f);
      b.vx = fromLeft ? 220.0f : -220.0f;
      b.colorType = cType;
      spawnBullet(b);
    }
  } else if (patternName_ == "cryo_blue_soul_lances") {
    if (tick(0.60f)) {
      bool low = rand01() < 0.72f;
      bool fromLeft = static_cast<int>(std::floor(patternClock_ / 0.60f)) % 2 == 0;
      float h = low ? (40.0f + rand01() * 24.0f) : 45.0f;
      Bullet b;
      b.isRect = true;
      b.x = fromLeft ? bx - 16.0f : bx + bw + 16.0f;
      b.y = low ? (by + bh - h / 2.0f - 2.0f) : (by + 56.0f);
      b.w = 14.0f;
      b.h = h;
      b.vx = fromLeft ? 215.0f : -215.0f;
      b.colorType = (rand01() < 0.14f) ? "green" : "white";
      spawnBullet(b);
    }
  } else if (patternName_ == "cryo_blizzard") {
    if (tick(0.15f)) {
      Bullet b;
      b.x = bx + bw + 10.0f;
      b.y = by + 10.0f + rand01() * (bh - 20.0f);
      b.vx = -192.0f - rand01() * 60.0f;
      b.vy = 40.0f + (rand01() - 0.5f) * 48.0f;
      b.r = 6.0f;
      b.colorType = (rand01() < 0.16f) ? "blue" : "white";
      spawnBullet(b);
    }
  } else if (patternName_ == "cryo_cross_storm") {
    if (tick(0.29f)) {
      int side = std::rand() % 4;
      Bullet b;
      if (side == 0) { b.x = bx + rand01() * bw; b.y = by - 12; b.vy = 188.0f; }
      else if (side == 1) { b.x = bx + rand01() * bw; b.y = by + bh + 12; b.vy = -188.0f; }
      else if (side == 2) { b.x = bx - 12; b.y = by + rand01() * bh; b.vx = 188.0f; }
      else { b.x = bx + bw + 12; b.y = by + rand01() * bh; b.vx = -188.0f; }
      b.r = 6.0f;
      b.colorType = (rand01() < 0.2f) ? "orange" : "white";
      spawnBullet(b);
    }
  } else if (patternName_ == "ember_ring") {
    if (tick(0.66f)) {
      float cx = bx + bw / 2.0f;
      float cy = by + bh / 2.0f;
      float gapAngle = rand01() * PI * 2.0f;
      for (int i = 0; i < 11; ++i) {
        float a = (static_cast<float>(i) / 11.0f) * PI * 2.0f;
        if (std::abs(std::atan2(std::sin(a - gapAngle), std::cos(a - gapAngle))) < 0.43f) continue;
        Bullet b;
        b.x = cx + std::cos(a) * 145.0f;
        b.y = cy + std::sin(a) * 145.0f;
        b.vx = -std::cos(a) * 145.0f;
        b.vy = -std::sin(a) * 145.0f;
        b.r = 6.0f;
        spawnBullet(b);
      }
    }
  } else if (patternName_ == "wraith_crossfire") {
    if (tick(0.24f)) {
      bool fromTop = rand01() < 0.5f;
      Bullet b;
      b.x = fromTop ? (bx + 14.0f + rand01() * (bw - 28.0f)) : (rand01() < 0.5f ? bx - 10.0f : bx + bw + 10.0f);
      b.y = fromTop ? (by - 10.0f) : (by + 14.0f + rand01() * (bh - 28.0f));
      b.vx = fromTop ? 0.0f : (rand01() < 0.5f ? 188.0f : -188.0f);
      b.vy = fromTop ? 188.0f : 0.0f;
      b.r = 6.0f;
      spawnBullet(b);
    }
  } else if (patternName_ == "spear_cage") {
    if (tick(0.38f)) {
      float angle = rand01() * PI * 2.0f;
      float sx = bx + bw / 2.0f + std::cos(angle) * 165.0f;
      float sy = by + bh / 2.0f + std::sin(angle) * 145.0f;
      float dx = soulX_ - sx, dy = soulY_ - sy;
      float len = std::max(1.0f, std::hypot(dx, dy));
      Bullet b;
      b.isRect = true;
      b.x = sx; b.y = sy;
      b.w = 12.0f; b.h = 12.0f;
      b.vx = (dx / len) * 210.0f;
      b.vy = (dy / len) * 210.0f;
      b.colorType = (rand01() < 0.15f) ? "orange" : "white";
      spawnBullet(b);
    }
  } else if (patternName_ == "gold_stars") {
    if (tick(0.20f)) {
      Bullet b;
      b.x = bx + rand01() * bw;
      b.y = by - 12.0f;
      b.vx = std::sin(patternClock_ * 4.5f) * 75.0f;
      b.vy = 200.0f;
      b.r = 7.0f;
      b.colorType = (rand01() < 0.12f) ? "green" : "white";
      spawnBullet(b);
    }
  } else if (patternName_ == "malakor_stars") {
    if (tick(0.19f)) {
      float a = patternClock_ * 4.1f;
      Bullet b;
      b.x = bx + bw / 2.0f + std::cos(a) * 40.0f;
      b.y = by - 28.0f;
      b.vx = std::cos(a) * 158.0f;
      b.vy = 165.0f;
      b.r = 7.0f;
      spawnBullet(b);
    }
    if (tick(1.1f)) {
      Bullet g;
      g.x = bx + bw / 2.0f;
      g.y = by - 12.0f;
      g.vy = 125.0f;
      g.r = 8.0f;
      g.colorType = "green";
      spawnBullet(g);
    }
  } else if (patternName_ == "malakor_blue_jump") {
    if (tick(0.51f)) {
      int idx = static_cast<int>(std::floor(patternClock_ / 0.51f));
      bool fromLeft = (idx % 2 == 0);
      bool isBlue = (idx % 4 == 3);
      float h = isBlue ? (bh - 12.0f) : (44.0f + rand01() * 24.0f);
      Bullet b;
      b.isRect = true;
      b.x = fromLeft ? bx - 16.0f : bx + bw + 16.0f;
      b.y = isBlue ? (by + bh / 2.0f) : (by + bh - h / 2.0f - 2.0f);
      b.w = 16.0f;
      b.h = h;
      b.vx = fromLeft ? 230.0f : -230.0f;
      b.colorType = isBlue ? "blue" : "white";
      spawnBullet(b);
    }
  } else if (patternName_ == "malakor_color_carousel") {
    if (tick(0.65f)) {
      int idx = static_cast<int>(std::floor(patternClock_ / 0.65f));
      std::string cType = (idx % 2 == 0) ? "orange" : "blue";
      bool fromLeft = (idx % 2 == 0);
      Bullet b;
      b.isRect = true;
      b.x = fromLeft ? bx - 16.0f : bx + bw + 16.0f;
      b.y = by + bh / 2.0f;
      b.w = 20.0f;
      b.h = bh - 10.0f;
      b.vx = fromLeft ? 220.0f : -220.0f;
      b.colorType = cType;
      spawnBullet(b);
    }
    if (tick(0.31f)) {
      Bullet b;
      b.x = bx + 16.0f + rand01() * (bw - 32.0f);
      b.y = by - 10.0f;
      b.vy = 175.0f;
      b.r = 6.0f;
      spawnBullet(b);
    }
  } else if (patternName_ == "malakor_final_storm") {
    if (tick(0.17f)) {
      float cx = bx + bw / 2.0f;
      float cy = by + bh / 2.0f;
      float a = patternClock_ * 5.0f;
      Bullet b;
      b.x = cx + std::cos(a) * 165.0f;
      b.y = cy + std::sin(a) * 140.0f;
      b.vx = -std::cos(a) * 178.0f;
      b.vy = -std::sin(a) * 178.0f;
      b.r = 6.0f;
      b.colorType = (rand01() < 0.14f) ? "green" : "white";
      spawnBullet(b);
    }
  }
}

void BattleSystem::update(float dt, const InputState& input) {
  time_ += dt;

  float k = std::min(1.0f, dt * 12.0f);
  box_.x += (targetBox_.x - box_.x) * k;
  box_.y += (targetBox_.y - box_.y) * k;
  box_.w += (targetBox_.w - box_.w) * k;
  box_.h += (targetBox_.h - box_.h) * k;

  if (enemyHurtTimer_ > 0.0f) enemyHurtTimer_ -= dt;
  if (floatingText_.active) {
    floatingText_.y += floatingText_.vy * dt;
  }

  for (int i = static_cast<int>(particles_.size()) - 1; i >= 0; --i) {
    auto& p = particles_[static_cast<size_t>(i)];
    p.x += p.vx * dt;
    p.y += p.vy * dt;
    p.life -= dt;
    if (p.life <= 0.0f) particles_.erase(particles_.begin() + i);
  }

  if ((state_ == State::Text || state_ == State::Main) && charCount_ < fullText_.size()) {
    textTimer_ += dt;
    while (textTimer_ >= 0.024f && charCount_ < fullText_.size()) {
      textTimer_ -= 0.024f;
      char ch = fullText_[charCount_];
      charCount_++;
      if (ch != ' ' && ch != '\n' && charCount_ % 2 == 0) {
        audio_.sfxBlip("default");
      }
    }
  }

  if (state_ == State::FightTarget) {
    for (auto& bar : fightBars_) {
      if (bar.locked) continue;
      bar.x += bar.speed * dt;
      if (bar.x > 695.0f) {
        bar.locked = true;
        bar.missed = true;
        bar.accuracy = 0.0f;
      }
    }
    bool allLocked = std::all_of(fightBars_.begin(), fightBars_.end(), [](const FightBar& b) { return b.locked; });
    if (allLocked) {
      resolveFightBars();
    }
  } else if (state_ == State::FightAnim) {
    if (hitSfxTimer_ > 0.0f) {
      hitSfxTimer_ -= dt;
      if (hitSfxTimer_ <= 0.0f) {
        audio_.sfxHit();
      }
    }
    fightAnimTimer_ -= dt;
    if (fightAnimTimer_ <= 0.0f) {
      floatingText_.active = false;
      if (enemyHp_ <= 0) {
        audio_.sfxSpare();
        pendingOutcome_ = {"win_fight", def_.xpFight, def_.gold, overworldEnemyId_, def_.isBoss};
        showText(
            "* YOU WON!\n* You earned " + std::to_string(def_.xpFight) + " EXP and " + std::to_string(def_.gold) + " GOLD!",
            [this]() {
              state_ = State::End;
              onComplete_(pendingOutcome_);
            });
      } else {
        startEnemySpeech();
      }
    }
  } else if (state_ == State::EnemySpeech) {
    speechTimer_ -= dt;
    if (speechTimer_ <= 0.0f) {
      beginDodgePhase();
    }
  } else if (state_ == State::Dodge) {
    updateDodge(dt, input);
  }
}

void BattleSystem::updateDodge(float dt, const InputState& input) {
  dodgeTimer_ += dt;
  if (soulIframes_ > 0.0f) soulIframes_ -= dt;

  float mx = (input.right ? 1.0f : 0.0f) - (input.left ? 1.0f : 0.0f);
  float my = (input.down ? 1.0f : 0.0f) - (input.up ? 1.0f : 0.0f);

  float slow = input.slow ? 0.56f : 1.0f;
  float moveSpeed = (195.0f + soulSpeedBoost_) * slow;

  float prevX = soulX_;
  float prevY = soulY_;

  if (soulMode_ == "red") {
    if (mx != 0.0f && my != 0.0f) {
      mx *= 0.7071f;
      my *= 0.7071f;
    }
    soulX_ += mx * moveSpeed * dt;
    soulY_ += my * moveSpeed * dt;
  } else {
    soulX_ += mx * moveSpeed * dt;
    if (input.up && soulGrounded_) {
      soulVy_ = -360.0f;
      soulGrounded_ = false;
      audio_.sfxJump();
    }
    soulVy_ += 900.0f * dt;
    soulY_ += soulVy_ * dt;
  }

  float pad = 12.0f;
  float minX = box_.x + pad;
  float maxX = box_.x + box_.w - pad;
  float minY = box_.y + pad;
  float maxY = box_.y + box_.h - pad;

  soulX_ = std::max(minX, std::min(maxX, soulX_));
  if (soulY_ >= maxY) {
    soulY_ = maxY;
    soulVy_ = 0.0f;
    soulGrounded_ = true;
  } else if (soulY_ < minY) {
    soulY_ = minY;
    if (soulVy_ < 0.0f) soulVy_ = 0.0f;
  }

  float distMoved = std::hypot(soulX_ - prevX, soulY_ - prevY);
  soulMovedThisFrame_ = distMoved > 0.35f;

  stepPattern(dt);

  const float soulR = 6.5f;
  for (int i = static_cast<int>(bullets_.size()) - 1; i >= 0; --i) {
    auto& b = bullets_[static_cast<size_t>(i)];
    b.age += dt;
    b.x += b.vx * dt;
    b.y += b.vy * dt;
    if (b.bounceMode) {
      if (b.y > box_.y + box_.h - 8.0f) {
        b.y = box_.y + box_.h - 8.0f;
        b.vy = -std::abs(b.vy) * 0.92f;
      }
      if (b.x < box_.x + 8.0f || b.x > box_.x + box_.w - 8.0f) b.vx *= -1.0f;
      b.vy += 215.0f * dt;
    }

    if (b.age > b.life || b.x < 100.0f || b.x > 700.0f || b.y < 100.0f || b.y > 540.0f) {
      bullets_.erase(bullets_.begin() + i);
      continue;
    }

    bool hit = false;
    if (b.isRect) {
      float hw = b.w * 0.5f, hh = b.h * 0.5f;
      float cx = std::max(b.x - hw, std::min(soulX_, b.x + hw));
      float cy = std::max(b.y - hh, std::min(soulY_, b.y + hh));
      hit = std::hypot(soulX_ - cx, soulY_ - cy) < soulR;
    } else {
      hit = std::hypot(soulX_ - b.x, soulY_ - b.y) < (soulR + b.r - 1.0f);
    }

    if (hit) {
      if (b.colorType == "green") {
        player_.hp = std::min(player_.maxHp, player_.hp + 3);
        audio_.sfxHeal();
        bullets_.erase(bullets_.begin() + i);
        continue;
      }
      bool ruleHurt = (b.colorType == "white") ||
                      (b.colorType == "blue" && soulMovedThisFrame_) ||
                      (b.colorType == "orange" && !soulMovedThisFrame_);

      if (ruleHurt && soulIframes_ <= 0.0f) {
        int defMitigation = static_cast<int>(std::floor(player_.getTotalDef() * 0.35f));
        int dmg = std::max(1, enemyAtk_ - defMitigation);
        player_.hp = std::max(0, player_.hp - dmg);
        soulIframes_ = 0.76f;
        audio_.sfxHurt();
        for (int k = 0; k < 8; ++k) {
          particles_.push_back({soulX_, soulY_, (rand01() - 0.5f) * 180.0f, (rand01() - 0.5f) * 180.0f, 0.35f, rgb(255, 34, 51)});
        }
        if (player_.hp <= 0) {
          state_ = State::End;
          onComplete_({"gameover", 0, 0, "", false});
          return;
        }
      }
    }
  }

  if (dodgeTimer_ >= dodgeDuration_) {
    bullets_.clear();
    soulMode_ = "red";
    returnToMain();
  }
}

void BattleSystem::render(Renderer& r) {
  r.clear(rgb(0, 0, 0));

  Color gridCol = def_.isBoss ? rgb(37, 20, 43) : rgb(21, 38, 26);
  for (int gx = 40; gx <= 760; gx += 60) {
    r.drawLine(static_cast<float>(gx), 16, static_cast<float>(gx), 240, gridCol, 2.0f);
  }
  r.strokeRect(40, 16, 720, 224, gridCol, 2.0f);

  sprites::drawMonsterArt(
      r, def_.sprite, 400.0f, 135.0f, def_.isBoss ? 1.05f : 0.92f,
      time_, enemyHurtTimer_ > 0.0f, isSpareable());

  std::string upperName = def_.name;
  for (char& ch : upperName) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
  r.drawText(upperName, 400, 34, 15, true, isSpareable() ? rgb(255, 255, 85) : rgb(255, 255, 255), TextAlign::Center);

  r.fillRect(320, 42, 160, 8, rgb(51, 51, 51));
  float hpFrac = enemyMaxHp_ > 0 ? std::max(0.0f, static_cast<float>(enemyHp_) / enemyMaxHp_) : 0.0f;
  r.fillRect(320, 42, hpFrac * 160.0f, 8, rgb(56, 255, 106));

  r.fillRect(320, 52, 160, 4, rgb(34, 34, 34));
  float mercyFrac = std::min(1.0f, static_cast<float>(enemyMercy_) / std::max(1, def_.spareThreshold));
  r.fillRect(320, 52, mercyFrac * 160.0f, 4, rgb(255, 255, 68));

  if (state_ == State::EnemySpeech || (state_ == State::Dodge && dodgeTimer_ < 1.8f)) {
    r.fillRect(495, 72, 235, 68, rgb(255, 255, 255));
    r.fillPolygon({{495, 102}, {474, 114}, {495, 120}}, rgb(255, 255, 255));
    r.drawWrappedText(speechText_, 507, 94, 210, 17, 13, true, rgb(0, 0, 0));
  }

  if (state_ == State::FightAnim) {
    float p = 1.0f - std::max(0.0f, fightAnimTimer_ / 0.72f);
    if (p < 0.55f && lastDamage_ > 0) {
      float prog = std::min(1.0f, p / 0.42f);
      if (activeSlashStyle_ == "dagger") {
        r.drawLine(355, 85, 355 + 90 * prog, 85 + 90 * prog, activeSlashColor_, 5.0f);
        r.drawLine(445, 85, 445 - 90 * prog, 85 + 90 * prog, activeSlashColor_, 5.0f);
      } else if (activeSlashStyle_ == "runes") {
        r.strokeCircle(400, 130, 15 + prog * 65, activeSlashColor_, 5.0f);
        r.strokeRect(365, 95, 70, 70, activeSlashColor_, 5.0f);
      } else if (activeSlashStyle_ == "frost") {
        r.drawLine(340, 100, 340 + 120 * prog, 100 + 60 * prog, activeSlashColor_, 5.0f);
        r.drawLine(350, 160, 350 + 110 * prog, 160 - 70 * prog, activeSlashColor_, 5.0f);
      } else if (activeSlashStyle_ == "pan") {
        r.strokeCircle(400, 130, 12 + prog * 55, activeSlashColor_, 4.0f);
        r.strokeCircle(400, 130, 6 + prog * 30, activeSlashColor_, 4.0f);
      } else if (activeSlashStyle_ == "starlight") {
        r.drawLine(335, 75, 335 + 130 * prog, 75 + 110 * prog, activeSlashColor_, 5.0f);
        r.drawLine(465, 75, 465 - 130 * prog, 75 + 110 * prog, activeSlashColor_, 5.0f);
        r.drawLine(400, 60, 400, 60 + 140 * prog, activeSlashColor_, 5.0f);
      } else {
        r.drawLine(355, 85, 355 + 90 * prog, 85 + 95 * prog, activeSlashColor_, 5.0f);
      }
    }
    if (floatingText_.active) {
      r.drawText(floatingText_.text, floatingText_.x, floatingText_.y, 28, true, floatingText_.color, TextAlign::Center);
    }
  }

  // Top-left Weapon Badge
  const auto* eqWpn = findItem(player_.weapon);
  std::string wpnName = eqWpn ? eqWpn->name : "Worn Stick";
  for (char& ch : wpnName) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
  Color wpnCol = eqWpn ? eqWpn->color : rgb(255, 255, 255);
  r.fillRect(52, 26, 224, 42, rgb(0, 0, 0, 192));
  r.strokeRect(52, 26, 224, 42, wpnCol, 1.5f);
  r.drawText("WPN: " + wpnName, 62, 43, 12, true, wpnCol, TextAlign::Left);
  r.drawText("+" + std::to_string(eqWpn ? eqWpn->atk : 2) + " ATK | " + std::to_string(eqWpn ? eqWpn->hits : 1) + "-HIT | [Q] Swap",
             62, 60, 12, true, rgb(170, 170, 170), TextAlign::Left);

  // Battle Box
  r.fillRect(box_.x, box_.y, box_.w, box_.h, rgb(0, 0, 0));
  r.strokeRect(box_.x, box_.y, box_.w, box_.h, rgb(255, 255, 255), 5.0f);

  if (state_ == State::Main || state_ == State::Text) {
    std::string shown = fullText_.substr(0, charCount_);
    r.drawWrappedText(shown, box_.x + 24, box_.y + 40, box_.w - 48, 28, 20, false, rgb(255, 255, 255));
    if (state_ == State::Text && charCount_ >= fullText_.size()) {
      r.drawText("[E / Enter] Continue", box_.x + box_.w - 18, box_.y + box_.h - 14, 13, false, rgb(255, 255, 85), TextAlign::Right);
    }
  } else if (state_ == State::FightTarget) {
    r.fillRect(110, box_.y + 22, 580, 126, rgb(255, 60, 60, 64));
    r.fillRect(280, box_.y + 22, 240, 126, rgb(255, 210, 40, 90));
    r.fillRect(382, box_.y + 22, 36, 126, rgb(60, 255, 110, 115));
    r.fillRect(399, box_.y + 18, 2, 134, rgb(255, 255, 255));

    for (const auto& bar : fightBars_) {
      if (bar.x < 95.0f || bar.x > 700.0f) continue;
      Color bc = bar.locked ? (bar.missed ? rgb(102, 102, 102) : rgb(255, 255, 85)) : wpnCol;
      r.fillRect(bar.x - 5, box_.y + 16, 10, 138, bc);
      r.strokeRect(bar.x - 5, box_.y + 16, 10, 138, rgb(0, 0, 0), 2.0f);
    }
    int leftCount = 0;
    for (const auto& b : fightBars_) if (!b.locked) leftCount++;
    r.drawText(wpnName + " (" + std::to_string(leftCount) + "/" + std::to_string(fightBars_.size()) + " LEFT) - PRESS [E / ENTER / SPACE]!",
               400, box_.y + box_.h - 10, 14, true, rgb(255, 255, 85), TextAlign::Center);
  } else if (state_ == State::Act) {
    for (int i = 0; i < static_cast<int>(def_.acts.size()); ++i) {
      int col = i % 2;
      int row = i / 2;
      float ax = box_.x + 58 + col * 310;
      float ay = box_.y + 50 + row * 48;
      Color c = (i == subIdx_) ? rgb(255, 255, 85) : rgb(255, 255, 255);
      r.drawText("* " + def_.acts[static_cast<size_t>(i)].name, ax, ay, 20, false, c, TextAlign::Left);
      if (i == subIdx_) sprites::drawHeart(r, ax - 20, ay - 6, 14, "red", 255);
    }
    r.drawText("[E] Select   [X] Back", box_.x + 24, box_.y + box_.h - 14, 13, false, rgb(153, 153, 153), TextAlign::Left);
  } else if (state_ == State::Item) {
    auto heals = getUsableItems();
    if (heals.empty()) {
      r.drawText("* Your healing pocket is empty!", box_.x + 32, box_.y + 52, 19, false, rgb(170, 170, 170), TextAlign::Left);
    } else {
      int limit = std::min(4, static_cast<int>(heals.size()));
      for (int i = 0; i < limit; ++i) {
        const auto* item = findItem(heals[static_cast<size_t>(i)]);
        if (!item) continue;
        float iy = box_.y + 44 + i * 32;
        Color c = (i == subIdx_) ? rgb(255, 255, 85) : rgb(255, 255, 255);
        std::string hStr = (item->heal == 999) ? "FULL" : std::to_string(item->heal);
        r.drawText("* " + item->name + " (+" + hStr + " HP)", box_.x + 58, iy, 19, false, c, TextAlign::Left);
        if (i == subIdx_) sprites::drawHeart(r, box_.x + 36, iy - 6, 14, "red", 255);
      }
    }
    r.drawText("[E] Use   [X] Back", box_.x + 24, box_.y + box_.h - 14, 13, false, rgb(153, 153, 153), TextAlign::Left);
  } else if (state_ == State::Mercy) {
    Color spareCol = isSpareable() ? rgb(255, 255, 85) : rgb(255, 255, 255);
    r.drawText(isSpareable() ? "* Spare (READY!)" : "* Spare", box_.x + 58, box_.y + 54, 21, false, spareCol, TextAlign::Left);
    if (subIdx_ == 0) sprites::drawHeart(r, box_.x + 36, box_.y + 48, 14, "red", 255);

    if (!def_.isBoss) {
      r.drawText("* Flee", box_.x + 58, box_.y + 102, 21, false, rgb(255, 255, 255), TextAlign::Left);
      if (subIdx_ == 1) sprites::drawHeart(r, box_.x + 36, box_.y + 96, 14, "red", 255);
    } else {
      r.drawText("* (You cannot flee from a Guardian.)", box_.x + 58, box_.y + 102, 15, false, rgb(119, 119, 119), TextAlign::Left);
    }
  } else if (state_ == State::Dodge) {
    r.setClip(static_cast<int>(box_.x - 4), static_cast<int>(box_.y - 4), static_cast<int>(box_.w + 8), static_cast<int>(box_.h + 8));
    for (const auto& b : bullets_) {
      Color bc = (b.colorType == "blue") ? rgb(56, 232, 255)
                 : (b.colorType == "orange") ? rgb(255, 153, 0)
                 : (b.colorType == "green") ? rgb(56, 255, 106) : rgb(255, 255, 255);
      if (b.isRect) {
        r.fillRect(b.x - b.w * 0.5f, b.y - b.h * 0.5f, b.w, b.h, bc);
      } else {
        r.fillCircle(b.x, b.y, b.r, bc);
      }
    }
    bool blink = (soulIframes_ > 0.0f) && (static_cast<int>(std::floor(time_ * 18.0f)) % 2 == 0);
    if (!blink) {
      sprites::drawHeart(r, soulX_, soulY_, 16.0f, soulMode_, 255);
    }
    r.clearClip();

    Color hintCol = (soulMode_ == "blue") ? rgb(96, 165, 250) : rgb(170, 170, 170);
    std::string hint = (soulMode_ == "blue")
                           ? "BLUE SOUL: A/D Move, W Jump! (Cyan=Still, Orange=Move)"
                           : "WASD: Dodge! (Cyan=Stand Still, Orange=Keep Moving, Green=Heal)";
    r.drawText(hint, 400, box_.y - 10, 13, true, hintCol, TextAlign::Center);
  }

  for (const auto& p : particles_) {
    r.fillRect(p.x - 2, p.y - 2, 4, 4, p.color);
  }

  // Player Status Strip
  r.drawText(player_.name + "   LV " + std::to_string(player_.lv), 68, 472, 18, true, rgb(255, 255, 255), TextAlign::Left);
  r.drawText("HP", 320, 472, 18, true, rgb(255, 255, 255), TextAlign::Left);
  r.fillRect(356, 455, 140, 20, rgb(255, 34, 51));
  float pHpFrac = player_.maxHp > 0 ? std::max(0.0f, static_cast<float>(player_.hp) / player_.maxHp) : 0.0f;
  r.fillRect(356, 455, pHpFrac * 140.0f, 20, rgb(255, 255, 0));
  r.drawText(std::to_string(player_.hp) + " / " + std::to_string(player_.maxHp), 510, 472, 18, true, rgb(255, 255, 255), TextAlign::Left);
  r.drawText(std::to_string(player_.gold) + " G", 650, 472, 18, true, rgb(255, 215, 0), TextAlign::Left);

  // Bottom 4 Action Buttons
  const char* labels[4] = {"FIGHT", "ACT", "ITEM", "MERCY"};
  float btnW = 148.0f, gap = 22.0f, startX = 68.0f, btnY = 505.0f, btnH = 48.0f;
  for (int i = 0; i < 4; ++i) {
    float bx = startX + i * (btnW + gap);
    bool selected = (state_ == State::Main && mainIdx_ == i);
    Color col = selected ? rgb(255, 255, 0) : rgb(255, 122, 26);
    r.fillRect(bx, btnY, btnW, btnH, rgb(0, 0, 0));
    r.strokeRect(bx, btnY, btnW, btnH, col, 3.0f);
    r.drawText(labels[i], bx + btnW * 0.5f + 10.0f, btnY + 31.0f, 20, true, col, TextAlign::Center);
    if (selected) {
      sprites::drawHeart(r, bx + 24.0f, btnY + 24.0f, 15.0f, "red", 255);
    }
  }
}

} // namespace underfall
