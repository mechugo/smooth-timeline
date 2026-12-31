#pragma once
// Finds Premiere Pro and keeps the choices. Loading the mod and switching its functions is in sdk/timeline_tweaks.h, the same file other programs can use.
#include "../sdk/timeline_tweaks.h"
#include "../src/shared.h"
#include <tlhelp32.h>
#include <stdlib.h>
#include <stddef.h>
#include <string>
static_assert(offsetof(Shared,magic)==TTW_AT_MAGIC&&offsetof(Shared,mode)==TTW_AT_MODE&&offsetof(Shared,hooked)==TTW_AT_HOOKED&&offsetof(Shared,nav)==TTW_AT_NAV,"sdk/timeline_tweaks.h does not match src/shared.h");
static_assert(sizeof(ttw_start)==sizeof(Start)&&offsetof(Start,who)==offsetof(ttw_start,who),"sdk/timeline_tweaks.h does not match src/shared.h");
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
static Open failed;   // where the last try did not work: they do not count while the mods are on in another one, or the button could not switch those off
static LONG allOn(){Open o=premieres();LONG a=0;for(int i=0;i<o.n;i++){LONG f=ttw_get(o.p[i]);if(!f){bool was=false;for(int k=0;k<failed.n;k++)was|=failed.p[k]==o.p[i];if(was)continue;return 0;}if(!a)a=f;}return a;}
static bool anyLoaded(){Open o=premieres();for(int i=0;i<o.n;i++)if(ttw_loaded(o.p[i]))return true;return false;}
/* change it where it is on. Switching off the last function remembers where, so that the next one brings the mod back there */
static Open paused;
static void changeOn(LONG bits){Open o=premieres(),q={};for(int i=0;i<o.n;i++){bool was=false;for(int k=0;k<paused.n;k++)was|=paused.p[k]==o.p[i];if(ttw_get(o.p[i])||was){ttw_change(o.p[i],bits);if(!bits)q.p[q.n++]=o.p[i];}}paused=q;}
/* one program at a time: an update being put in place waits for a mod being turned on, and the other way round */
struct Turn{HANDLE m;bool got;Turn(DWORD ms){m=CreateMutexW(0,0,TTW_TURN);DWORD w=m?WaitForSingleObject(m,ms):WAIT_FAILED;got=w==WAIT_OBJECT_0||w==WAIT_ABANDONED;}~Turn(){if(got)ReleaseMutex(m);if(m)CloseHandle(m);}};
/* does Windows let this file run at all? It is asked without running anything. 0 = yes, or the number of the error */
static DWORD refused(const wchar_t*f){HANDLE h=CreateFileW(f,GENERIC_READ|GENERIC_EXECUTE,FILE_SHARE_READ|FILE_SHARE_DELETE,0,OPEN_EXISTING,0,0);if(h==INVALID_HANDLE_VALUE)return GetLastError();
  HANDLE m=CreateFileMappingW(h,0,PAGE_EXECUTE_READ|SEC_IMAGE,0,0,0);DWORD e=m?0:GetLastError();if(m)CloseHandle(m);CloseHandle(h);return e;}
static std::wstring errorText(DWORD e){const wchar_t*w=e==5?L", access denied":e==193?L", damaged file":e==225||e==226?L", blocked by the antivirus":e==1260||e==4551?L", blocked by Smart App Control or a rule of this PC":e==32?L", in use by another program":L"";return L"error "+std::to_wstring(e)+w;}
/* one try, in words, for the report. Kept in settings.ini, because "Start with Premiere Pro" tries in a program without a window */
static std::wstring tryText(DWORD pid,int e,const wchar_t*dll){
  const ttw_reason&w=ttw_why;const ttw_start&d=w.dll;std::wstring s=std::to_wstring(w.ms/1000)+L"."+std::to_wstring(w.ms/100%10)+L" s",o;
  if(e==TTW_OK)o=d.step?L"worked, in "+s:L"worked, it was already loaded";
  else if(e==TTW_NO_ACCESS)o=L"FAILED, no access to Premiere Pro ("+errorText(w.error)+L")";else if(e==TTW_BAD_VERSION)o=L"FAILED, this version of Premiere Pro is not supported";else if(e==TTW_NO_DLL)o=L"FAILED, timeline_tweaks.dll is missing";
  else if(w.at==1)o=L"FAILED, no room in Premiere Pro's memory ("+errorText(w.error)+L")";else if(w.at==2)o=L"FAILED, Windows did not start the thread ("+errorText(w.error)+L")";
  else{o=w.at==3?L"FAILED, not finished after "+s:w.at==5?L"FAILED, loaded but it does not answer":L"FAILED, not loaded";
    if(d.step==0){DWORD r=refused(dll);o+=r?L": Windows refuses the DLL, "+errorText(r):L": the DLL never ran, although Windows accepts the file. Something blocked it inside Premiere Pro";}
    else if(d.step==2)o+=L": its shared memory failed, "+errorText(d.error);else if(d.step==3)o+=L": Premiere Pro has no import table";else if(d.step==4)o+=L": functions missing in Premiere Pro, "+std::to_wstring(d.missing);
    else if(d.step==5)o+=L": another program is already at InvalidateRect: "+std::wstring(d.who[0]?d.who:L"not known");else o+=L": step "+std::to_wstring(d.step);}
  SYSTEMTIME t;GetSystemTime(&t);wchar_t n[60];swprintf(n,60,L"%04d-%02d-%02d %02d:%02d UTC, ",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute);
  wchar_t x[600]=L"";DWORD l=600;if(HANDLE h=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,0,pid)){QueryFullProcessImageNameW(h,0,x,&l);CloseHandle(h);}DWORD v=ttw__version(x);return n+(L"Premiere Pro "+std::to_wstring(HIWORD(v))+L"."+std::to_wstring(LOWORD(v)))+L": "+o;}
static void keepTry(const wchar_t*k,const std::wstring&s){wchar_t m[700];path(m,L"settings.ini");WritePrivateProfileStringW(L"last_start",k,s.c_str(),m);}
static std::wstring lastStart(const wchar_t*k){wchar_t m[700],o[900];path(m,L"settings.ini");GetPrivateProfileStringW(L"last_start",k,L"",o,900,m);return o;}
static std::wstring tried;   // the last try with the button, also when the folder cannot be written to
/* turn on in every open one. Returns "" or the reason it did not work; the page has the words for each */
static const char*turnOn(LONG bits){wchar_t d[700];path(d,DLL);static const char*const WHY[]={"","access","version","missing","fail"};Open o=premieres(),bad={};int e=TTW_FAILED,done=0;std::wstring s;for(int i=0;i<o.n;i++){int k=ttw_set(o.p[i],d,bits);s+=(i?L" | ":L"")+tryText(o.p[i],k,d);if(k){e=k;bad.p[bad.n++]=o.p[i];}else done++;}failed=bad;tried=s;keepTry(L"button",s);return done?"":WHY[e];}
