#include "game.hpp"
#include <windows.h>
#include <windowsx.h>
#include <chrono>
#include <cstdlib>
#include <ctime>
#include <memory>

namespace {
std::unique_ptr<underfall::Game> g_game;
std::string g_lastTitle;

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
  switch (msg) {
    case WM_KEYDOWN: {
      bool wasDown = (lp & (1LL << 30)) != 0;
      if (!wasDown && g_game) {
        g_game->onKeyDown(static_cast<int>(wp));
      }
      return 0;
    }
    case WM_KEYUP:
      if (g_game) g_game->onKeyUp(static_cast<int>(wp));
      return 0;
    case WM_LBUTTONDOWN:
      if (g_game) {
        RECT rc{};
        GetClientRect(hwnd, &rc);
        float w = static_cast<float>(rc.right - rc.left);
        float h = static_cast<float>(rc.bottom - rc.top);
        if (w > 0 && h > 0) {
          float cx = (static_cast<float>(GET_X_LPARAM(lp)) / w) * underfall::Renderer::WIDTH;
          float cy = (static_cast<float>(GET_Y_LPARAM(lp)) / h) * underfall::Renderer::HEIGHT;
          g_game->onClick(cx, cy);
        }
      }
      return 0;
    case WM_ERASEBKGND:
      return 1;
    case WM_PAINT: {
      PAINTSTRUCT ps;
      HDC hdc = BeginPaint(hwnd, &ps);
      RECT rc{};
      GetClientRect(hwnd, &rc);
      if (g_game) {
        g_game->present(hdc, rc.right - rc.left, rc.bottom - rc.top);
      }
      EndPaint(hwnd, &ps);
      return 0;
    }
    case WM_DESTROY:
      PostQuitMessage(0);
      return 0;
  }
  return DefWindowProcA(hwnd, msg, wp, lp);
}
} // namespace

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE, LPSTR, int nCmdShow) {
  std::srand(static_cast<unsigned int>(std::time(nullptr)));

  const char* CLASS_NAME = "UnderfallWindowClass";
  WNDCLASSEXA wc{};
  wc.cbSize = sizeof(wc);
  wc.style = CS_HREDRAW | CS_VREDRAW;
  wc.lpfnWndProc = WndProc;
  wc.hInstance = hInst;
  wc.hCursor = LoadCursorA(nullptr, IDC_ARROW);
  wc.hbrBackground = static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
  wc.lpszClassName = CLASS_NAME;
  RegisterClassExA(&wc);

  RECT rect{0, 0, underfall::Renderer::WIDTH, underfall::Renderer::HEIGHT};
  DWORD style = WS_OVERLAPPEDWINDOW;
  AdjustWindowRect(&rect, style, FALSE);

  HWND hwnd = CreateWindowExA(
      0, CLASS_NAME, "UNDERFALL", style,
      CW_USEDEFAULT, CW_USEDEFAULT,
      rect.right - rect.left, rect.bottom - rect.top,
      nullptr, nullptr, hInst, nullptr);

  if (!hwnd) return 1;

  g_game = std::make_unique<underfall::Game>(hwnd);
  ShowWindow(hwnd, nCmdShow);
  UpdateWindow(hwnd);

  auto lastTime = std::chrono::steady_clock::now();
  MSG msg{};
  bool running = true;
  while (running) {
    while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
      if (msg.message == WM_QUIT) {
        running = false;
        break;
      }
      TranslateMessage(&msg);
      DispatchMessageA(&msg);
    }
    if (!running) break;

    auto now = std::chrono::steady_clock::now();
    float dt = std::chrono::duration<float>(now - lastTime).count();
    lastTime = now;
    if (dt > 0.05f) dt = 0.05f;

    g_game->update(dt);
    g_game->render();

    std::string title = g_game->getWindowTitle();
    if (title != g_lastTitle) {
      g_lastTitle = title;
      SetWindowTextA(hwnd, title.c_str());
    }

    HDC hdc = GetDC(hwnd);
    RECT rc{};
    GetClientRect(hwnd, &rc);
    g_game->present(hdc, rc.right - rc.left, rc.bottom - rc.top);
    ReleaseDC(hwnd, hdc);

    Sleep(14);
  }

  g_game.reset();
  return 0;
}
