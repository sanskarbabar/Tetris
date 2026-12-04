#pragma once

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <deque>
#include <random>
#include <vector>

namespace tetris {

constexpr int W = 10;
constexpr int H = 24;
constexpr int Hidden = 4;
constexpr std::size_t kMaxHistory = 100;

using Cell = std::array<int, 2>;
using Shape = std::array<Cell, 4>;
using Board = std::array<std::array<int, W>, H>;

// Four rotation states (0=spawn, 1=R, 2=2, 3=L) for each of the 7 tetrominoes: I, O, T, S, Z, J, L.
static const Shape shapes[7][4] = {
    // I
    {{{{0, 1}, {1, 1}, {2, 1}, {3, 1}}},
     {{{2, 0}, {2, 1}, {2, 2}, {2, 3}}},
     {{{0, 2}, {1, 2}, {2, 2}, {3, 2}}},
     {{{1, 0}, {1, 1}, {1, 2}, {1, 3}}}},
    // O
    {{{{1, 0}, {2, 0}, {1, 1}, {2, 1}}},
     {{{1, 0}, {2, 0}, {1, 1}, {2, 1}}},
     {{{1, 0}, {2, 0}, {1, 1}, {2, 1}}},
     {{{1, 0}, {2, 0}, {1, 1}, {2, 1}}}},
    // T
    {{{{1, 0}, {0, 1}, {1, 1}, {2, 1}}},
     {{{1, 0}, {1, 1}, {2, 1}, {1, 2}}},
     {{{0, 1}, {1, 1}, {2, 1}, {1, 2}}},
     {{{1, 0}, {0, 1}, {1, 1}, {1, 2}}}},
    // S
    {{{{1, 0}, {2, 0}, {0, 1}, {1, 1}}},
     {{{1, 0}, {1, 1}, {2, 1}, {2, 2}}},
     {{{1, 1}, {2, 1}, {0, 2}, {1, 2}}},
     {{{0, 0}, {0, 1}, {1, 1}, {1, 2}}}},
    // Z
    {{{{0, 0}, {1, 0}, {1, 1}, {2, 1}}},
     {{{2, 0}, {1, 1}, {2, 1}, {1, 2}}},
     {{{0, 1}, {1, 1}, {1, 2}, {2, 2}}},
     {{{1, 0}, {0, 1}, {1, 1}, {0, 2}}}},
    // J
    {{{{0, 0}, {0, 1}, {1, 1}, {2, 1}}},
     {{{1, 0}, {2, 0}, {1, 1}, {1, 2}}},
     {{{0, 1}, {1, 1}, {2, 1}, {2, 2}}},
     {{{1, 0}, {1, 1}, {0, 2}, {1, 2}}}},
    // L
    {{{{2, 0}, {0, 1}, {1, 1}, {2, 1}}},
     {{{1, 0}, {1, 1}, {1, 2}, {2, 2}}},
     {{{0, 1}, {1, 1}, {2, 1}, {0, 2}}},
     {{{0, 0}, {1, 0}, {1, 1}, {1, 2}}}},
};

static constexpr char names[] = "IOTSZJL";

struct Piece {
    int type = 0;
    int rot = 0;
    int x = 3;
    int y = 2;
};

struct State {
    Board board{};
    Piece active{};
    std::deque<int> queue;
    std::mt19937 rng;

    int hold = -1;
    int score = 0;
    int lines = 0;
    int level = 1;
    int combo = -1;

    bool canHold = true;
    bool backToBack = false;
    bool over = false;
    bool paused = false;

    explicit State(unsigned seed) : rng(seed) {}
};

inline unsigned defaultSeed() {
    auto now = static_cast<unsigned>(
        std::chrono::high_resolution_clock::now().time_since_epoch().count());
    return static_cast<unsigned>(std::random_device{}() ^ now);
}

class Game {
public:
    State s;
    std::vector<State> history;

    explicit Game(unsigned seed = defaultSeed()) : s(seed) {
        spawn();
    }

    // Ensures at least one full 7-bag remains in the preview queue.
    void fill() {
        while (s.queue.size() < 7) {
            std::array<int, 7> bag{{0, 1, 2, 3, 4, 5, 6}};
            std::shuffle(bag.begin(), bag.end(), s.rng);
            for (int pieceType : bag) {
                s.queue.push_back(pieceType);
            }
        }
    }

    // Checks whether all 4 cells of piece `p` fit within bounds and empty cells.
    bool valid(Piece p) const {
        for (const auto& cell : shapes[p.type][p.rot]) {
            const int x = p.x + cell[0];
            const int y = p.y + cell[1];
            if (x < 0 || x >= W || y >= H) {
                return false;
            }
            if (y >= 0 && s.board[y][x] != 0) {
                return false;
            }
        }
        return true;
    }

    void spawn() {
        fill();
        s.active = Piece{s.queue.front(), 0, 3, 2};
        s.queue.pop_front();
        fill();
        s.canHold = true;
        if (!valid(s.active)) {
            s.over = true;
        }
    }

    // Returns the lowest valid Y coordinate for the active piece.
    int ghost() const {
        Piece p = s.active;
        while (valid(Piece{p.type, p.rot, p.x, p.y + 1})) {
            ++p.y;
        }
        return p.y;
    }

    // Saves a snapshot before hard-drop or hold so Undo cannot reroll RNG.
    void snapshot() {
        if (history.size() == kMaxHistory) {
            history.erase(history.begin());
        }
        history.push_back(s);
    }

    void undo() {
        if (history.empty()) {
            return;
        }
        s = history.back();
        history.pop_back();
        s.paused = false;
    }

    void move(int dx) {
        if (s.over || s.paused) {
            return;
        }
        Piece candidate = s.active;
        candidate.x += dx;
        if (valid(candidate)) {
            s.active = candidate;
        }
    }

    // Rotates using Super Rotation System (SRS) wall kicks (`dir`: +1 CW, -1 CCW).
    void rotate(int dir) {
        if (s.over || s.paused || s.active.type == 1) { // O-piece does not rotate.
            return;
        }

        // Screen-space kick tables ordered by transition:
        // 0:0->1, 1:1->0, 2:1->2, 3:2->1, 4:2->3, 5:3->2, 6:3->0, 7:0->3.
        static const Cell kNormalKicks[8][5] = {
            {{0, 0}, {-1, 0}, {-1, -1}, {0, 2}, {-1, 2}},
            {{0, 0}, {1, 0},  {1, 1},   {0, -2}, {1, -2}},
            {{0, 0}, {1, 0},  {1, 1},   {0, -2}, {1, -2}},
            {{0, 0}, {-1, 0}, {-1, -1}, {0, 2}, {-1, 2}},
            {{0, 0}, {1, 0},  {1, -1},  {0, 2}, {1, 2}},
            {{0, 0}, {-1, 0}, {-1, 1},  {0, -2}, {-1, -2}},
            {{0, 0}, {-1, 0}, {-1, 1},  {0, -2}, {-1, -2}},
            {{0, 0}, {1, 0},  {1, -1},  {0, 2}, {1, 2}},
        };
        static const Cell kIKicks[8][5] = {
            {{0, 0}, {-2, 0}, {1, 0},  {-2, 1},  {1, -2}},
            {{0, 0}, {2, 0},  {-1, 0}, {2, -1},  {-1, 2}},
            {{0, 0}, {-1, 0}, {2, 0},  {-1, -2}, {2, 1}},
            {{0, 0}, {1, 0},  {-2, 0}, {1, 2},   {-2, -1}},
            {{0, 0}, {2, 0},  {-1, 0}, {2, -1},  {-1, 2}},
            {{0, 0}, {-2, 0}, {1, 0},  {-2, 1},  {1, -2}},
            {{0, 0}, {1, 0},  {-2, 0}, {1, 2},   {-2, -1}},
            {{0, 0}, {-1, 0}, {2, 0},  {-1, -2}, {2, 1}},
        };

        const int from = s.active.rot;
        const int to = (from + dir + 4) % 4;
        const int transition =
            (from == 0) ? (to == 1 ? 0 : 7) :
            (from == 1) ? (to == 0 ? 1 : 2) :
            (from == 2) ? (to == 1 ? 3 : 4) :
                          (to == 2 ? 5 : 6);

        const auto& kicks = (s.active.type == 0) ? kIKicks[transition] : kNormalKicks[transition];
        for (const auto& offset : kicks) {
            Piece candidate = s.active;
            candidate.rot = to;
            candidate.x += offset[0];
            candidate.y += offset[1];
            if (valid(candidate)) {
                s.active = candidate;
                return;
            }
        }
    }

    void lock() {
        if (!placeActivePiece()) {
            s.over = true;
            return;
        }
        const int cleared = clearFullLines();
        applyLineClearScore(cleared);
        spawn();
    }

    void tick(bool softDrop = false) {
        if (s.over || s.paused) {
            return;
        }
        Piece candidate = s.active;
        ++candidate.y;
        if (valid(candidate)) {
            s.active = candidate;
            if (softDrop) {
                ++s.score;
            }
        } else {
            lock();
        }
    }

    void drop() {
        if (s.over || s.paused) {
            return;
        }
        snapshot();
        const int landingY = ghost();
        s.score += 2 * (landingY - s.active.y);
        s.active.y = landingY;
        lock();
    }

    void hold() {
        if (s.over || s.paused || !s.canHold) {
            return;
        }
        snapshot();
        const int previousType = s.active.type;
        if (s.hold < 0) {
            spawn();
        } else {
            s.active = Piece{s.hold, 0, 3, 2};
            if (!valid(s.active)) {
                s.over = true;
            }
        }
        s.hold = previousType;
        s.canHold = false;
    }

    // Returns the gravity interval in milliseconds for the current level.
    int gravity() const {
        const double base = std::max(0.1, 0.8 - (s.level - 1) * 0.007);
        const int ms = static_cast<int>(std::pow(base, s.level - 1) * 1000.0);
        return std::max(40, ms);
    }

private:
    bool placeActivePiece() {
        for (const auto& cell : shapes[s.active.type][s.active.rot]) {
            const int x = s.active.x + cell[0];
            const int y = s.active.y + cell[1];
            if (y < 0) {
                return false;
            }
            s.board[y][x] = s.active.type + 1;
        }
        return true;
    }

    // Compacts non-full rows downward in a single bottom-up pass.
    int clearFullLines() {
        int cleared = 0;
        int writeRow = H - 1;
        for (int y = H - 1; y >= 0; --y) {
            const bool full = std::all_of(
                s.board[y].begin(), s.board[y].end(), [](int v) { return v != 0; });
            if (full) {
                ++cleared;
            } else {
                s.board[writeRow--] = s.board[y];
            }
        }
        while (writeRow >= 0) {
            s.board[writeRow--].fill(0);
        }
        return cleared;
    }

    void applyLineClearScore(int cleared) {
        if (cleared == 0) {
            s.combo = -1;
            return;
        }

        static constexpr int kLinePoints[] = {0, 100, 300, 500, 800};
        ++s.combo;
        s.lines += cleared;
        s.level = 1 + s.lines / 10;

        int points = kLinePoints[std::min(cleared, 4)] * s.level;
        if (cleared == 4 && s.backToBack) {
            points = points * 3 / 2;
        }
        s.backToBack = (cleared == 4);

        if (s.combo > 0) {
            points += 50 * s.combo * s.level;
        }
        s.score += points;
    }
};

} // namespace tetris
