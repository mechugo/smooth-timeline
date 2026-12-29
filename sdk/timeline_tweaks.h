#pragma once
/* Timeline Tweaks for developers. One header, C or C++, Windows 64-bit. https://github.com/mechugo/timeline-tweaks  (MIT)
   timeline_tweaks.dll does the work inside Premiere Pro. This header loads it there and chooses which functions are on:

     ttw_set(pid, L"C:\\full\\path\\timeline_tweaks.dll", TTW_SMOOTH);              only the smooth timeline
     ttw_set(pid, path, TTW_WHEEL_ZOOM | TTW_MIDDLE_PAN);                         only these two gestures
     ttw_set(pid, path, 0);                                                      everything off
     ttw_set(pid, path, ttw_get(pid) | TTW_SMOOTH);                              add one, keep the others
     ttw_set(pid, path, ttw_get(pid) & ~TTW_SMOOTH);                             take one away, keep the others

   It replaces everything that is on. Call it again at any time. It all goes away when Premiere Pro closes. */
#ifndef _WIN64
#error Build for x64: Premiere Pro is a 64-bit program
#endif
#include <windows.h>
#include <wchar.h>
#pragma comment(lib,"user32.lib")
#pragma comment(lib,"version.lib")
#define TTW_WHEEL_ZOOM   1   /* the wheel zooms where the pointer is; with Shift, Ctrl it scrolls */
#define TTW_CLICK_HEAD   2   /* a click on the tracks also moves the playhead */
#define TTW_MIDDLE_PAN   4   /* the middle button drags the timeline */
#define TTW_RULER_IN_OUT 8   /* dragging the upper half of the ruler marks In and Out. Premiere Pro in English only */
#define TTW_MONITORS     16  /* Shift + wheel on a monitor's picture: frame by frame */
#define TTW_EFFECTS      32  /* Shift + wheel on the keyframes of Effect Controls: frame by frame */
#define TTW_SMOOTH       64  /* smooth motion of the timeline */
#define TTW_ALL          127
/* what ttw_set returns */
#define TTW_OK           0
#define TTW_NO_ACCESS    1   /* Premiere Pro is closed, or runs as administrator and this program does not */
#define TTW_BAD_VERSION  2   /* not Premiere Pro 2026 or 2027 (26.x, 27.x) */
#define TTW_NO_DLL       3   /* there is no file at that path. It has to be a full path */
#define TTW_FAILED       4   /* the DLL did not start. Premiere Pro has to be opened again */
/* The DLL shares a block of memory called Local\TimelineMods1_<process id>. These are the only fields other programs should use (32-bit numbers) */
#define TTW_BLOCK  L"Local\\TimelineMods1_%lu"
#define TTW_TURN   L"Local\\TimelineModsSwitch"   /* mutex: held while something is being changed */
#define TTW_MAGIC  0x50505243
#define TTW_AT_MAGIC  0
#define TTW_AT_MODE   4         /* 4 = smooth motion (gestures too, if any), 2 = gestures only, 0 = off. Never write anything else */
#define TTW_AT_HOOKED 8         /* above 0 once the DLL works */
#define TTW_AT_NAV    912240 /* the gestures that are on: the numbers above, without TTW_SMOOTH */
#ifdef __cplusplus
extern "C" {
#endif
static __inline volatile LONG*ttw__at(void*b,int o){return(volatile LONG*)((char*)b+o);}
/* the block, once the DLL works; waits up to tries x 20 ms. Give it back with UnmapViewOfFile */
static __inline void*ttw__open(DWORD pid,int tries){wchar_t n[64];HANDLE h;void*b;int i;wsprintfW(n,TTW_BLOCK,pid);h=OpenFileMappingW(FILE_MAP_ALL_ACCESS,0,n);if(!h)return 0;b=MapViewOfFile(h,FILE_MAP_ALL_ACCESS,0,0,0);CloseHandle(h);
  for(i=0;b&&i<=tries;i++){if(*ttw__at(b,TTW_AT_MAGIC)==TTW_MAGIC&&*ttw__at(b,TTW_AT_HOOKED)>0)return b;if(i<tries)Sleep(20);}if(b)UnmapViewOfFile(b);SetLastError(0);return 0;}
static __inline void ttw__write(void*b,int f){*ttw__at(b,TTW_AT_NAV)=f&63;*ttw__at(b,TTW_AT_MODE)=f&TTW_SMOOTH?4:f&63?2:0;}
/* 1 when the DLL is already in that Premiere Pro, whoever loaded it */
static __inline int ttw_loaded(DWORD pid){void*b=pid?ttw__open(pid,0):0;if(b)UnmapViewOfFile(b);return b!=0;}
/* what is on right now, 0 = nothing */
static __inline int ttw_get(DWORD pid){int f=0;void*b=pid?ttw__open(pid,0):0;if(!b)return 0;if(*ttw__at(b,TTW_AT_MODE))f=(*ttw__at(b,TTW_AT_NAV)&63)|(*ttw__at(b,TTW_AT_MODE)==4?TTW_SMOOTH:0);UnmapViewOfFile(b);return f;}
/* change what is on, only if the DLL is already there. 1 = done */
static __inline int ttw_change(DWORD pid,int f){HANDLE m;DWORD w;void*b;m=CreateMutexW(0,0,TTW_TURN);w=m?WaitForSingleObject(m,300):WAIT_FAILED;b=pid?ttw__open(pid,0):0;if(b){ttw__write(b,f);UnmapViewOfFile(b);}
  if(w==WAIT_OBJECT_0||w==WAIT_ABANDONED)ReleaseMutex(m);if(m)CloseHandle(m);return b!=0;}
/* the versions of Premiere Pro the DLL was tested with */
static __inline int ttw_supported(int major){return major==26||major==27;}
/* the version of a file or 0; high word: major */
static __inline DWORD ttw__version(const wchar_t*p){DWORD z,n=GetFileVersionInfoSizeW(p,&z),v=0;UINT l;VS_FIXEDFILEINFO*f=0;void*b=n?HeapAlloc(GetProcessHeap(),0,n):0;if(b){if(GetFileVersionInfoW(p,0,n,b)&&VerQueryValueW(b,L"\\",(void**)&f,&l))v=f->dwFileVersionMS;HeapFree(GetProcessHeap(),0,b);}return v;}
static __inline int ttw__load(DWORD pid,const wchar_t*dll,int f){wchar_t x[600];DWORD k=600;SIZE_T s=(wcslen(dll)+1)*2;void*m,*b;HANDLE t,p=OpenProcess(PROCESS_CREATE_THREAD|PROCESS_QUERY_INFORMATION|PROCESS_VM_OPERATION|PROCESS_VM_WRITE|PROCESS_VM_READ,0,pid);int e=TTW_FAILED;
  if(!p)return TTW_NO_ACCESS;
  if(!QueryFullProcessImageNameW(p,0,x,&k))e=TTW_NO_ACCESS;else if(!ttw_supported(HIWORD(ttw__version(x))))e=TTW_BAD_VERSION;else if(GetFileAttributesW(dll)==INVALID_FILE_ATTRIBUTES)e=TTW_NO_DLL;
  else if((m=VirtualAllocEx(p,0,s,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE))!=0&&WriteProcessMemory(p,m,dll,s,0)){
    t=CreateRemoteThread(p,0,0,(LPTHREAD_START_ROUTINE)GetProcAddress(GetModuleHandleW(L"kernel32"),"LoadLibraryW"),m,0,0);if(t){if(WaitForSingleObject(t,15000)==WAIT_OBJECT_0)VirtualFreeEx(p,m,0,MEM_RELEASE);CloseHandle(t);}
    if((b=ttw__open(pid,50))!=0){ttw__write(b,f);UnmapViewOfFile(b);e=TTW_OK;}}
  CloseHandle(p);return e;}
/* turn functions on or off. Loads the DLL the first time, which can take some seconds: do not call it from the thread of your window.
   When Timeline Tweaks or another program loaded it before, that copy is used, and both programs change the same functions */
static __inline int ttw_set(DWORD pid,const wchar_t*dll,int f){HANDLE m;DWORD w;int e=TTW_OK;void*b;if(!pid)return TTW_NO_ACCESS;m=CreateMutexW(0,0,TTW_TURN);w=m?WaitForSingleObject(m,20000):WAIT_FAILED;
  if((b=ttw__open(pid,50))!=0){ttw__write(b,f);UnmapViewOfFile(b);}else if(GetLastError()==ERROR_ACCESS_DENIED)e=TTW_NO_ACCESS;else if(f&TTW_ALL)e=ttw__load(pid,dll,f);
  if(w==WAIT_OBJECT_0||w==WAIT_ABANDONED)ReleaseMutex(m);if(m)CloseHandle(m);return e;}
#ifdef __cplusplus
}
#endif
