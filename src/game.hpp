#pragma once

#include "audio.hpp"
#include "battle.hpp"
#include "data.hpp"
#include "player.hpp"
#include "renderer.hpp"
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace underfall {

class Game {
public:
  Game(HWND hwnd);
  ~Game();

  void onKeyDown(int vk);
  void onKeyUp(int vk);
  void onClick(float cx, float cy);
  void update(float dt);
  void render();
  void present(HDC dc, int dstW, int dstH);

  std::string getWindowTitle() const;

private:
  enum class State {
    Title,
    Overworld,
    Dialogue,
    Menu,
    Help,
    EncounterFlash,
    Battle,
    LevelUp,
    GameOver,
    Victory
  };

  struct EnemyEntity {
    EnemyPlacement def;
    float wx = 0.0f;
    float wy = 0.0f;
    float originX = 0.0f;
    float originY = 0.0f;
    float phase = 0.0f;
  };

  struct SlashAnim {
    bool active = false;
    std::string dir = "down";
    Color color = rgb(255, 255, 255);
    float timer = 0.0f;
    float maxTime = 0.24f;
  };

  struct Toast {
    bool active = false;
    std::string text;
    float timer = 0.0f;
    Color color = rgb(255, 255, 85);
  };

  struct MenuEntry {
    std::string id;
    int invIdx = -1;
    int price = 0;
    const ItemDef* item = nullptr;
  };

  struct PendingBattle {
    bool active = false;
    EnemyDef enemyDef;
    std::string overworldId;
    bool firstStrike = false;
  };

  std::string getSavePath() const;
  bool saveExists() const;
  void saveGame();
  bool loadSavedGame();

  void loadLevel(int idx, bool keepPos = false);
  void startNewGame();
  void confirmTitle();
  void openMenu();

  void startDialogue(const std::vector<std::string>& lines, const std::string& voice = "default", std::function<void()> callback = nullptr);
  void advanceDialogue();

  void triggerBattle(const EnemyEntity& e, bool firstStrike = false);
  void performOverworldStrike();
  void onBattleEnd(const BattleOutcome& outcome);
  void closeLevelUp();
  void onBossCleared();

  std::vector<MenuEntry> getMenuList() const;
  void handleMenuKey(int vk);
  void handleMenuClick(float cx, float cy);

  void tryInteract();
  void enterPortal();
  bool isBlocked(float wx, float wy) const;
  std::string getNearestPrompt() const;

  void renderOverworld(Renderer& r);
  void renderDialogue(Renderer& r);
  void renderMenu(Renderer& r);
  void renderHelp(Renderer& r);
  void renderTitle(Renderer& r);
  void renderLevelUp(Renderer& r);
  void renderGameOver(Renderer& r);
  void renderVictory(Renderer& r);

  HWND hwnd_ = nullptr;
  Renderer renderer_;
  AudioSystem audio_;
  PlayerState player_;
  InputState input_;

  State state_ = State::Title;
  State stateBeforeHelp_ = State::Title;
  int titleIdx_ = 0;
  bool hasSave_ = false;

  int levelIdx_ = 0;
  float px_ = 80.0f;
  float py_ = 440.0f;
  std::string dir_ = "down";
  float walkTimer_ = 0.0f;
  int walkFrame_ = 0;
  bool isMoving_ = false;
  float time_ = 0.0f;

  std::set<std::string> openedChests_;
  std::set<std::string> clearedEnemies_;
  std::vector<EnemyEntity> enemyEntities_;

  std::vector<std::string> dialogueLines_;
  size_t dialogueIdx_ = 0;
  size_t dialogueChar_ = 0;
  float dialogueTimer_ = 0.0f;
  std::string dialogueVoice_ = "default";
  std::function<void()> dialogueCallback_;

  int menuTab_ = 0;
  int menuIdx_ = 0;
  std::string menuNotice_;

  float flashTimer_ = 0.0f;
  PendingBattle pendingBattle_;
  std::unique_ptr<BattleSystem> battle_;
  LevelUpInfo levelUpInfo_;
  bool hasLevelUpInfo_ = false;
  int gameOverIdx_ = 0;
  float encounterGrace_ = 0.0f;
  SlashAnim slashAnim_;
  float slashCooldown_ = 0.0f;
  Toast toast_;
};

} // namespace underfall
