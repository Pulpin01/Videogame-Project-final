#include "sprites.hpp"
#include <cmath>
#include <cstdlib>
#include <vector>

namespace underfall {
namespace sprites {

namespace {
struct Transform {
  float tx = 0.0f;
  float ty = 0.0f;
  float s = 1.0f;

  float px(float x) const { return tx + x * s; }
  float py(float y) const { return ty + y * s; }
  float ps(float v) const { return v * s; }

  void rect(Renderer& r, float x, float y, float w, float h, Color c) const {
    r.fillRect(px(x), py(y), ps(w), ps(h), c);
  }
  void srect(Renderer& r, float x, float y, float w, float h, Color c, float lw = 4.0f) const {
    r.strokeRect(px(x), py(y), ps(w), ps(h), c, std::max(1.0f, lw * s));
  }
  void line(Renderer& r, float x1, float y1, float x2, float y2, Color c, float lw = 4.0f) const {
    r.drawLine(px(x1), py(y1), px(x2), py(y2), c, std::max(1.0f, lw * s));
  }
  void fpoly(Renderer& r, const std::vector<PointF>& pts, Color c) const {
    std::vector<PointF> out;
    out.reserve(pts.size());
    for (const auto& p : pts) out.push_back({px(p.x), py(p.y)});
    r.fillPolygon(out, c);
  }
  void spoly(Renderer& r, const std::vector<PointF>& pts, Color c, float lw = 4.0f) const {
    std::vector<PointF> out;
    out.reserve(pts.size());
    for (const auto& p : pts) out.push_back({px(p.x), py(p.y)});
    r.strokePolygon(out, c, std::max(1.0f, lw * s));
  }
  void fcircle(Renderer& r, float cx, float cy, float rad, Color c) const {
    r.fillCircle(px(cx), py(cy), ps(rad), c);
  }
  void scircle(Renderer& r, float cx, float cy, float rad, Color c, float lw = 4.0f) const {
    r.strokeCircle(px(cx), py(cy), ps(rad), c, std::max(1.0f, lw * s));
  }
};
} // namespace

void drawHeart(Renderer& r, float x, float y, float size, const std::string& mode, uint8_t alpha) {
  float s = size / 16.0f;
  float rx = std::round(x);
  float ry = std::round(y);
  Color c = (mode == "blue") ? rgb(45, 104, 255, alpha) : rgb(255, 31, 45, alpha);
  const float blocks[8][4] = {
      {-6, -6, 4, 4}, {2, -6, 4, 4},
      {-8, -4, 7, 5}, {1, -4, 7, 5},
      {-6, 0, 12, 3},
      {-4, 3, 8, 2},
      {-2, 5, 4, 2},
      {-1, 7, 2, 1}
  };
  for (const auto& b : blocks) {
    r.fillRect(rx + b[0] * s, ry + b[1] * s, b[2] * s, b[3] * s, c);
  }
}

void drawPlayer(Renderer& r, float x, float y, const std::string& dir, int walkFrame, bool isMoving) {
  float cx = std::round(x);
  float cy = std::round(y);
  float bob = isMoving ? ((walkFrame % 2 == 0) ? -1.0f : 1.0f) : 0.0f;

  // Shadow
  r.fillRect(cx - 10, cy + 13, 20, 5, rgb(0, 0, 0, 115));

  // Legs
  Color legCol = rgb(60, 63, 138);
  int legOffset = isMoving ? ((walkFrame % 2 == 0) ? 2 : -2) : 0;
  r.fillRect(cx - 7, cy + 7 + (legOffset > 0 ? -1 : 0), 5, 8, legCol);
  r.fillRect(cx + 2, cy + 7 + (legOffset < 0 ? -1 : 0), 5, 8, legCol);

  // Boots
  Color bootCol = rgb(92, 52, 29);
  r.fillRect(cx - 8, cy + 13, 6, 3, bootCol);
  r.fillRect(cx + 2, cy + 13, 6, 3, bootCol);

  // Torso (striped sweater)
  r.fillRect(cx - 9, cy - 4 + bob, 18, 12, rgb(76, 110, 245));
  r.fillRect(cx - 9, cy + 0 + bob, 18, 3, rgb(201, 77, 255));
  r.fillRect(cx - 9, cy + 5 + bob, 18, 2, rgb(201, 77, 255));

  // Arms & Hands
  r.fillRect(cx - 12, cy - 3 + bob, 3, 9, rgb(76, 110, 245));
  r.fillRect(cx + 9, cy - 3 + bob, 3, 9, rgb(76, 110, 245));
  r.fillRect(cx - 12, cy + 5 + bob, 3, 3, rgb(247, 208, 107));
  r.fillRect(cx + 9, cy + 5 + bob, 3, 3, rgb(247, 208, 107));

  // Head
  r.fillRect(cx - 9, cy - 18 + bob, 18, 14, rgb(247, 208, 107));

  // Hair
  Color hairCol = rgb(90, 50, 26);
  r.fillRect(cx - 10, cy - 21 + bob, 20, 6, hairCol);
  r.fillRect(cx - 11, cy - 18 + bob, 3, 9, hairCol);
  r.fillRect(cx + 8, cy - 18 + bob, 3, 9, hairCol);
  if (dir == "up") {
    r.fillRect(cx - 10, cy - 18 + bob, 20, 12, hairCol);
  }

  // Eyes
  if (dir != "up") {
    Color eyeCol = rgb(43, 22, 10);
    float eyeShift = (dir == "left") ? -2.0f : (dir == "right" ? 2.0f : 0.0f);
    r.fillRect(cx - 5 + eyeShift, cy - 12 + bob, 3, 2, eyeCol);
    r.fillRect(cx + 2 + eyeShift, cy - 12 + bob, 3, 2, eyeCol);
    r.fillRect(cx - 2 + eyeShift, cy - 7 + bob, 4, 1, eyeCol);
  }
}

void drawSaveStar(Renderer& r, float x, float y, float time) {
  float cx = std::round(x);
  float cy = std::round(y);
  float pulse = 1.0f + std::sin(time * 5.0f) * 0.14f;
  Color gold = rgb(255, 245, 102);
  r.fillRect(cx - 2 * pulse, cy - 12 * pulse, 4 * pulse, 24 * pulse, gold);
  r.fillRect(cx - 12 * pulse, cy - 2 * pulse, 24 * pulse, 4 * pulse, gold);
  r.fillRect(cx - 6 * pulse, cy - 6 * pulse, 12 * pulse, 12 * pulse, gold);
  r.fillRect(cx - 3 * pulse, cy - 3 * pulse, 6 * pulse, 6 * pulse, rgb(255, 255, 255));
}

void drawChest(Renderer& r, float x, float y, bool opened) {
  float cx = std::round(x);
  float cy = std::round(y);
  r.fillRect(cx - 13, cy - 10, 26, 22, rgb(0, 0, 0));
  r.fillRect(cx - 11, cy - 8, 22, 18, opened ? rgb(94, 67, 39) : rgb(168, 107, 45));
  r.fillRect(cx - 11, cy - 2, 22, 3, rgb(255, 215, 0));
  r.fillRect(cx - 3, cy - 4, 6, 7, rgb(255, 215, 0));
  if (opened) {
    r.fillRect(cx - 9, cy - 7, 18, 5, rgb(26, 17, 10));
  }
}

void drawNPC(Renderer& r, float x, float y, const std::string& spriteId, float time) {
  float cx = std::round(x);
  float cy = std::round(y);
  float bob = std::sin(time * 3.0f) * 1.5f;
  if (spriteId == "sign") {
    r.fillRect(cx - 3, cy + 2, 6, 12, rgb(92, 59, 30));
    r.fillRect(cx - 13, cy - 12, 26, 16, rgb(138, 90, 46));
    r.strokeRect(cx - 13, cy - 12, 26, 16, rgb(255, 255, 255), 2.0f);
    r.fillRect(cx - 9, cy - 7, 18, 2, rgb(226, 207, 168));
    r.fillRect(cx - 9, cy - 2, 14, 2, rgb(226, 207, 168));
  } else if (spriteId == "npc_frog") {
    r.fillRect(cx - 11, cy - 8 + bob, 22, 18, rgb(255, 255, 255));
    r.fillRect(cx - 9, cy - 14 + bob, 6, 6, rgb(255, 255, 255));
    r.fillRect(cx + 3, cy - 14 + bob, 6, 6, rgb(255, 255, 255));
    r.fillRect(cx - 7, cy - 12 + bob, 3, 3, rgb(0, 0, 0));
    r.fillRect(cx + 4, cy - 12 + bob, 3, 3, rgb(0, 0, 0));
    r.fillRect(cx - 6, cy - 2 + bob, 12, 2, rgb(0, 0, 0));
  } else if (spriteId == "npc_snow") {
    r.fillRect(cx - 10, cy - 6 + bob, 20, 18, rgb(125, 211, 252));
    r.fillRect(cx - 8, cy - 16 + bob, 16, 12, rgb(224, 242, 254));
    r.fillRect(cx - 11, cy - 6 + bob, 22, 4, rgb(249, 115, 22));
    r.fillRect(cx - 5, cy - 12 + bob, 3, 3, rgb(8, 47, 73));
    r.fillRect(cx + 2, cy - 12 + bob, 3, 3, rgb(8, 47, 73));
  } else {
    r.fillRect(cx - 8, cy - 12 + bob, 16, 22, rgb(255, 225, 105, 216));
    r.fillRect(cx - 5, cy - 16 + bob, 10, 10, rgb(255, 255, 255));
    r.fillRect(cx - 3, cy - 13 + bob, 2, 3, rgb(34, 34, 34));
    r.fillRect(cx + 1, cy - 13 + bob, 2, 3, rgb(34, 34, 34));
  }
}

void drawOverworldEnemy(Renderer& r, float x, float y, const std::string& spriteId, bool isBoss, float time) {
  float cx = std::round(x);
  float cy = std::round(y);
  float bob = std::sin(time * (isBoss ? 3.0f : 4.5f)) * (isBoss ? 2.5f : 2.0f);
  if (isBoss) {
    Color aura = (spriteId == "malakor") ? rgb(255, 215, 0) : (spriteId == "cryo" ? rgb(56, 232, 255) : rgb(192, 132, 252));
    r.strokeCircle(cx, cy + 2, 20.0f + std::sin(time * 4.0f) * 2.0f, aura, 2.0f);
  }
  drawMonsterArt(r, spriteId, cx, cy + bob, isBoss ? 0.36f : 0.25f, time, false, false);
}

void drawMonsterArt(Renderer& r, const std::string& spriteId, float x, float y, float scale, float time, bool isHurt, bool isSpareable) {
  float shakeX = isHurt ? (static_cast<float>(std::rand() % 100) / 100.0f - 0.5f) * 10.0f : 0.0f;
  float floatY = isHurt ? 0.0f : std::sin(time * 3.2f) * 4.0f;
  Transform t{x + shakeX, y + floatY, scale};

  Color mainCol = isHurt ? rgb(255, 68, 85) : (isSpareable ? rgb(255, 255, 102) : rgb(255, 255, 255));
  Color black = rgb(0, 0, 0);

  if (spriteId == "dust_mote") {
    std::vector<PointF> hood;
    for (int i = 0; i <= 12; ++i) {
      float a = 3.1415926f + (static_cast<float>(i) / 12.0f) * 3.1415926f;
      hood.push_back({std::cos(a) * 42.0f, -10.0f + std::sin(a) * 42.0f});
    }
    hood.push_back({42, 34});
    hood.push_back({24, 22});
    hood.push_back({0, 38});
    hood.push_back({-24, 22});
    hood.push_back({-42, 34});
    t.fpoly(r, hood, black);
    t.spoly(r, hood, mainCol);
    t.rect(r, -18, -14, 10, 14, mainCol);
    t.rect(r, 8, -14, 10, 14, mainCol);
    t.rect(r, -56, std::sin(time * 5.0f) * 12.0f, 8, 8, mainCol);
    t.rect(r, 48, std::cos(time * 5.0f) * 12.0f, 8, 8, mainCol);
  } else if (spriteId == "bone_hound") {
    t.rect(r, -44, 0, 74, 38, black);
    t.srect(r, -44, 0, 74, 38, mainCol);
    t.rect(r, -28, 8, 6, 22, mainCol);
    t.rect(r, -12, 8, 6, 22, mainCol);
    t.rect(r, 4, 8, 6, 22, mainCol);
    t.rect(r, -54, -42, 48, 42, black);
    t.srect(r, -54, -42, 48, 42, mainCol);
    t.rect(r, -52, -56, 12, 14, mainCol);
    t.rect(r, -20, -56, 12, 14, mainCol);
    t.rect(r, -44, -26, 8, 8, mainCol);
    t.rect(r, -24, -26, 8, 8, mainCol);
    t.rect(r, -48, -10, 26, 5, mainCol);
    float wag = std::sin(time * 12.0f) * 14.0f;
    t.line(r, 30, 8, 54, -12 + wag, mainCol);
    t.rect(r, -38, 38, 10, 18, mainCol);
    t.rect(r, 12, 38, 10, 18, mainCol);
  } else if (spriteId == "vesper") {
    std::vector<PointF> cloak{{0, -68}, {58, 62}, {-58, 62}};
    t.fpoly(r, cloak, black);
    t.spoly(r, cloak, mainCol);
    t.fcircle(r, 0, -48, 28, black);
    t.scircle(r, 0, -48, 28, mainCol);
    Color eyeC = isSpareable ? rgb(255, 255, 102) : rgb(216, 180, 254);
    t.rect(r, -14, -52, 8, 6, eyeC);
    t.rect(r, 6, -52, 8, 6, eyeC);
    t.line(r, -26, -22, 26, -22, mainCol);
    float sway = std::sin(time * 3.0f) * 8.0f;
    t.line(r, 46, -10, 66 + sway, -10, mainCol);
    t.line(r, 66 + sway, -10, 66 + sway, 14, mainCol);
    t.rect(r, 54 + sway, 14, 24, 30, rgb(255, 255, 102));
    t.srect(r, 54 + sway, 14, 24, 30, mainCol);
  } else if (spriteId == "glacier_slime") {
    t.rect(r, -48, -38, 96, 84, black);
    t.srect(r, -48, -38, 96, 84, isHurt ? rgb(255, 68, 85) : rgb(125, 211, 252));
    t.rect(r, -38, -28, 12, 4, rgb(125, 211, 252));
    t.rect(r, -38, -28, 4, 16, rgb(125, 211, 252));
    t.rect(r, -24, -6, 10, 12, mainCol);
    t.rect(r, 14, -6, 10, 12, mainCol);
    t.rect(r, -8, 14, 16, 4, mainCol);
  } else if (spriteId == "sentry_knight") {
    t.rect(r, -36, -16, 72, 68, black);
    t.srect(r, -36, -16, 72, 68, mainCol);
    t.rect(r, -28, -62, 56, 44, black);
    t.srect(r, -28, -62, 56, 44, mainCol);
    t.rect(r, -10, -80, 20, 18, rgb(255, 153, 0));
    t.rect(r, -18, -42, 36, 7, rgb(56, 232, 255));
    t.line(r, 52, -76, 52, 60, mainCol);
    t.fpoly(r, {{52, -76}, {74, -54}, {52, -38}}, mainCol);
  } else if (spriteId == "cryo") {
    std::vector<PointF> cape{{-64, -20}, {64, -20}, {78, 72}, {-78, 72}};
    t.fpoly(r, cape, black);
    t.spoly(r, cape, mainCol);
    t.rect(r, -44, -24, 88, 70, black);
    t.srect(r, -44, -24, 88, 70, mainCol);
    t.rect(r, -68, -32, 26, 26, black);
    t.srect(r, -68, -32, 26, 26, mainCol);
    t.rect(r, 42, -32, 26, 26, black);
    t.srect(r, 42, -32, 26, 26, mainCol);
    t.rect(r, -28, -72, 56, 46, black);
    t.srect(r, -28, -72, 56, 46, mainCol);
    Color ice = rgb(56, 232, 255);
    t.rect(r, -38, -86, 12, 24, ice);
    t.rect(r, 26, -86, 12, 24, ice);
    t.rect(r, -18, -50, 36, 8, ice);
    t.rect(r, -6, 0, 12, 24, ice);
    t.rect(r, -12, 6, 24, 12, ice);
  } else if (spriteId == "ash_wraith") {
    t.fcircle(r, 0, -24, 34, black);
    t.scircle(r, 0, -24, 34, mainCol);
    std::vector<PointF> robe{{-30, 6}, {30, 6}, {18, 62}, {0, 46}, {-18, 62}};
    t.fpoly(r, robe, black);
    t.spoly(r, robe, mainCol);
    t.rect(r, -20, -72, 8, 12, rgb(255, 153, 0));
    t.rect(r, -4, -76, 8, 16, rgb(255, 153, 0));
    t.rect(r, 12, -72, 8, 12, rgb(255, 153, 0));
    t.rect(r, -14, -30, 8, 10, mainCol);
    t.rect(r, 6, -30, 8, 10, mainCol);
  } else if (spriteId == "royal_guardlet") {
    t.rect(r, -34, -22, 68, 72, black);
    t.srect(r, -34, -22, 68, 72, mainCol);
    t.rect(r, -24, -64, 48, 40, black);
    t.srect(r, -24, -64, 48, 40, mainCol);
    Color gold = rgb(255, 215, 0);
    t.rect(r, -12, -8, 24, 24, gold);
    t.rect(r, -16, -46, 32, 6, gold);
    t.line(r, -54, -80, -54, 64, gold);
    t.fpoly(r, {{-64, -56}, {-54, -84}, {-44, -56}}, gold);
  } else if (spriteId == "malakor") {
    std::vector<PointF> mantle{{-76, -18}, {76, -18}, {94, 78}, {-94, 78}};
    t.fpoly(r, mantle, black);
    t.spoly(r, mantle, mainCol);
    t.rect(r, -46, -24, 92, 74, black);
    t.srect(r, -46, -24, 92, 74, mainCol);
    Color coreCol = isSpareable ? rgb(255, 255, 102) : rgb(255, 51, 68);
    t.fcircle(r, 0, 12, 14.0f + std::sin(time * 6.0f) * 2.0f, coreCol);
    t.rect(r, -32, -74, 64, 48, black);
    t.srect(r, -32, -74, 64, 48, mainCol);
    Color gold = rgb(255, 215, 0);
    t.fpoly(r, {{-34, -76}, {-34, -98}, {-16, -84}, {0, -104}, {16, -84}, {34, -98}, {34, -76}}, gold);
    t.rect(r, -18, -56, 10, 8, gold);
    t.rect(r, 8, -56, 10, 8, gold);
    float bladeY = std::sin(time * 4.0f) * 8.0f;
    t.line(r, 78, -68 + bladeY, 78, 56 + bladeY, gold);
    t.rect(r, 64, 24 + bladeY, 28, 6, gold);
  }
}

} // namespace sprites
} // namespace underfall
