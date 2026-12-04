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
Game game;
std::wstring toWStr(int v){std::wostringstream oss;oss<<v;return oss.str();}
const COLORREF bg=RGB(12,16,30), panel=RGB(23,29,47), muted=RGB(143,155,181), white=RGB(238,243,255), accent=RGB(100,220,231);
const COLORREF colors[]={RGB(0,0,0),RGB(65,210,230),RGB(248,207,68),RGB(174,109,236),RGB(79,207,145),RGB(239,103,121),RGB(94,140,239),RGB(250,168,86)};
constexpr int bx=240, by=100, cell=25;
void rect(HDC dc,int x,int y,int w,int h,COLORREF color){HBRUSH b=CreateSolidBrush(color);RECT r{x,y,x+w,y+h};FillRect(dc,&r,b);DeleteObject(b);}
void text(HDC dc,int x,int y,const std::wstring& str,int size,COLORREF color,int weight=FW_NORMAL){HFONT f=CreateFontW(-size,0,0,0,weight,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");auto old=SelectObject(dc,f);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color);TextOutW(dc,x,y,str.c_str(),(int)str.size());SelectObject(dc,old);DeleteObject(f);}
void block(HDC dc,int x,int y,int size,int type,bool ghost=false){COLORREF c=colors[type+1];if(ghost){rect(dc,x+2,y+2,size-4,size-4,RGB(47,64,78));rect(dc,x+5,y+5,size-10,size-10,RGB(17,25,39));}else{rect(dc,x+1,y+1,size-2,size-2,c);rect(dc,x+3,y+3,size-6,3,RGB(220,238,245));}}
void mini(HDC dc,int type,int x,int y){if(type<0){text(dc,x+20,y+10,L"—",20,muted);return;}for(auto c:shapes[type][0])block(dc,x+c[0]*15,y+c[1]*15,15,type);}
void button(HDC dc,int x,int y,int w,const wchar_t* label,bool primary=false){rect(dc,x,y,w,34,primary?RGB(59,134,150):RGB(40,49,70));text(dc,x+12,y+7,label,15,white,FW_SEMIBOLD);}
void draw(HDC dc){
 rect(dc,0,0,760,680,bg);text(dc,35,25,L"BLOCK / C++",25,white,FW_BOLD);text(dc,36,58,L"A CLASSIC, REBUILT",11,accent,FW_BOLD);
 rect(dc,225,85,280,530,RGB(36,46,65));rect(dc,bx,by,250,500,RGB(15,22,36));
 for(int y=0;y<20;y++)for(int x=0;x<10;x++){rect(dc,bx+x*cell,by+y*cell,cell-1,cell-1,RGB(21,29,45));int v=game.s.board[y+Hidden][x];if(v)block(dc,bx+x*cell,by+y*cell,cell,v-1);}
 if(!game.s.over){Piece p=game.s.active;p.y=game.ghost();for(auto c:shapes[p.type][p.rot]){int x=p.x+c[0],y=p.y+c[1]-Hidden;if(y>=0&&y<20)block(dc,bx+x*cell,by+y*cell,cell,p.type,true);}p=game.s.active;for(auto c:shapes[p.type][p.rot]){int x=p.x+c[0],y=p.y+c[1]-Hidden;if(y>=0&&y<20)block(dc,bx+x*cell,by+y*cell,cell,p.type);}}
 rect(dc,35,100,165,100,panel);text(dc,50,112,L"HOLD",13,muted,FW_BOLD);mini(dc,game.s.hold,85,148);
 rect(dc,35,215,165,145,panel);text(dc,50,228,L"SCORE",13,muted,FW_BOLD);text(dc,50,250,toWStr(game.s.score),27,white,FW_BOLD);text(dc,50,300,L"LINES  "+toWStr(game.s.lines),14,muted);text(dc,50,326,L"LEVEL  "+toWStr(game.s.level),14,muted);
 rect(dc,530,100,195,240,panel);text(dc,545,112,L"NEXT UP",13,muted,FW_BOLD);for(int i=0;i<5;i++)mini(dc,game.s.queue[i],590,145+i*37);
 rect(dc,530,355,195,200,panel);text(dc,545,367,L"CONTROLS",13,muted,FW_BOLD);text(dc,545,393,L"← →   Move",14,white);text(dc,545,417,L"↑ / X   Rotate",14,white);text(dc,545,441,L"↓         Soft drop",14,white);text(dc,545,465,L"SPACE  Hard drop",14,white);text(dc,545,489,L"C  Hold    U  Undo",14,white);text(dc,545,513,L"P  Pause   R  Restart",14,white);
 button(dc,35,380,165,game.s.paused?L"Resume  [P]":L"Pause  [P]");button(dc,35,425,165,L"Restart  [R]",true);
 if(game.s.paused||game.s.over){rect(dc,245,295,240,100,RGB(34,43,62));text(dc,285,313,game.s.over?L"GAME OVER":L"PAUSED",23,white,FW_BOLD);text(dc,260,350,game.s.over?L"R: restart   U: undo":L"Press P to resume",14,muted);}
 text(dc,240,625,L"STACK SMART. PLAY ON.",12,muted,FW_BOLD);
}
void resetTimer(HWND w){SetTimer(w,1,game.gravity(),nullptr);}
LRESULT CALLBACK proc(HWND w,UINT msg,WPARAM wp,LPARAM lp){switch(msg){case WM_CREATE:resetTimer(w);return 0;case WM_TIMER:if(wp==1&&!game.s.paused&&!game.s.over){int prevLvl=game.s.level;game.tick();if(game.s.level!=prevLvl)resetTimer(w);InvalidateRect(w,nullptr,FALSE);}return 0;case WM_KEYDOWN:{int prevLvl=game.s.level;switch(wp){case VK_LEFT:case 'A':game.move(-1);break;case VK_RIGHT:case 'D':game.move(1);break;case VK_DOWN:case 'S':game.tick(true);break;case VK_UP:case 'X':game.rotate(1);break;case 'Z':game.rotate(-1);break;case VK_SPACE:game.drop();break;case 'C':case VK_SHIFT:game.hold();break;case 'U':game.undo();resetTimer(w);break;case 'P':case VK_ESCAPE:if(!game.s.over){game.s.paused=!game.s.paused;if(!game.s.paused)resetTimer(w);}break;case 'R':game=Game();resetTimer(w);break;}if(game.s.level!=prevLvl)resetTimer(w);InvalidateRect(w,nullptr,FALSE);return 0;}case WM_LBUTTONDOWN:{int x=GET_X_LPARAM(lp),y=GET_Y_LPARAM(lp);if(x>=35&&x<200&&y>=380&&y<414&&!game.s.over){game.s.paused=!game.s.paused;if(!game.s.paused)resetTimer(w);}if(x>=35&&x<200&&y>=425&&y<459){game=Game();resetTimer(w);}InvalidateRect(w,nullptr,FALSE);return 0;}case WM_ERASEBKGND:return 1;case WM_PAINT:{PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);HDC mem=CreateCompatibleDC(dc);HBITMAP bitmap=CreateCompatibleBitmap(dc,760,680);auto old=SelectObject(mem,bitmap);draw(mem);BitBlt(dc,0,0,760,680,mem,0,0,SRCCOPY);SelectObject(mem,old);DeleteObject(bitmap);DeleteDC(mem);EndPaint(w,&ps);return 0;}case WM_DESTROY:KillTimer(w,1);PostQuitMessage(0);return 0;}return DefWindowProcW(w,msg,wp,lp);}
}
int WINAPI WinMain(HINSTANCE instance,HINSTANCE,LPSTR,int show){WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=instance;wc.lpszClassName=L"TetrisCppWindow";wc.hCursor=LoadCursor(nullptr,IDC_ARROW);if(!RegisterClassW(&wc))return 1;RECT r{0,0,760,680};AdjustWindowRect(&r,WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,FALSE);HWND w=CreateWindowW(wc.lpszClassName,L"Tetris C++",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,r.right-r.left,r.bottom-r.top,nullptr,nullptr,instance,nullptr);if(!w)return 1;ShowWindow(w,show?show:SW_SHOWNORMAL);UpdateWindow(w);SetForegroundWindow(w);MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}return (int)msg.wParam;}

