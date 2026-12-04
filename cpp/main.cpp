#include "game.hpp"

#include <cctype>
#include <chrono>
#include <cstdlib>
#include <iostream>

#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#else
#include <sys/select.h>
#include <termios.h>
#include <thread>
#include <unistd.h>
#endif

using namespace tetris;

namespace {

enum KeyCode {
    kKeyUp = 256 + 72,
    kKeyLeft = 256 + 75,
    kKeyRight = 256 + 77,
    kKeyDown = 256 + 80,
};

#ifdef _WIN32

struct ConsoleSession {
    HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);
    CONSOLE_CURSOR_INFO previousCursor{};

    ConsoleSession() {
        GetConsoleCursorInfo(handle, &previousCursor);
        CONSOLE_CURSOR_INFO hidden = previousCursor;
        hidden.bVisible = FALSE;
        SetConsoleCursorInfo(handle, &hidden);
        std::system("cls");
    }

    ~ConsoleSession() {
        SetConsoleCursorInfo(handle, &previousCursor);
        std::cout << "\n";
    }
};

int readKey() {
    if (!_kbhit()) {
        return -1;
    }
    const int ch = _getch();
    if (ch == 0 || ch == 224) {
        return 256 + _getch();
    }
    return std::tolower(ch);
}

void moveCursorHome() {
    HANDLE handle = GetStdHandle(STD_OUTPUT_HANDLE);
    COORD origin{0, 0};
    SetConsoleCursorPosition(handle, origin);
}

void sleepMs(int ms) {
    Sleep(static_cast<DWORD>(ms));
}

#else

struct ConsoleSession {
    termios previous{};

    ConsoleSession() {
        tcgetattr(STDIN_FILENO, &previous);
        termios raw = previous;
        raw.c_lflag &= ~(ICANON | ECHO);
        raw.c_cc[VMIN] = 0;
        raw.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSANOW, &raw);
        std::cout << "\033[2J\033[?25l";
    }

    ~ConsoleSession() {
        tcsetattr(STDIN_FILENO, TCSANOW, &previous);
        std::cout << "\033[?25h\n";
    }
};

int readKey() {
    fd_set set;
    FD_ZERO(&set);
    FD_SET(STDIN_FILENO, &set);
    timeval timeout{0, 0};
    if (select(STDIN_FILENO + 1, &set, nullptr, nullptr, &timeout) <= 0) {
        return -1;
    }

    unsigned char ch = 0;
    if (read(STDIN_FILENO, &ch, 1) != 1) {
        return -1;
    }
    if (ch == 27) {
        char seq[2]{};
        if (read(STDIN_FILENO, &seq[0], 1) == 1 && seq[0] == '[' &&
            read(STDIN_FILENO, &seq[1], 1) == 1) {
            if (seq[1] == 'A') return kKeyUp;
            if (seq[1] == 'B') return kKeyDown;
            if (seq[1] == 'C') return kKeyRight;
            if (seq[1] == 'D') return kKeyLeft;
        }
        return 'p';
    }
    return std::tolower(ch);
}

void moveCursorHome() {
    std::cout << "\033[H";
}

void sleepMs(int ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

#endif

Board buildDisplayBoard(const Game& game) {
    Board display = game.s.board;
    if (game.s.over) {
        return display;
    }

    // Stamp ghost piece (-1) first, then active piece on top.
    const int ghostY = game.ghost();
    const Piece& active = game.s.active;
    for (const auto& cell : shapes[active.type][active.rot]) {
        const int x = active.x + cell[0];
        const int y = ghostY + cell[1];
        if (y >= 0 && y < H && display[y][x] == 0) {
            display[y][x] = -1;
        }
    }
    for (const auto& cell : shapes[active.type][active.rot]) {
        const int x = active.x + cell[0];
        const int y = active.y + cell[1];
        if (y >= 0 && y < H) {
            display[y][x] = active.type + 1;
        }
    }
    return display;
}

void renderSideInfo(const Game& game, int visibleRow) {
    if (visibleRow == 1) {
        std::cout << "  Score: " << game.s.score << "          ";
    } else if (visibleRow == 2) {
        std::cout << "  Lines: " << game.s.lines << "          ";
    } else if (visibleRow == 3) {
        std::cout << "  Level: " << game.s.level << "          ";
    } else if (visibleRow == 5) {
        const char heldChar = (game.s.hold < 0) ? '-' : names[game.s.hold];
        std::cout << "  Hold: " << heldChar << "          ";
    } else if (visibleRow == 7) {
        std::cout << "  Next: ";
        for (int i = 0; i < 5; ++i) {
            std::cout << names[game.s.queue[i]] << ' ';
        }
    }
}

void render(const Game& game) {
    moveCursorHome();
    const Board display = buildDisplayBoard(game);

    std::cout << "  TETRIS C++                         \n"
              << "  +--------------------+             \n";

    for (int y = Hidden; y < H; ++y) {
        std::cout << "  |";
        for (int x = 0; x < W; ++x) {
            const int value = display[y][x];
            std::cout << (value == -1 ? ".." : (value != 0 ? "[]" : "  "));
        }
        std::cout << "|";
        renderSideInfo(game, y - Hidden);
        std::cout << "             \n";
    }

    std::cout << "  +--------------------+                  \n"
              << "  Arrows: move/drop   Up/X: rotate        \n"
              << "  Z: rotate back  Space: hard drop         \n"
              << "  C: hold  U: undo  P: pause  R: restart  Q: quit\n";

    if (game.s.over) {
        std::cout << "  GAME OVER - R to restart, U to undo     ";
    } else if (game.s.paused) {
        std::cout << "  PAUSED                                  ";
    } else {
        std::cout << "                                          ";
    }
    std::cout << "\n" << std::flush;
}

} // namespace

int main() {
#ifndef _WIN32
    if (!isatty(STDIN_FILENO)) {
        std::cerr << "Run this game in a terminal.\n";
        return 1;
    }
#endif

    ConsoleSession console;
    Game game;
    auto lastGravity = std::chrono::steady_clock::now();
    bool running = true;

    render(game);

    while (running) {
        const int key = readKey();
        bool dirty = (key != -1);

        switch (key) {
        case kKeyLeft:
        case 'a':
            game.move(-1);
            break;
        case kKeyRight:
        case 'd':
            game.move(1);
            break;
        case kKeyDown:
        case 's':
            game.tick(true);
            break;
        case kKeyUp:
        case 'x':
            game.rotate(1);
            break;
        case 'z':
            game.rotate(-1);
            break;
        case ' ':
            game.drop();
            break;
        case 'c':
            game.hold();
            break;
        case 'u':
            game.undo();
            break;
        case 27:
        case 'p':
            if (!game.s.over) {
                game.s.paused = !game.s.paused;
            }
            lastGravity = std::chrono::steady_clock::now();
            break;
        case 'r':
            game = Game();
            lastGravity = std::chrono::steady_clock::now();
            break;
        case 'q':
            running = false;
            break;
        default:
            break;
        }

        const auto now = std::chrono::steady_clock::now();
        const auto elapsedMs =
            std::chrono::duration_cast<std::chrono::milliseconds>(now - lastGravity).count();
        if (!game.s.paused && !game.s.over && elapsedMs >= game.gravity()) {
            game.tick();
            lastGravity = now;
            dirty = true;
        }

        if (dirty && running) {
            render(game);
        }
        sleepMs(10);
    }

    return 0;
}
