// Smooth motion: Premiere keeps drawing at its own pace; we slide the pictures it already drew at monitor rate.
// Uses DirectComposition on top of the timeline panel; mouse input is unaffected (it is not a window).
#pragma once
#include <windows.h>
extern bool smOldLook;   // the interface up to 2024: darker scrollbars, thinner handles
struct Tick{LONG64 t;float s,target;LONG kind,p;}; // kind 0 tick,1 new frame,2 hide,3 cancel
struct SmoothLog{volatile LONG n,frames,rejects,cancels,errors,active,dx,err0,errBest,shows,za,zb,us;Tick t[20000];};
void smInit(SmoothLog*);
bool smReady(HWND);                                  // geometry known for this window?
void smGeometry(HWND,const RECT&content);            // content rect in client coordinates
void smBegin(HWND);                                  // before the host handles a wheel step
void smEnd(HWND,bool zoom,int delta,const int*cand,int nc,int cursorX);     // cursorX in client pixels                                  // after the host finished painting the step
void smRelease();
/* hand panning: the shown picture follows the pointer itself; the host catches up in its own steps */
bool smPanStart(HWND,int x,volatile LONG*emu,volatile LONG*emuX); // pointer x in screen pixels
double smPanLag(int x);                  // wanted minus host position, in pixels
void smPanWall(int x);                   // the host cannot go further: stop pulling
void smPanFree(bool on,int x);
void smPanEnd();
/* scrollbar drag: part 0 thumb, 1 left handle, 2 right handle; positions in client pixels, pointer in screen pixels */
bool smBarStart(HWND,int part,int y,int x0,int x1,int k0,int k1,int pointer,volatile LONG*emu,volatile LONG*emuX);
void smBarStep(HWND,int pointer,int x0,int x1);
void smBarEnd();
/* vertical motion of one half of the tracks; r in client pixels, g = +1 when the content should move down */
bool vsBegin(HWND,const RECT&r);
void vsEnd(HWND,int g,double est);           // est: movement expected from the host's own scrollbar, 0 = it did not move
bool vsBarStart(HWND,int x,int k0,int k1,int r0,int r1,int pointerY,volatile LONG*emu,volatile LONG*emuY);
void vsBarStep(HWND,int pointerY,int r0);
void vsBarEnd();
/* the hand moves one half both ways; split = width of the header column inside r */
bool vpStart(HWND,const RECT&r,int split,int y0,volatile LONG*emu,volatile LONG*emuY);
bool vpOn();
bool vpLive();
void vpHold(bool);
int vpMax();
bool vpMiss();
bool vpFlat(int d);
void vpBlind(int d);
bool vsPoll(HWND,int g);
bool vpIn(int y);
void vpMoved(double d);
double vpLag(int y);                     // wanted minus host position, in pixels
void vpWall(int y);
void vpFree(bool on,int y);
void vpFreeze(int y);
int vpStep(HWND,int n,double st,bool sideways);
void vpEnd();
bool smHeadStart(HWND,int yb,int lo,int hi,int pointer,int origin,volatile LONG*emu,volatile LONG*emuX);
bool smHeadStep(HWND,int pointer);
bool smHeadOn();
void smHeadSpeed(double v);               // px per second while the timeline scrolls with the playhead at an edge
double smHeadLeft();                      // distance the pictures still have to glide
void smHeadEnd(bool now_);
extern volatile LONG smHz,smTestHz;
void smStepDone();                                   // the host finished this step, whatever happened
void smCancel();                                     // show the real pixels right now
