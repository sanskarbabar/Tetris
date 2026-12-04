#pragma once
#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <deque>
#include <random>
#include <vector>

namespace tetris {
constexpr int W=10, H=24, Hidden=4;
using Cell=std::array<int,2>;
using Shape=std::array<Cell,4>;
using Board=std::array<std::array<int,W>,H>;
static const Shape shapes[7][4]={
 {{{{0,1},{1,1},{2,1},{3,1}}},{{{2,0},{2,1},{2,2},{2,3}}},{{{0,2},{1,2},{2,2},{3,2}}},{{{1,0},{1,1},{1,2},{1,3}}}},
 {{{{1,0},{2,0},{1,1},{2,1}}},{{{1,0},{2,0},{1,1},{2,1}}},{{{1,0},{2,0},{1,1},{2,1}}},{{{1,0},{2,0},{1,1},{2,1}}}},
 {{{{1,0},{0,1},{1,1},{2,1}}},{{{1,0},{1,1},{2,1},{1,2}}},{{{0,1},{1,1},{2,1},{1,2}}},{{{1,0},{0,1},{1,1},{1,2}}}},
 {{{{1,0},{2,0},{0,1},{1,1}}},{{{1,0},{1,1},{2,1},{2,2}}},{{{1,1},{2,1},{0,2},{1,2}}},{{{0,0},{0,1},{1,1},{1,2}}}},
 {{{{0,0},{1,0},{1,1},{2,1}}},{{{2,0},{1,1},{2,1},{1,2}}},{{{0,1},{1,1},{1,2},{2,2}}},{{{1,0},{0,1},{1,1},{0,2}}}},
 {{{{0,0},{0,1},{1,1},{2,1}}},{{{1,0},{2,0},{1,1},{1,2}}},{{{0,1},{1,1},{2,1},{2,2}}},{{{1,0},{1,1},{0,2},{1,2}}}},
 {{{{2,0},{0,1},{1,1},{2,1}}},{{{1,0},{1,1},{1,2},{2,2}}},{{{0,1},{1,1},{2,1},{0,2}}},{{{0,0},{1,0},{1,1},{1,2}}}}
};
static constexpr char names[]="IOTSZJL";
struct Piece { int type=0, rot=0, x=3, y=2; };
struct State {
 Board board{}; Piece active{}; std::deque<int> queue; std::mt19937 rng;
 int hold=-1, score=0, lines=0, level=1, combo=-1; bool canHold=true, backToBack=false, over=false, paused=false;
 explicit State(unsigned seed):rng(seed){}
};
inline unsigned defaultSeed(){
 return (unsigned)(std::random_device{}() ^ (unsigned)std::chrono::high_resolution_clock::now().time_since_epoch().count());
}
class Game {
 public:
 State s; std::vector<State> history;
 explicit Game(unsigned seed=defaultSeed()):s(seed){ spawn(); }
 void fill(){ while(s.queue.size()<7){ std::array<int,7> b{{0,1,2,3,4,5,6}}; std::shuffle(b.begin(),b.end(),s.rng); for(int p:b)s.queue.push_back(p); } }
 bool valid(Piece p) const { for(auto c:shapes[p.type][p.rot]){int x=p.x+c[0], y=p.y+c[1]; if(x<0||x>=W||y>=H||(y>=0&&s.board[y][x]))return false;} return true; }
 void spawn(){fill(); s.active={s.queue.front(),0,3,2}; s.queue.pop_front(); fill(); s.canHold=true; if(!valid(s.active))s.over=true;}
 int ghost() const {Piece p=s.active; while(valid(Piece{p.type,p.rot,p.x,p.y+1}))++p.y; return p.y;}
 void snapshot(){if(history.size()==100)history.erase(history.begin()); history.push_back(s);}
 void undo(){if(!history.empty()){s=history.back(); history.pop_back(); s.paused=false;}}
 void move(int dx){if(s.over||s.paused)return; Piece p=s.active;p.x+=dx;if(valid(p))s.active=p;}
 void rotate(int dir){
  if(s.over||s.paused||s.active.type==1)return;
  Piece p=s.active; int from=p.rot, to=(from+dir+4)%4;
  // SRS offsets in screen coordinates, ordered by transition 01, 10, 12, 21, 23, 32, 30, 03.
  static const Cell normal[8][5]={{{0,0},{-1,0},{-1,-1},{0,2},{-1,2}},{{0,0},{1,0},{1,1},{0,-2},{1,-2}},{{0,0},{1,0},{1,1},{0,-2},{1,-2}},{{0,0},{-1,0},{-1,-1},{0,2},{-1,2}},{{0,0},{1,0},{1,-1},{0,2},{1,2}},{{0,0},{-1,0},{-1,1},{0,-2},{-1,-2}},{{0,0},{-1,0},{-1,1},{0,-2},{-1,-2}},{{0,0},{1,0},{1,-1},{0,2},{1,2}}};
  static const Cell ik[8][5]={{{0,0},{-2,0},{1,0},{-2,1},{1,-2}},{{0,0},{2,0},{-1,0},{2,-1},{-1,2}},{{0,0},{-1,0},{2,0},{-1,-2},{2,1}},{{0,0},{1,0},{-2,0},{1,2},{-2,-1}},{{0,0},{2,0},{-1,0},{2,-1},{-1,2}},{{0,0},{-2,0},{1,0},{-2,1},{1,-2}},{{0,0},{1,0},{-2,0},{1,2},{-2,-1}},{{0,0},{-1,0},{2,0},{-1,-2},{2,1}}};
  int idx=from==0?(to==1?0:7):from==1?(to==0?1:2):from==2?(to==1?3:4):(to==2?5:6);
  for(auto c:(p.type==0?ik[idx]:normal[idx])){Piece q=p;q.rot=to;q.x+=c[0];q.y+=c[1];if(valid(q)){s.active=q;return;}}
 }
 void lock(){for(auto c:shapes[s.active.type][s.active.rot]){int x=s.active.x+c[0],y=s.active.y+c[1];if(y<0){s.over=true;return;} s.board[y][x]=s.active.type+1;} int n=0,write=H-1; for(int y=H-1;y>=0;--y){if(std::all_of(s.board[y].begin(),s.board[y].end(),[](int v){return v!=0;}))++n;else s.board[write--]=s.board[y];} while(write>=0)s.board[write--].fill(0); if(n){++s.combo;s.lines+=n;s.level=1+s.lines/10; const int points[]={0,100,300,500,800};int pts=points[std::min(n,4)]*s.level;if(n==4&&s.backToBack)pts=pts*3/2;s.backToBack=n==4;if(s.combo>0)pts+=50*s.combo*s.level;s.score+=pts;}else s.combo=-1;spawn();}
 void tick(bool soft=false){if(s.over||s.paused)return;Piece p=s.active;++p.y;if(valid(p)){s.active=p;if(soft)++s.score;}else lock();}
 void drop(){if(s.over||s.paused)return;snapshot();int y=ghost();s.score+=2*(y-s.active.y);s.active.y=y;lock();}
 void hold(){if(s.over||s.paused||!s.canHold)return;snapshot();int old=s.active.type;if(s.hold<0)spawn();else {s.active={s.hold,0,3,2};if(!valid(s.active))s.over=true;}s.hold=old;s.canHold=false;}
 int gravity() const {return std::max(40,(int)(std::pow(std::max(0.1,0.8-(s.level-1)*0.007),s.level-1)*1000));}
};
}
