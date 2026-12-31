#pragma once
#include <windows.h>
#include "smooth.h"
// mode: 0 = everything off, 2 = gestures without smooth motion, 4 = smooth motion, 3 = remove hooks (1 = tests: only merge redraws)
// Timeline Tweaks, the two 1.0.0 mods and other programs find the DLL through this block (sdk/timeline_tweaks.h): change SHNAME whenever its layout changes.
struct Shared { volatile LONG magic, mode, hooked, tid; volatile LONG64 wheel, wheelTicks, invCalls, invReal, invTicks, updCalls, updTicks, flushes, collapsed; volatile LONG logN, logOn, trims, heals; struct Ev{LONG type,step;LONG64 h;RECT r;LONG n,us;} ev[6000]; SmoothLog sm; volatile LONG testAlt; volatile LONG64 dragN,dragTicks,dragInv,dragUpd; volatile LONG tr,trN; struct Tr{LONG64 a,b;LONG msg;LONG hwnd;} trc[8000]; volatile LONG wheelZoom; volatile LONG emu,emuMods,emuX,emuY,curN; volatile LONG64 cur; volatile LONG nav,navN[16]; volatile LONG hz,testHz,barN[4]; volatile LONG vN[6]; };
// ev.type 1=real invalidate 2=update region rect (n = rect count) 3=UpdateWindow (us)
#define SHNAME L"Local\\TimelineMods1_%lu"
// Why the DLL did not start. Whoever loads it may make this block before (sdk/timeline_tweaks.h does); the DLL writes how far it came.
// step: 0 = the DLL never ran, 1 = it ran, 2 = its own block failed (error), 3 = no import table, 4 = functions missing (missing: 1 InvalidateRect, 2 UpdateWindow, 4 DispatchMessage), 5 = another program is already at InvalidateRect (who), 9 = started
struct Start { volatile LONG step, error, missing; wchar_t who[64]; };
#define STNAME L"Local\\TimelineModsStart1_%lu"
