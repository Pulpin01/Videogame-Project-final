#pragma once

#include <windows.h>
#include <cstdint>
#include <string>
#include <vector>
#include <unordered_map>

namespace underfall {

struct Color {
  uint8_t r = 255;
  uint8_t g = 255;
  uint8_t b = 255;
  uint8_t a = 255;

  constexpr Color() = default;
  constexpr Color(uint8_t r_, uint8_t g_, uint8_t b_, uint8_t a_ = 255)
      : r(r_), g(g_), b(b_), a(a_) {}

  COLORREF toWin32() const { return RGB(r, g, b); }
  uint32_t toBGRA() const {
    return (static_cast<uint32_t>(a) << 24) |
           (static_cast<uint32_t>(r) << 16) |
           (static_cast<uint32_t>(g) << 8) |
           static_cast<uint32_t>(b);
  }
};

inline constexpr Color rgb(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) {
  return Color{r, g, b, a};
}

enum class TextAlign { Left, Center, Right };

struct PointF {
  float x;
  float y;
};

class Renderer {
public:
  static constexpr int WIDTH = 800;
  static constexpr int HEIGHT = 600;

  Renderer();
  ~Renderer();

  Renderer(const Renderer&) = delete;
  Renderer& operator=(const Renderer&) = delete;

  bool init(HWND hwnd);
  void present(HDC targetDc, int dstW, int dstH);

  void clear(Color c = rgb(0, 0, 0));
  void setClip(int x, int y, int w, int h);
  void clearClip();

  void fillRect(float x, float y, float w, float h, Color c);
  void strokeRect(float x, float y, float w, float h, Color c, float lineWidth = 1.0f);
  void fillCircle(float cx, float cy, float r, Color c);
  void strokeCircle(float cx, float cy, float r, Color c, float lineWidth = 1.0f);
  void drawLine(float x1, float y1, float x2, float y2, Color c, float lineWidth = 1.0f);
  void drawArc(float cx, float cy, float r, float startAngleRad, float endAngleRad, Color c, float lineWidth = 1.0f);
  void fillPolygon(const std::vector<PointF>& pts, Color c);
  void strokePolygon(const std::vector<PointF>& pts, Color c, float lineWidth = 1.0f);
  void fillGradientVertical(int x, int y, int w, int h, Color top, Color bottom);

  void drawText(const std::string& text, float x, float y, int fontSize, bool bold, Color c, TextAlign align = TextAlign::Left);
  int measureTextWidth(const std::string& text, int fontSize, bool bold);
  void drawWrappedText(const std::string& text, float x, float y, float maxW, float lineHeight, int fontSize, bool bold, Color c);

private:
  HFONT getFont(int size, bool bold);
  void blendPixel(int x, int y, Color c);
  void blendPixelAlpha(int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a);

  HDC memDc_ = nullptr;
  HBITMAP dib_ = nullptr;
  HBITMAP oldBmp_ = nullptr;
  uint32_t* pixels_ = nullptr;

  bool hasClip_ = false;
  RECT clipRect_{0, 0, WIDTH, HEIGHT};

  std::unordered_map<uint32_t, HFONT> fonts_;
};

} // namespace underfall
