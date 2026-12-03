#pragma once

#include "audio.hpp"
#include "data.hpp"
#include "player.hpp"
#include "renderer.hpp"
#include <functional>
#include <string>
#include <vector>

namespace underfall {

struct BattleOutcome {
  std::string result; // "win_fight", "win_spare", "flee", "gameover"
  int xp = 0;
  int gold = 0;
  std::string overworldId;
  bool isBoss = false;
};

class BattleSystem {
public:
  BattleSystem(PlayerState& player, AudioSystem& audio, const EnemyDef& enemyDef, const std::string& overworldId,
               std::function<void(const BattleOutcome&)> onComplete, bool firstStrike = false);

  void handleKeyDown(int vk);
  void handleKeyUp(int vk);
  void handleClick(float cx, float cy);

  void update(float dt, const InputState& input);
  void render(Renderer& r);

private:
  enum class State {
    Main,
    FightTarget,
    FightAnim,
    Act,
    Item,
    Mercy,
    Text,
    EnemySpeech,
    Dodge,
    End
  };

  struct FightBar {
    float x = 95.0f;
    float speed = 420.0f;
    bool locked = false;
    float accuracy = 0.0f;
    bool missed = false;
  };

  struct Bullet {
    float x = 400.0f;
    float y = 300.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float r = 7.0f;
    float w = 14.0f;
    float h = 14.0f;
    bool isRect = false;
    std::string colorType = "white"; // "white", "blue", "orange", "green"
    float age = 0.0f;
    float life = 8.0f;
    bool bounceMode = false;
  };

  struct Particle {
    float x = 0.0f;
    float y = 0.0f;
    float vx = 0.0f;
    float vy = 0.0f;
    float life = 0.35f;
    Color color = rgb(255, 34, 51);
  };

  struct FloatingText {
    bool active = false;
    std::string text;
    float x = 400.0f;
    float y = 120.0f;
    float vy = -35.0f;
    Color color = rgb(255, 255, 255);
  };

  struct BoxRect {
    float x = 60.0f;
    float y = 260.0f;
    float w = 680.0f;
    float h = 170.0f;
  };

  bool isSpareable() const;
  void setBox(float x, float y, float w, float h);
  void showText(const std::string& text, std::function<void()> nextFn);
  void returnToMain();
  void activateMainOption();
  std::vector<std::string> getUsableItems() const;
  void lockFightStrike();
  void resolveFightBars();
  void executeAct(const ActOption& act);
  void useBattleItem(const std::string& itemId);
  void executeMercy(int idx);
  void startEnemySpeech();
  void beginDodgePhase();
  void spawnBullet(const Bullet& b);
  void stepPattern(float dt);
  void updateDodge(float dt, const InputState& input);

  PlayerState& player_;
  AudioSystem& audio_;
  EnemyDef def_;
  std::string overworldEnemyId_;
  std::function<void(const BattleOutcome&)> onComplete_;

  int enemyHp_ = 20;
  int enemyMaxHp_ = 20;
  int enemyAtk_ = 5;
  int enemyDef_ = 2;
  int enemyMercy_ = 0;
  int enemyTurnCount_ = 0;

  State state_ = State::Main;
  int mainIdx_ = 0;
  int subIdx_ = 0;
  float time_ = 0.0f;

  std::string fullText_;
  size_t charCount_ = 0;
  float textTimer_ = 0.0f;
  std::function<void()> afterText_;

  BoxRect box_{60.0f, 260.0f, 680.0f, 170.0f};
  BoxRect targetBox_{60.0f, 260.0f, 680.0f, 170.0f};

  std::vector<FightBar> fightBars_;
  float fightAnimTimer_ = 0.0f;
  float hitSfxTimer_ = -1.0f;
  int lastDamage_ = 0;
  float enemyHurtTimer_ = 0.0f;
  FloatingText floatingText_;
  std::string activeSlashStyle_ = "slash";
  Color activeSlashColor_ = rgb(255, 34, 51);

  float soulX_ = 400.0f;
  float soulY_ = 350.0f;
  float soulVx_ = 0.0f;
  float soulVy_ = 0.0f;
  std::string soulMode_ = "red";
  bool soulGrounded_ = false;
  float soulIframes_ = 0.0f;
  float soulSpeedBoost_ = 0.0f;
  bool soulMovedThisFrame_ = false;

  std::vector<Bullet> bullets_;
  float dodgeTimer_ = 0.0f;
  float dodgeDuration_ = 6.5f;
  std::string patternName_;
  float patternClock_ = 0.0f;
  std::string speechText_;
  float speechTimer_ = 0.0f;
  BattleOutcome pendingOutcome_;
  std::vector<Particle> particles_;
};

} // namespace underfall
