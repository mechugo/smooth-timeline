// Turns one mod on or off in the running Premiere. Installs nothing; closing Premiere removes everything.
// Built once per mod: with /DNAV it is Mouse Scroll Zoom (the gestures), without it Smooth Timeline (the motion).
// Both mods use the same engine. Whichever starts first loads it; the other one finds it and only switches its own part:
//   S->nav   the gestures that are on, 0 = none                 (Mouse Scroll Zoom)
//   S->mode  4 = smooth motion; 2 = gestures only; 0 = both off (Smooth Timeline sets or clears the 4)
#include "shared.h"
#include <tlhelp32.h>
#include <stdio.h>
#include <wchar.h>
#pragma comment(lib,"user32.lib")
#pragma comment(lib,"version.lib")
#ifdef NAV
#define TITLE L"Mouse Scroll Zoom"
#define DLL L"mouse_scroll_zoom.dll"
#else
#define TITLE L"Smooth Timeline"
#define DLL L"smooth_timeline.dll"
#endif
#define INI L"settings.ini"
static int say(const wchar_t*t,UINT i=MB_ICONINFORMATION){MessageBoxW(0,t,TITLE,MB_OK|i|MB_TOPMOST);return 0;}
/* the engine inside Premiere, once it is really working */
static Shared*view(DWORD pid){wchar_t n[64];wsprintfW(n,SHNAME,pid);HANDLE h=OpenFileMappingW(FILE_MAP_ALL_ACCESS,0,n);if(!h)return 0;Shared*s=(Shared*)MapViewOfFile(h,FILE_MAP_ALL_ACCESS,0,0,0);CloseHandle(h);
  for(int i=0;s&&i<50;i++){if(s->magic==0x50505243&&s->hooked>0)return s;Sleep(20);}if(s)UnmapViewOfFile(s);return 0;}
static HANDLE turnLock;static int done(const wchar_t*t,UINT i=MB_ICONINFORMATION){if(turnLock){ReleaseMutex(turnLock);CloseHandle(turnLock);turnLock=0;}return say(t,i);}   // never hold the other program up behind a message box
static wchar_t dir[600];static void path(wchar_t*o,const wchar_t*f){wcscpy(o,dir);wcscat(o,f);}
#ifdef NAV
/* settings.ini, next to this program: which gestures are on */
static const struct{const wchar_t*key;LONG bit;}K[]={{L"wheel_zoom",1},{L"click_moves_playhead",2},{L"middle_button_pan",4},{L"split_ruler_in_out",8},{L"monitors",16},{L"effect_controls_frame_step",32}};
static LONG bits(){wchar_t m[700];path(m,INI);LONG v=0;for(auto&k:K)if(GetPrivateProfileIntW(L"gestures",k.key,1,m))v|=k.bit;return v;}
static bool isOn(Shared*s){return s->nav!=0&&s->mode!=0;}
static void turn(Shared*s,bool on){s->nav=on?bits():0;if(on){if(s->mode!=4)s->mode=2;}else if(s->mode==2)s->mode=0;}
#define ON L"Mouse Scroll Zoom: ON\n\nWheel: zoom at the cursor. Shift: up and down. Ctrl: sideways.\nClick moves the playhead. Middle button drags the timeline.\nUpper half of the ruler: In and Out.\nGestures set to 0 in settings.ini stay off.\n\nOpen this program again to turn it off."
#define OFF L"Mouse Scroll Zoom: OFF\n\nThe mouse works like in standard Premiere Pro."
#else
static bool isOn(Shared*s){return s->mode==4;}
static void turn(Shared*s,bool on){s->mode=on?4:s->nav?2:0;}
#define ON L"Smooth Timeline: ON\n\nOpen this program again to turn it off."
#define OFF L"Smooth Timeline: OFF"
#endif
int WINAPI wWinMain(HINSTANCE,HINSTANCE,LPWSTR,int){
  wchar_t self[600];GetModuleFileNameW(0,self,600);wcscpy(dir,self);*(wcsrchr(dir,L'\\')+1)=0;
  DWORD pid=0;HANDLE sn=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);PROCESSENTRY32W e={sizeof e};for(BOOL b=Process32FirstW(sn,&e);b;b=Process32NextW(sn,&e))if(!_wcsicmp(e.szExeFile,L"Adobe Premiere Pro.exe"))pid=e.th32ProcessID;
  if(!pid)return say(L"Open Premiere Pro and your project first.",MB_ICONWARNING);
  turnLock=CreateMutexW(0,0,L"Local\\TimelineModsSwitch");if(turnLock)WaitForSingleObject(turnLock,20000);   // both programs opened at once: one after the other
  Shared*q=view(pid);bool on=!(q&&isOn(q));   // the engine may already be there, from either mod
#ifdef NAV
  if(on&&!bits())return done(L"Every gesture is set to 0 in settings.ini, so there is nothing to turn on.",MB_ICONWARNING);
#endif
  if(q){turn(q,on);return done(on?ON:OFF);}
  HANDLE p=OpenProcess(PROCESS_CREATE_THREAD|PROCESS_QUERY_INFORMATION|PROCESS_VM_OPERATION|PROCESS_VM_WRITE|PROCESS_VM_READ,0,pid);if(!p)return done(L"No access to Premiere Pro. If it runs as administrator, run this program as administrator too.",MB_ICONERROR);
  wchar_t x[600];DWORD k=600;QueryFullProcessImageNameW(p,0,x,&k);static BYTE vb[8192];VS_FIXEDFILEINFO*f=0;UINT l;GetFileVersionInfoW(x,0,sizeof vb,vb);
  if(!VerQueryValueW(vb,L"\\",(void**)&f,&l)||HIWORD(f->dwFileVersionMS)!=27)return done(L"This only works with Premiere Pro 2027 (version 27). Nothing was changed.",MB_ICONWARNING);
  wchar_t d[700];path(d,DLL);if(GetFileAttributesW(d)==INVALID_FILE_ATTRIBUTES)return done(DLL L" is missing. Extract the whole folder and keep the files together.",MB_ICONERROR);
  SIZE_T s=(wcslen(d)+1)*2;void*m=VirtualAllocEx(p,0,s,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE);if(!m||!WriteProcessMemory(p,m,d,s,0))return done(L"Could not turn on. Premiere Pro was not changed.",MB_ICONERROR);
  HANDLE t=CreateRemoteThread(p,0,0,(LPTHREAD_START_ROUTINE)GetProcAddress(GetModuleHandleW(L"kernel32"),"LoadLibraryW"),m,0,0);if(t&&WaitForSingleObject(t,15000)==0)VirtualFreeEx(p,m,0,MEM_RELEASE);
  if((q=view(pid))!=0){turn(q,true);return done(ON);}
  return done(L"Could not turn on. Premiere Pro was not changed.\n\nIf Smooth Timeline or Mouse Scroll Zoom is already on in another version, get the latest version of both and restart Premiere Pro.",MB_ICONERROR);
}
