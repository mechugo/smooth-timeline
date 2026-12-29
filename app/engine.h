#pragma once
// Finds Premiere Pro and keeps the choices. Loading the mod and switching its functions is in sdk/timeline_tweaks.h, the same file other programs can use.
#include "../sdk/timeline_tweaks.h"
#include "../src/shared.h"
#include <tlhelp32.h>
#include <stdlib.h>
#include <stddef.h>
static_assert(offsetof(Shared,magic)==TTW_AT_MAGIC&&offsetof(Shared,mode)==TTW_AT_MODE&&offsetof(Shared,hooked)==TTW_AT_HOOKED&&offsetof(Shared,nav)==TTW_AT_NAV,"sdk/timeline_tweaks.h does not match src/shared.h");
#define DLL L"timeline_tweaks.dll"
static wchar_t dir[600];static void path(wchar_t*o,const wchar_t*f){wcscpy(o,dir);wcscat(o,f);}   // a file next to this program
/* settings.ini: which functions are on. In and Out on the ruler is off until the person turns it on */
static const struct{const wchar_t*key;LONG bit;int on;}K[]={{L"smooth_timeline",TTW_SMOOTH,1},{L"wheel_zoom",TTW_WHEEL_ZOOM,1},{L"click_moves_playhead",TTW_CLICK_HEAD,1},{L"middle_button_pan",TTW_MIDDLE_PAN,1},{L"monitors",TTW_MONITORS,1},{L"effect_controls_frame_step",TTW_EFFECTS,1},{L"split_ruler_in_out",TTW_RULER_IN_OUT,0}};
static LONG readBits(){wchar_t m[700];path(m,L"settings.ini");LONG v=0;for(auto&k:K)if(GetPrivateProfileIntW(L"functions",k.key,k.on,m))v|=k.bit;return v;}
static void writeBits(LONG v){wchar_t m[700];path(m,L"settings.ini");for(auto&k:K)WritePrivateProfileStringW(L"functions",k.key,v&k.bit?L"1":L"0",m);}
static DWORD findPremiere(){
#ifdef TTW_TEST
  wchar_t t[32];if(GetEnvironmentVariableW(L"TTW_PID",t,32)){DWORD p=_wtoi(t);HANDLE h=OpenProcess(SYNCHRONIZE,0,p);bool a=h&&WaitForSingleObject(h,0)==WAIT_TIMEOUT;if(h)CloseHandle(h);return a?p:0;}
#endif
  DWORD pid=0;HANDLE sn=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);if(sn==INVALID_HANDLE_VALUE)return 0;PROCESSENTRY32W e={sizeof e};
  for(BOOL b=Process32FirstW(sn,&e);b;b=Process32NextW(sn,&e))if(!_wcsicmp(e.szExeFile,L"Adobe Premiere Pro.exe"))pid=e.th32ProcessID;CloseHandle(sn);return pid;}
/* one program at a time: an update being put in place waits for a mod being turned on, and the other way round */
struct Turn{HANDLE m;bool got;Turn(DWORD ms){m=CreateMutexW(0,0,TTW_TURN);DWORD w=m?WaitForSingleObject(m,ms):WAIT_FAILED;got=w==WAIT_OBJECT_0||w==WAIT_ABANDONED;}~Turn(){if(got)ReleaseMutex(m);if(m)CloseHandle(m);}};
/* turn on. Returns "" or the reason it did not work; the page has the words for each */
static const char*turnOn(DWORD pid,LONG bits){wchar_t d[700];path(d,DLL);static const char*const WHY[]={"","access","version","missing","fail"};return WHY[ttw_set(pid,d,bits)];}
