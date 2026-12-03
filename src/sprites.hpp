#pragma once

#include "renderer.hpp"
#include <string>

namespace underfall {
namespace sprites {

void drawHeart(Renderer& r, float x, float y, float size, const std::string& mode = "red", uint8_t alpha = 255);
void drawPlayer(Renderer& r, float x, float y, const std::string& dir, int walkFrame, bool isMoving);
void drawSaveStar(Renderer& r, float x, float y, float time);
void drawChest(Renderer& r, float x, float y, bool opened);
void drawNPC(Renderer& r, float x, float y, const std::string& spriteId, float time);
void drawOverworldEnemy(Renderer& r, float x, float y, const std::string& spriteId, bool isBoss, float time);
void drawMonsterArt(Renderer& r, const std::string& spriteId, float x, float y, float scale, float time, bool isHurt, bool isSpareable);

} // namespace sprites
} // namespace underfall
