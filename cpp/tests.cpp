#include "game.hpp"
#include <cassert>
#include <set>
#include <iostream>
using namespace tetris;
int main(){
 Game g(42);std::set<int> bag{g.s.active.type};for(int i=0;i<6;i++)bag.insert(g.s.queue[i]);assert(bag.size()==7);
 assert(!g.valid(Piece{0,0,-1,5}));assert(!g.valid(Piece{0,0,3,H-1}));
 auto before=g.s;g.drop();assert(g.s.score>0);g.undo();assert(g.s.board==before.board&&g.s.active.type==before.active.type&&g.s.queue==before.queue&&g.s.score==before.score);
 int original=g.s.active.type;g.hold();assert(g.s.hold==original&&!g.s.canHold);auto held=g.s.active;g.hold();assert(g.s.active.type==held.type);g.undo();assert(g.s.active.type==original&&g.s.hold==-1);
 Game l(1);l.s.board[H-1].fill(1);l.s.board[H-1][4]=0;l.s.board[H-1][5]=0;l.s.active={1,0,3,H-2};l.lock();assert(l.s.lines==1&&l.s.score==100);
 Game r(2);r.s.active={2,0,3,5};r.rotate(1);assert(r.s.active.rot==1);r.rotate(-1);assert(r.s.active.rot==0);
 std::cout<<"All C++ game tests passed.\n";
}
