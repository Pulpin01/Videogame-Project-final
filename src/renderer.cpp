#include "renderer.hpp"
#include <algorithm>
#include <cmath>
#include <sstream>

namespace underfall {

Renderer::Renderer() = default;

Renderer::~Renderer() {
  for (auto& kv : fonts_) {
    if (kv.second) DeleteObject(kv.second);
  }
  fonts_.clear();
  if (memDc_) {
    if (oldBmp_) SelectObject(memDc_, oldBmp_);
    if (dib_) DeleteObject(dib_);
    DeleteDC(memDc_);
  }
}

bool Renderer::init(HWND hwnd) {
  HDC hdc = GetDC(hwnd);
  memDc_ = CreateCompatibleDC(hdc);

  BITMAPINFO bmi{};
  bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
  bmi.bmiHeader.biWidth = WIDTH;
  bmi.bmiHeader.biHeight = -HEIGHT; // top-down
  bmi.bmiHeader.biPlanes = 1;
  bmi.bmiHeader.biBitCount = 32;
  bmi.bmiHeader.biCompression = BI_RGB;

  void* bits = nullptr;
  dib_ = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
  ReleaseDC(hwnd, hdc);
  if (!dib_ || !bits) return false;

  pixels_ = static_cast<uint32_t*>(bits);
  oldBmp_ = static_cast<HBITMAP>(SelectObject(memDc_, dib_));
  SetBkMode(memDc_, TRANSPARENT);
  return true;
}

void Renderer::present(HDC targetDc, int dstW, int dstH) {
  if (!memDc_ || dstW <= 0 || dstH <= 0) return;
  if (dstW == WIDTH && dstH == HEIGHT) {
    BitBlt(targetDc, 0, 0, WIDTH, HEIGHT, memDc_, 0, 0, SRCCOPY);
  } else {
    SetStretchBltMode(targetDc, COLORONCOLOR);
    StretchBlt(targetDc, 0, 0, dstW, dstH, memDc_, 0, 0, WIDTH, HEIGHT, SRCCOPY);
  }
}

void Renderer::clear(Color c) {
  uint32_t val = (static_cast<uint32_t>(c.r) << 16) | (static_cast<uint32_t>(c.g) << 8) | c.b;
  std::fill(pixels_, pixels_ + WIDTH * HEIGHT, val);
}

void Renderer::setClip(int x, int y, int w, int h) {
  hasClip_ = true;
  clipRect_.left = std::max(0, x);
  clipRect_.top = std::max(0, y);
  clipRect_.right = std::min(WIDTH, x + w);
  clipRect_.bottom = std::min(HEIGHT, y + h);
  HRGN rgn = CreateRectRgn(clipRect_.left, clipRect_.top, clipRect_.right, clipRect_.bottom);
  SelectClipRgn(memDc_, rgn);
  DeleteObject(rgn);
}

void Renderer::clearClip() {
  hasClip_ = false;
  clipRect_ = {0, 0, WIDTH, HEIGHT};
  SelectClipRgn(memDc_, nullptr);
}

inline void Renderer::blendPixelAlpha(int x, int y, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
  int minX = hasClip_ ? clipRect_.left : 0;
  int minY = hasClip_ ? clipRect_.top : 0;
  int maxX = hasClip_ ? clipRect_.right : WIDTH;
  int maxY = hasClip_ ? clipRect_.bottom : HEIGHT;
  if (x < minX || x >= maxX || y < minY || y >= maxY) return;

  if (a == 255) {
    pixels_[y * WIDTH + x] = (static_cast<uint32_t>(r) << 16) | (static_cast<uint32_t>(g) << 8) | b;
    return;
  }
  if (a == 0) return;

  uint32_t dst = pixels_[y * WIDTH + x];
  uint8_t dr = static_cast<uint8_t>((dst >> 16) & 0xFF);
  uint8_t dg = static_cast<uint8_t>((dst >> 8) & 0xFF);
  uint8_t db = static_cast<uint8_t>(dst & 0xFF);

  uint32_t inv = 255 - a;
  uint8_t nr = static_cast<uint8_t>((r * a + dr * inv) / 255);
  uint8_t ng = static_cast<uint8_t>((g * a + dg * inv) / 255);
  uint8_t nb = static_cast<uint8_t>((b * a + db * inv) / 255);
  pixels_[y * WIDTH + x] = (static_cast<uint32_t>(nr) << 16) | (static_cast<uint32_t>(ng) << 8) | nb;
}

void Renderer::blendPixel(int x, int y, Color c) {
  blendPixelAlpha(x, y, c.r, c.g, c.b, c.a);
}

void Renderer::fillRect(float x, float y, float w, float h, Color c) {
  if (w <= 0 || h <= 0 || c.a == 0) return;
  int x0 = static_cast<int>(std::round(x));
  int y0 = static_cast<int>(std::round(y));
  int x1 = static_cast<int>(std::round(x + w));
  int y1 = static_cast<int>(std::round(y + h));

  int minX = hasClip_ ? clipRect_.left : 0;
  int minY = hasClip_ ? clipRect_.top : 0;
  int maxX = hasClip_ ? clipRect_.right : WIDTH;
  int maxY = hasClip_ ? clipRect_.bottom : HEIGHT;

  x0 = std::max(minX, x0);
  y0 = std::max(minY, y0);
  x1 = std::min(maxX, x1);
  y1 = std::min(maxY, y1);
  if (x0 >= x1 || y0 >= y1) return;

  if (c.a == 255) {
    uint32_t val = (static_cast<uint32_t>(c.r) << 16) | (static_cast<uint32_t>(c.g) << 8) | c.b;
    for (int py = y0; py < y1; ++py) {
      uint32_t* row = pixels_ + py * WIDTH;
      std::fill(row + x0, row + x1, val);
    }
  } else {
    for (int py = y0; py < y1; ++py) {
      for (int px = x0; px < x1; ++px) {
        blendPixelAlpha(px, py, c.r, c.g, c.b, c.a);
      }
    }
  }
}

void Renderer::strokeRect(float x, float y, float w, float h, Color c, float lineWidth) {
  if (w <= 0 || h <= 0 || c.a == 0) return;
  float lw = std::max(1.0f, lineWidth);
  float half = lw * 0.5f;
  fillRect(x - half, y - half, w + lw, lw, c);
  fillRect(x - half, y + h - half, w + lw, lw, c);
  fillRect(x - half, y + half, lw, std::max(0.0f, h - lw), c);
  fillRect(x + w - half, y + half, lw, std::max(0.0f, h - lw), c);
}

void Renderer::fillCircle(float cx, float cy, float r, Color c) {
  if (r <= 0 || c.a == 0) return;
  int x0 = static_cast<int>(std::floor(cx - r));
  int y0 = static_cast<int>(std::floor(cy - r));
  int x1 = static_cast<int>(std::ceil(cx + r));
  int y1 = static_cast<int>(std::ceil(cy + r));
  float r2 = r * r;
  for (int py = y0; py <= y1; ++py) {
    for (int px = x0; px <= x1; ++px) {
      float dx = (px + 0.5f) - cx;
      float dy = (py + 0.5f) - cy;
      if (dx * dx + dy * dy <= r2) {
        blendPixel(px, py, c);
      }
    }
  }
}

void Renderer::strokeCircle(float cx, float cy, float r, Color c, float lineWidth) {
  drawArc(cx, cy, r, 0.0f, 6.2831853f, c, lineWidth);
}

void Renderer::drawLine(float x1, float y1, float x2, float y2, Color c, float lineWidth) {
  if (c.a == 0) return;
  GdiFlush();
  if (c.a == 255) {
    HPEN pen = CreatePen(PS_SOLID, std::max(1, static_cast<int>(std::round(lineWidth))), c.toWin32());
    HGDIOBJ oldPen = SelectObject(memDc_, pen);
    MoveToEx(memDc_, static_cast<int>(std::round(x1)), static_cast<int>(std::round(y1)), nullptr);
    LineTo(memDc_, static_cast<int>(std::round(x2)), static_cast<int>(std::round(y2)));
    SelectObject(memDc_, oldPen);
    DeleteObject(pen);
  } else {
    float dx = x2 - x1;
    float dy = y2 - y1;
    int steps = std::max(1, static_cast<int>(std::ceil(std::hypot(dx, dy))));
    float rad = std::max(0.5f, lineWidth * 0.5f);
    for (int i = 0; i <= steps; ++i) {
      float t = static_cast<float>(i) / steps;
      fillCircle(x1 + dx * t, y1 + dy * t, rad, c);
    }
  }
}

void Renderer::drawArc(float cx, float cy, float r, float startAngleRad, float endAngleRad, Color c, float lineWidth) {
  if (r <= 0 || c.a == 0) return;
  float span = endAngleRad - startAngleRad;
  int steps = std::max(12, static_cast<int>(std::ceil(std::abs(span) * r * 0.6f)));
  float px = cx + std::cos(startAngleRad) * r;
  float py = cy + std::sin(startAngleRad) * r;
  for (int i = 1; i <= steps; ++i) {
    float a = startAngleRad + span * (static_cast<float>(i) / steps);
    float nx = cx + std::cos(a) * r;
    float ny = cy + std::sin(a) * r;
    drawLine(px, py, nx, ny, c, lineWidth);
    px = nx;
    py = ny;
  }
}

void Renderer::fillPolygon(const std::vector<PointF>& pts, Color c) {
  if (pts.size() < 3 || c.a == 0) return;
  GdiFlush();
  std::vector<POINT> wpts(pts.size());
  for (size_t i = 0; i < pts.size(); ++i) {
    wpts[i].x = static_cast<LONG>(std::round(pts[i].x));
    wpts[i].y = static_cast<LONG>(std::round(pts[i].y));
  }
  HBRUSH brush = CreateSolidBrush(c.toWin32());
  HPEN pen = CreatePen(PS_NULL, 0, 0);
  HGDIOBJ oldB = SelectObject(memDc_, brush);
  HGDIOBJ oldP = SelectObject(memDc_, pen);
  Polygon(memDc_, wpts.data(), static_cast<int>(wpts.size()));
  SelectObject(memDc_, oldP);
  SelectObject(memDc_, oldB);
  DeleteObject(pen);
  DeleteObject(brush);
}

void Renderer::strokePolygon(const std::vector<PointF>& pts, Color c, float lineWidth) {
  if (pts.size() < 2 || c.a == 0) return;
  for (size_t i = 0; i < pts.size(); ++i) {
    const auto& a = pts[i];
    const auto& b = pts[(i + 1) % pts.size()];
    drawLine(a.x, a.y, b.x, b.y, c, lineWidth);
  }
}

void Renderer::fillGradientVertical(int x, int y, int w, int h, Color top, Color bottom) {
  if (w <= 0 || h <= 0) return;
  for (int row = 0; row < h; ++row) {
    float t = h > 1 ? static_cast<float>(row) / (h - 1) : 0.0f;
    Color c{
        static_cast<uint8_t>(top.r + (bottom.r - top.r) * t),
        static_cast<uint8_t>(top.g + (bottom.g - top.g) * t),
        static_cast<uint8_t>(top.b + (bottom.b - top.b) * t),
        static_cast<uint8_t>(top.a + (bottom.a - top.a) * t)};
    fillRect(static_cast<float>(x), static_cast<float>(y + row), static_cast<float>(w), 1.0f, c);
  }
}

HFONT Renderer::getFont(int size, bool bold) {
  uint32_t key = (static_cast<uint32_t>(size) << 1) | (bold ? 1u : 0u);
  auto it = fonts_.find(key);
  if (it != fonts_.end()) return it->second;

  HFONT f = CreateFontA(
      -size, 0, 0, 0,
      bold ? FW_BOLD : FW_NORMAL,
      FALSE, FALSE, FALSE,
      DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
      NONANTIALIASED_QUALITY, FIXED_PITCH | FF_MODERN, "Courier New");
  fonts_[key] = f;
  return f;
}

int Renderer::measureTextWidth(const std::string& text, int fontSize, bool bold) {
  if (text.empty()) return 0;
  HFONT f = getFont(fontSize, bold);
  HGDIOBJ oldF = SelectObject(memDc_, f);
  SIZE sz{};
  GetTextExtentPoint32A(memDc_, text.c_str(), static_cast<int>(text.size()), &sz);
  SelectObject(memDc_, oldF);
  return sz.cx;
}

void Renderer::drawText(const std::string& text, float x, float y, int fontSize, bool bold, Color c, TextAlign align) {
  if (text.empty()) return;
  GdiFlush();
  HFONT f = getFont(fontSize, bold);
  HGDIOBJ oldF = SelectObject(memDc_, f);
  SetTextColor(memDc_, c.toWin32());

  UINT ta = TA_LEFT | TA_BASELINE;
  if (align == TextAlign::Center) ta = TA_CENTER | TA_BASELINE;
  else if (align == TextAlign::Right) ta = TA_RIGHT | TA_BASELINE;
  SetTextAlign(memDc_, ta);

  TextOutA(memDc_, static_cast<int>(std::round(x)), static_cast<int>(std::round(y)), text.c_str(), static_cast<int>(text.size()));
  SelectObject(memDc_, oldF);
}

void Renderer::drawWrappedText(const std::string& text, float x, float y, float maxW, float lineHeight, int fontSize, bool bold, Color c) {
  std::istringstream pstream(text);
  std::string para;
  float cy = y;
  while (std::getline(pstream, para, '\n')) {
    std::istringstream wstream(para);
    std::string word;
    std::string line;
    while (wstream >> word) {
      std::string test = line.empty() ? word : (line + " " + word);
      if (measureTextWidth(test, fontSize, bold) > static_cast<int>(maxW) && !line.empty()) {
        drawText(line, x, cy, fontSize, bold, c, TextAlign::Left);
        line = word;
        cy += lineHeight;
      } else {
        line = test;
      }
    }
    if (!line.empty()) {
      drawText(line, x, cy, fontSize, bold, c, TextAlign::Left);
      cy += lineHeight;
    }
  }
}

} // namespace underfall
