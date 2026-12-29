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
/* every open Premiere Pro. More than one version can be open: those the mod knows come first, and count alone when there is one */
struct Open{DWORD p[8];int n;};
static bool known(DWORD pid){static DWORD id[8];static bool ok[8];static int at;for(int i=0;i<8;i++)if(id[i]==pid)return ok[i];
  bool k=false;wchar_t x[600];DWORD l=600;if(HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,0,pid)){k=QueryFullProcessImageNameW(h,0,x,&l)&&ttw_supported(HIWORD(ttw__version(x)));CloseHandle(h);}id[at]=pid;ok[at]=k;at=(at+1)%8;return k;}
static Open premieres(){Open a={},b={};auto add=[&](DWORD p){Open&o=known(p)?a:b;if(o.n<8)o.p[o.n++]=p;};
#ifdef TTW_TEST
  wchar_t t[64];if(GetEnvironmentVariableW(L"TTW_PID",t,64)){for(wchar_t*c=t;c;){DWORD p=_wtoi(c);HANDLE h=p?OpenProcess(SYNCHRONIZE,0,p):0;if(h){if(WaitForSingleObject(h,0)==WAIT_TIMEOUT)add(p);CloseHandle(h);}c=wcschr(c,44);if(c)c++;}return a.n?a:b;}
#endif
  HANDLE sn=CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS,0);if(sn==INVALID_HANDLE_VALUE)return a;PROCESSENTRY32W e={sizeof e};
  for(BOOL k=Process32FirstW(sn,&e);k;k=Process32NextW(sn,&e))if(!_wcsicmp(e.szExeFile,L"Adobe Premiere Pro.exe"))add(e.th32ProcessID);CloseHandle(sn);return a.n?a:b;}
/* what is on: in the first one that has something on, or 0 unless it is on in all of them */
static LONG someOn(){Open o=premieres();for(int i=0;i<o.n;i++)if(LONG f=ttw_get(o.p[i]))return f;return 0;}
static LONG allOn(){Open o=premieres();LONG a=0;for(int i=0;i<o.n;i++){LONG f=ttw_get(o.p[i]);if(!f)return 0;if(!a)a=f;}return a;}
static bool anyLoaded(){Open o=premieres();for(int i=0;i<o.n;i++)if(ttw_loaded(o.p[i]))return true;return false;}
/* change it where it is on. Switching off the last function remembers where, so that the next one brings the mod back there */
static Open paused;
static void changeOn(LONG bits){Open o=premieres(),q={};for(int i=0;i<o.n;i++){bool was=false;for(int k=0;k<paused.n;k++)was|=paused.p[k]==o.p[i];if(ttw_get(o.p[i])||was){ttw_change(o.p[i],bits);if(!bits)q.p[q.n++]=o.p[i];}}paused=q;}
/* one program at a time: an update being put in place waits for a mod being turned on, and the other way round */
struct Turn{HANDLE m;bool got;Turn(DWORD ms){m=CreateMutexW(0,0,TTW_TURN);DWORD w=m?WaitForSingleObject(m,ms):WAIT_FAILED;got=w==WAIT_OBJECT_0||w==WAIT_ABANDONED;}~Turn(){if(got)ReleaseMutex(m);if(m)CloseHandle(m);}};
/* turn on in every open one. Returns "" or the reason it did not work; the page has the words for each */
static const char*turnOn(LONG bits){wchar_t d[700];path(d,DLL);static const char*const WHY[]={"","access","version","missing","fail"};Open o=premieres();int e=TTW_FAILED,done=0;for(int i=0;i<o.n;i++){int k=ttw_set(o.p[i],d,bits);if(k)e=k;else done++;}return done?"":WHY[e];}
