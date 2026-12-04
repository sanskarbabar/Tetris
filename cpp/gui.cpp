#ifndef UNICODE
#define UNICODE
#endif
#define _UNICODE

#include <windows.h>
#include <windowsx.h>
#include <sstream>
#include <string>

#include "game.hpp"

using namespace tetris;

namespace {

constexpr int kWindowWidth = 760;
constexpr int kWindowHeight = 680;
constexpr int kBoardX = 240;
constexpr int kBoardY = 100;
constexpr int kCellSize = 25;
constexpr int kVisibleRows = 20;
constexpr UINT_PTR kGravityTimerId = 1;

constexpr int kButtonX = 35;
constexpr int kButtonWidth = 165;
constexpr int kButtonHeight = 34;
constexpr int kPauseButtonY = 380;
constexpr int kRestartButtonY = 425;

namespace theme {
const COLORREF kBg = RGB(12, 16, 30);
const COLORREF kPanel = RGB(23, 29, 47);
const COLORREF kBoardFrame = RGB(36, 46, 65);
const COLORREF kBoardBg = RGB(15, 22, 36);
const COLORREF kGridCell = RGB(21, 29, 45);
const COLORREF kMuted = RGB(143, 155, 181);
const COLORREF kWhite = RGB(238, 243, 255);
const COLORREF kAccent = RGB(100, 220, 231);
const COLORREF kGhostBorder = RGB(47, 64, 78);
const COLORREF kGhostInner = RGB(17, 25, 39);
const COLORREF kBlockHighlight = RGB(220, 238, 245);
const COLORREF kButtonPrimary = RGB(59, 134, 150);
const COLORREF kButtonSecondary = RGB(40, 49, 70);
const COLORREF kOverlayBg = RGB(34, 43, 62);

const COLORREF kPieceColors[] = {
    RGB(0, 0, 0),       // Empty
    RGB(65, 210, 230),  // I
    RGB(248, 207, 68),  // O
    RGB(174, 109, 236), // T
    RGB(79, 207, 145),  // S
    RGB(239, 103, 121), // Z
    RGB(94, 140, 239),  // J
    RGB(250, 168, 86),  // L
};
} // namespace theme

Game g_game;

std::wstring toWStr(int value) {
    std::wostringstream oss;
    oss << value;
    return oss.str();
}

void drawRect(HDC dc, int x, int y, int width, int height, COLORREF color) {
    HBRUSH brush = CreateSolidBrush(color);
    RECT rect{x, y, x + width, y + height};
    FillRect(dc, &rect, brush);
    DeleteObject(brush);
}

void drawText(HDC dc,
              int x,
              int y,
              const std::wstring& str,
              int size,
              COLORREF color,
              int weight = FW_NORMAL) {
    HFONT font = CreateFontW(
        -size, 0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
    HGDIOBJ oldFont = SelectObject(dc, font);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, color);
    TextOutW(dc, x, y, str.c_str(), static_cast<int>(str.size()));
    SelectObject(dc, oldFont);
    DeleteObject(font);
}

void drawBlock(HDC dc, int x, int y, int size, int pieceType, bool isGhost = false) {
    if (isGhost) {
        drawRect(dc, x + 2, y + 2, size - 4, size - 4, theme::kGhostBorder);
        drawRect(dc, x + 5, y + 5, size - 10, size - 10, theme::kGhostInner);
        return;
    }
    const COLORREF color = theme::kPieceColors[pieceType + 1];
    drawRect(dc, x + 1, y + 1, size - 2, size - 2, color);
    drawRect(dc, x + 3, y + 3, size - 6, 3, theme::kBlockHighlight);
}

void drawMiniPiece(HDC dc, int pieceType, int x, int y) {
    if (pieceType < 0) {
        drawText(dc, x + 20, y + 10, L"\u2014", 20, theme::kMuted);
        return;
    }
    constexpr int kMiniCell = 15;
    for (const auto& cell : shapes[pieceType][0]) {
        drawBlock(dc, x + cell[0] * kMiniCell, y + cell[1] * kMiniCell, kMiniCell, pieceType);
    }
}

void drawButton(HDC dc, int x, int y, int width, const wchar_t* label, bool primary = false) {
    const COLORREF fill = primary ? theme::kButtonPrimary : theme::kButtonSecondary;
    drawRect(dc, x, y, width, kButtonHeight, fill);
    drawText(dc, x + 12, y + 7, label, 15, theme::kWhite, FW_SEMIBOLD);
}

void drawPlayfield(HDC dc) {
    drawRect(dc, 225, 85, 280, 530, theme::kBoardFrame);
    drawRect(dc, kBoardX, kBoardY, W * kCellSize, kVisibleRows * kCellSize, theme::kBoardBg);

    for (int y = 0; y < kVisibleRows; ++y) {
        for (int x = 0; x < W; ++x) {
            const int px = kBoardX + x * kCellSize;
            const int py = kBoardY + y * kCellSize;
            drawRect(dc, px, py, kCellSize - 1, kCellSize - 1, theme::kGridCell);

            const int cellValue = g_game.s.board[y + Hidden][x];
            if (cellValue != 0) {
                drawBlock(dc, px, py, kCellSize, cellValue - 1);
            }
        }
    }

    if (g_game.s.over) {
        return;
    }

    // Draw ghost landing preview first, then active piece on top.
    const int ghostY = g_game.ghost();
    const Piece& active = g_game.s.active;
    for (const auto& cell : shapes[active.type][active.rot]) {
        const int x = active.x + cell[0];
        const int y = ghostY + cell[1] - Hidden;
        if (y >= 0 && y < kVisibleRows) {
            drawBlock(dc, kBoardX + x * kCellSize, kBoardY + y * kCellSize, kCellSize, active.type, true);
        }
    }
    for (const auto& cell : shapes[active.type][active.rot]) {
        const int x = active.x + cell[0];
        const int y = active.y + cell[1] - Hidden;
        if (y >= 0 && y < kVisibleRows) {
            drawBlock(dc, kBoardX + x * kCellSize, kBoardY + y * kCellSize, kCellSize, active.type);
        }
    }
}

void drawSidePanels(HDC dc) {
    // Left column: Hold, Score/Lines/Level, Buttons
    drawRect(dc, 35, 100, 165, 100, theme::kPanel);
    drawText(dc, 50, 112, L"HOLD", 13, theme::kMuted, FW_BOLD);
    drawMiniPiece(dc, g_game.s.hold, 85, 148);

    drawRect(dc, 35, 215, 165, 145, theme::kPanel);
    drawText(dc, 50, 228, L"SCORE", 13, theme::kMuted, FW_BOLD);
    drawText(dc, 50, 250, toWStr(g_game.s.score), 27, theme::kWhite, FW_BOLD);
    drawText(dc, 50, 300, L"LINES  " + toWStr(g_game.s.lines), 14, theme::kMuted);
    drawText(dc, 50, 326, L"LEVEL  " + toWStr(g_game.s.level), 14, theme::kMuted);

    drawButton(dc, kButtonX, kPauseButtonY, kButtonWidth,
               g_game.s.paused ? L"Resume  [P]" : L"Pause  [P]");
    drawButton(dc, kButtonX, kRestartButtonY, kButtonWidth, L"Restart  [R]", true);

    // Right column: Next Up queue and Controls legend
    drawRect(dc, 530, 100, 195, 240, theme::kPanel);
    drawText(dc, 545, 112, L"NEXT UP", 13, theme::kMuted, FW_BOLD);
    for (int i = 0; i < 5; ++i) {
        drawMiniPiece(dc, g_game.s.queue[i], 590, 145 + i * 37);
    }

    drawRect(dc, 530, 355, 195, 200, theme::kPanel);
    drawText(dc, 545, 367, L"CONTROLS", 13, theme::kMuted, FW_BOLD);
    drawText(dc, 545, 393, L"\u2190 \u2192   Move", 14, theme::kWhite);
    drawText(dc, 545, 417, L"\u2191 / X   Rotate", 14, theme::kWhite);
    drawText(dc, 545, 441, L"\u2193         Soft drop", 14, theme::kWhite);
    drawText(dc, 545, 465, L"SPACE  Hard drop", 14, theme::kWhite);
    drawText(dc, 545, 489, L"C  Hold    U  Undo", 14, theme::kWhite);
    drawText(dc, 545, 513, L"P  Pause   R  Restart", 14, theme::kWhite);
}

void drawStatusOverlay(HDC dc) {
    if (!g_game.s.paused && !g_game.s.over) {
        return;
    }
    drawRect(dc, 245, 295, 240, 100, theme::kOverlayBg);
    drawText(dc, 285, 313,
             g_game.s.over ? L"GAME OVER" : L"PAUSED",
             23, theme::kWhite, FW_BOLD);
    drawText(dc, 260, 350,
             g_game.s.over ? L"R: restart   U: undo" : L"Press P to resume",
             14, theme::kMuted);
}

void drawFrame(HDC dc) {
    drawRect(dc, 0, 0, kWindowWidth, kWindowHeight, theme::kBg);
    drawText(dc, 35, 25, L"BLOCK / C++", 25, theme::kWhite, FW_BOLD);
    drawText(dc, 36, 58, L"A CLASSIC, REBUILT", 11, theme::kAccent, FW_BOLD);

    drawPlayfield(dc);
    drawSidePanels(dc);
    drawStatusOverlay(dc);

    drawText(dc, 240, 625, L"STACK SMART. PLAY ON.", 12, theme::kMuted, FW_BOLD);
}

void resetGravityTimer(HWND hwnd) {
    SetTimer(hwnd, kGravityTimerId, g_game.gravity(), nullptr);
}

void togglePause(HWND hwnd) {
    if (g_game.s.over) {
        return;
    }
    g_game.s.paused = !g_game.s.paused;
    if (!g_game.s.paused) {
        resetGravityTimer(hwnd);
    }
}

void restartGame(HWND hwnd) {
    g_game = Game();
    resetGravityTimer(hwnd);
}

void handleKeyDown(HWND hwnd, WPARAM key) {
    const int prevLevel = g_game.s.level;

    switch (key) {
    case VK_LEFT:
    case 'A':
        g_game.move(-1);
        break;
    case VK_RIGHT:
    case 'D':
        g_game.move(1);
        break;
    case VK_DOWN:
    case 'S':
        g_game.tick(true);
        break;
    case VK_UP:
    case 'X':
        g_game.rotate(1);
        break;
    case 'Z':
        g_game.rotate(-1);
        break;
    case VK_SPACE:
        g_game.drop();
        break;
    case 'C':
    case VK_SHIFT:
        g_game.hold();
        break;
    case 'U':
        g_game.undo();
        resetGravityTimer(hwnd);
        break;
    case 'P':
    case VK_ESCAPE:
        togglePause(hwnd);
        break;
    case 'R':
        restartGame(hwnd);
        break;
    default:
        break;
    }

    if (g_game.s.level != prevLevel) {
        resetGravityTimer(hwnd);
    }
    InvalidateRect(hwnd, nullptr, FALSE);
}

void handleLeftClick(HWND hwnd, LPARAM lParam) {
    const int x = GET_X_LPARAM(lParam);
    const int y = GET_Y_LPARAM(lParam);

    const bool insideButtonColumn = (x >= kButtonX && x < kButtonX + kButtonWidth);
    if (insideButtonColumn && y >= kPauseButtonY && y < kPauseButtonY + kButtonHeight) {
        togglePause(hwnd);
    } else if (insideButtonColumn && y >= kRestartButtonY && y < kRestartButtonY + kButtonHeight) {
        restartGame(hwnd);
    }

    InvalidateRect(hwnd, nullptr, FALSE);
}

void handlePaint(HWND hwnd) {
    PAINTSTRUCT ps{};
    HDC screenDc = BeginPaint(hwnd, &ps);
    HDC memoryDc = CreateCompatibleDC(screenDc);
    HBITMAP backBuffer = CreateCompatibleBitmap(screenDc, kWindowWidth, kWindowHeight);
    HGDIOBJ oldBitmap = SelectObject(memoryDc, backBuffer);

    drawFrame(memoryDc);
    BitBlt(screenDc, 0, 0, kWindowWidth, kWindowHeight, memoryDc, 0, 0, SRCCOPY);

    SelectObject(memoryDc, oldBitmap);
    DeleteObject(backBuffer);
    DeleteDC(memoryDc);
    EndPaint(hwnd, &ps);
}

LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_CREATE:
        resetGravityTimer(hwnd);
        return 0;

    case WM_TIMER:
        if (wParam == kGravityTimerId && !g_game.s.paused && !g_game.s.over) {
            const int prevLevel = g_game.s.level;
            g_game.tick();
            if (g_game.s.level != prevLevel) {
                resetGravityTimer(hwnd);
            }
            InvalidateRect(hwnd, nullptr, FALSE);
        }
        return 0;

    case WM_KEYDOWN:
        handleKeyDown(hwnd, wParam);
        return 0;

    case WM_LBUTTONDOWN:
        handleLeftClick(hwnd, lParam);
        return 0;

    case WM_ERASEBKGND:
        return 1; // Suppress background erase; WM_PAINT draws a full off-screen buffer.

    case WM_PAINT:
        handlePaint(hwnd);
        return 0;

    case WM_DESTROY:
        KillTimer(hwnd, kGravityTimerId);
        PostQuitMessage(0);
        return 0;

    default:
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
}

} // namespace

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int showCmd) {
    WNDCLASSW wc{};
    wc.lpfnWndProc = windowProc;
    wc.hInstance = instance;
    wc.lpszClassName = L"TetrisCppWindow";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);

    if (!RegisterClassW(&wc)) {
        return 1;
    }

    const DWORD windowStyle = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rect{0, 0, kWindowWidth, kWindowHeight};
    AdjustWindowRect(&rect, windowStyle, FALSE);

    HWND hwnd = CreateWindowW(
        wc.lpszClassName,
        L"Tetris C++",
        windowStyle,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        rect.right - rect.left,
        rect.bottom - rect.top,
        nullptr,
        nullptr,
        instance,
        nullptr);

    if (!hwnd) {
        return 1;
    }

    ShowWindow(hwnd, showCmd ? showCmd : SW_SHOWNORMAL);
    UpdateWindow(hwnd);
    SetForegroundWindow(hwnd);

    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}
