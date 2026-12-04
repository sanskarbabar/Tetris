#include "game.hpp"

#include <cassert>
#include <iostream>
#include <set>

using namespace tetris;

namespace {

void testSevenBag() {
    Game game(42);
    std::set<int> bag{game.s.active.type};
    for (int i = 0; i < 6; ++i) {
        bag.insert(game.s.queue[i]);
    }
    assert(bag.size() == 7);
}

void testBoundaryCollisions() {
    Game game(42);
    assert(!game.valid(Piece{0, 0, -1, 5}));
    assert(!game.valid(Piece{0, 0, 3, H - 1}));
}

void testDropAndUndo() {
    Game game(42);
    const State before = game.s;

    game.drop();
    assert(game.s.score > 0);

    game.undo();
    assert(game.s.board == before.board);
    assert(game.s.active.type == before.active.type);
    assert(game.s.queue == before.queue);
    assert(game.s.score == before.score);
}

void testHoldAndUndo() {
    Game game(42);
    const int originalType = game.s.active.type;

    game.hold();
    assert(game.s.hold == originalType);
    assert(!game.s.canHold);

    // Second consecutive hold in the same turn must be ignored.
    const Piece heldPiece = game.s.active;
    game.hold();
    assert(game.s.active.type == heldPiece.type);

    game.undo();
    assert(game.s.active.type == originalType);
    assert(game.s.hold == -1);
}

void testLineClearAndScoring() {
    Game game(1);
    game.s.board[H - 1].fill(1);
    game.s.board[H - 1][4] = 0;
    game.s.board[H - 1][5] = 0;
    game.s.active = Piece{1, 0, 3, H - 2}; // O-piece fills columns 4 and 5 on bottom row.

    game.lock();
    assert(game.s.lines == 1);
    assert(game.s.score == 100);
}

void testRotationAndBack() {
    Game game(2);
    game.s.active = Piece{2, 0, 3, 5}; // T-piece

    game.rotate(1);
    assert(game.s.active.rot == 1);

    game.rotate(-1);
    assert(game.s.active.rot == 0);
}

} // namespace

int main() {
    testSevenBag();
    testBoundaryCollisions();
    testDropAndUndo();
    testHoldAndUndo();
    testLineClearAndScoring();
    testRotationAndBack();

    std::cout << "All C++ game tests passed.\n";
    return 0;
}
