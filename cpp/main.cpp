#include "game.hpp"
#include <cctype>
#include <chrono>
#include <iostream>
#ifdef _WIN32
#include <conio.h>
#include <windows.h>
#else
#include <thread>
#include <termios.h>
#include <unistd.h>
#include <sys/select.h>
#endif
using namespace tetris;
#ifndef _WIN32
struct Terminal { termios old{}; Terminal(){tcgetattr(STDIN_FILENO,&old);termios t=old;t.c_lflag &= ~(ICANON|ECHO);t.c_cc[VMIN]=0;t.c_cc[VTIME]=0;tcsetattr(STDIN_FILENO,TCSANOW,&t);} ~Terminal(){tcsetattr(STDIN_FILENO,TCSANOW,&old);} };
int key(){fd_set f;FD_ZERO(&f);FD_SET(STDIN_FILENO,&f);timeval t{0,0};if(select(STDIN_FILENO+1,&f,nullptr,nullptr,&t)<=0)return -1;unsigned char c;if(read(STDIN_FILENO,&c,1)!=1)return -1;if(c==27){char seq[2];if(read(STDIN_FILENO,&seq[0],1)==1&&seq[0]=='['&&read(STDIN_FILENO,&seq[1],1)==1){if(seq[1]=='A')return 256+72;if(seq[1]=='B')return 256+80;if(seq[1]=='C')return 256+77;if(seq[1]=='D')return 256+75;}return 'p';}return std::tolower(c);}
#else
int key(){if(!_kbhit())return -1;int c=_getch();if(c==0||c==224)return 256+_getch();return std::tolower(c);}
#endif
void render(const Game& g){
#ifdef _WIN32
 HANDLE h=GetStdHandle(STD_OUTPUT_HANDLE); COORD pos{0,0};SetConsoleCursorPosition(h,pos);
#else
 std::cout << "\033[H";
#endif
 auto board=g.s.board; if(!g.s.over){Piece p=g.s.active;p.y=g.ghost();for(auto c:shapes[p.type][p.rot]){int x=p.x+c[0],y=p.y+c[1];if(y>=0&&y<H&&!board[y][x])board[y][x]=-1;}p=g.s.active;for(auto c:shapes[p.type][p.rot]){int x=p.x+c[0],y=p.y+c[1];if(y>=0&&y<H)board[y][x]=p.type+1;}}
 std::cout<<"  TETRIS C++                         \n  +--------------------+             \n";
 for(int y=Hidden;y<H;++y){std::cout<<"  |";for(int x=0;x<W;++x){int v=board[y][x];std::cout<<(v==-1?"..":v?"[]":"  ");}std::cout<<"|";if(y==1+Hidden)std::cout<<"  Score: "<<g.s.score<<"          ";if(y==2+Hidden)std::cout<<"  Lines: "<<g.s.lines<<"          ";if(y==3+Hidden)std::cout<<"  Level: "<<g.s.level<<"          ";if(y==5+Hidden)std::cout<<"  Hold: "<<(g.s.hold<0?'-':names[g.s.hold])<<"          ";if(y==7+Hidden){std::cout<<"  Next: ";for(int i=0;i<5;++i)std::cout<<names[g.s.queue[i]]<<' ';}std::cout<<"             \n";}
 std::cout<<"  +--------------------+                  \n";
 std::cout<<"  Arrows: move/drop   Up/X: rotate        \n  Z: rotate back  Space: hard drop         \n  C: hold  U: undo  P: pause  R: restart  Q: quit\n";
 std::cout<<(g.s.over?"  GAME OVER - R to restart, U to undo     ":g.s.paused?"  PAUSED                                  ":"                                          ")<<"\n"<<std::flush;
}
int main(){
#ifndef _WIN32
 if(!isatty(STDIN_FILENO)){std::cerr<<"Run this game in a terminal.\n";return 1;} Terminal terminal;std::cout<<"\033[2J\033[?25l";
#else
 HANDLE h=GetStdHandle(STD_OUTPUT_HANDLE);CONSOLE_CURSOR_INFO cursor;GetConsoleCursorInfo(h,&cursor);auto old=cursor;cursor.bVisible=FALSE;SetConsoleCursorInfo(h,&cursor);system("cls");
#endif
 Game g;auto last=std::chrono::steady_clock::now();bool running=true;render(g);
 while(running){int c=key();bool changed=c!=-1;switch(c){case 256+75:case 'a':g.move(-1);break;case 256+77:case 'd':g.move(1);break;case 256+80:case 's':g.tick(true);break;case 256+72:case 'x':g.rotate(1);break;case 'z':g.rotate(-1);break;case ' ':g.drop();break;case 'c':g.hold();break;case 'u':g.undo();break;case 27:case 'p':if(!g.s.over)g.s.paused=!g.s.paused;last=std::chrono::steady_clock::now();break;case 'r':g=Game();last=std::chrono::steady_clock::now();break;case 'q':running=false;break;}
 auto now=std::chrono::steady_clock::now();if(!g.s.paused&&!g.s.over&&std::chrono::duration_cast<std::chrono::milliseconds>(now-last).count()>=g.gravity()){g.tick();last=now;changed=true;}if(changed&&running)render(g);
#ifdef _WIN32
 Sleep(10);
#else
 std::this_thread::sleep_for(std::chrono::milliseconds(10));
#endif
 }
#ifdef _WIN32
 SetConsoleCursorInfo(h,&old);
#else
 std::cout<<"\033[?25h";
#endif
 std::cout<<"\n";
}


