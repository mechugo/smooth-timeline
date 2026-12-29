// Timeline Tweaks: the window where the functions are chosen and the mod is turned on and off.
// The page in ui/ is only what you see; everything that touches Premiere Pro is in engine.h and sdk/timeline_tweaks.h, and the updates are in update.h.
#include "version.h"
#include "engine.h"
#include "update.h"
#include "wait.h"
#include "webview2/webview2.h"
#include <dwmapi.h>
#include <shellapi.h>
#include <wincrypt.h>
#pragma comment(lib,"user32.lib")
#pragma comment(lib,"gdi32.lib")
#pragma comment(lib,"advapi32.lib")
#pragma comment(lib,"version.lib")
#pragma comment(lib,"winhttp.lib")
#pragma comment(lib,"bcrypt.lib")
#pragma comment(lib,"crypt32.lib")
#pragma comment(lib,"dwmapi.lib")
#pragma comment(lib,"shell32.lib")
#pragma comment(lib,"ole32.lib")
#define TITLE L"Timeline Tweaks"
#ifdef TTW_TEST
#define CLASS L"TimelineTweaksWindowTest"   // tests run next to the real one
#else
#define CLASS L"TimelineTweaksWindow"
#endif
#define PAGE L"https://github.com/" REPO
enum{WM_POST=WM_APP+1,WM_ENGINE,WM_RELEASE,WM_UPDATED,WM_PLAIN,WM_FAILED};enum{W=1120,H=718};
static HWND win;static IWebController*ctl;static IWebView*web;static LONG bits,shownOn=-1,shownOpen=-1;static volatile bool closing,installed;static bool tucked,missing,stopped,busy,ready,updated,updating;static volatile LONG autoUpdate;static Release rel;
static void ini(wchar_t*o){path(o,L"settings.ini");}
static void setIni(const wchar_t*k,const wchar_t*v){wchar_t m[700];ini(m);WritePrivateProfileStringW(L"program",k,v,m);}
static Str getIni(const wchar_t*k,const wchar_t*d){wchar_t m[700],o[64];ini(m);GetPrivateProfileStringW(L"program",k,d,o,64,m);return o;}
static void post(const Str&json){if(web&&ready)web->PostJson(json.c_str());}
/* the theme before the page is there: the choice, or else the one of Windows */
static bool dark(){Str t=getIni(L"theme",L"");if(!t.empty())return t==L"dark";DWORD v=1,n=sizeof v;RegGetValueW(HKEY_CURRENT_USER,L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",L"AppsUseLightTheme",RRF_RT_REG_DWORD,0,&v,&n);return !v;}
/* from another thread: the text is freed by the window */
static void postLater(UINT msg,const Str&s){Str*p=new Str(s);if(!PostMessageW(win,msg,0,(LPARAM)p))delete p;}
static void up(const wchar_t*s,int p=0){postLater(WM_POST,L"{\"t\":\"up\",\"s\":\""+Str(s)+L"\",\"v\":\""+rel.version+L"\",\"p\":"+std::to_wstring(p)+L"}");}

// ---- the page, with its files put in ----
static std::string resource(const char*n){HRSRC r=FindResourceA(0,n,(LPCSTR)RT_RCDATA);if(!r)return"";return std::string((char*)LockResource(LoadResource(0,r)),SizeofResource(0,r));}
static std::string page(){
  std::string s=resource("index.html"),o;size_t i=0;
  for(;;){size_t a=s.find("{{",i),b=a==s.npos?a:s.find("}}",a);if(b==s.npos){o.append(s,i,s.npos);return o;}
    std::string n=s.substr(a+2,b-a-2),d=resource(n.c_str());o.append(s,i,a-i);i=b+2;
    if(n.size()>3&&n.substr(n.size()-3)==".js")o+=d;else{DWORD k=0;CryptBinaryToStringA((BYTE*)d.data(),(DWORD)d.size(),CRYPT_STRING_BASE64|CRYPT_STRING_NOCRLF,0,&k);std::string t(k,0);CryptBinaryToStringA((BYTE*)d.data(),(DWORD)d.size(),CRYPT_STRING_BASE64|CRYPT_STRING_NOCRLF,&t[0],&k);t.resize(k);o+=t;}}}
static Str wide(const std::string&s){int n=MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),0,0);Str o(n,0);MultiByteToWideChar(CP_UTF8,0,s.data(),(int)s.size(),&o[0],n);return o;}

// ---- threads: nothing slow ever runs in the window's own thread ----
struct Job{LONG bits;};
static DWORD WINAPI engineJob(void*p){Job j=*(Job*)p;delete(Job*)p;const char*e=turnOn(j.bits);PostMessageW(win,WM_ENGINE,0,(LPARAM)e);return 0;}
static DWORD WINAPI checkJob(void*){std::string j;bool ok=checkRelease(j);if(autoUpdate){if(ok)postLater(WM_RELEASE,wide(j));else up(L"offline");}return 0;}
static DWORD WINAPI updateJob(void*){
  int last=-1;up(L"dl");Got g=download(rel,[&](int p){if(p!=last){last=p;up(L"dl",p);}return autoUpdate&&!closing;});
  if(g==GOT){if(closing)g=LOST;else{up(L"inst");g=install(rel);installed=g==GOT;}}PostMessageW(win,WM_UPDATED,g,0);return 0;}
/* the last thread of each kind is kept, so that closing the window never cuts one off half way */
static HANDLE engineRun,updateRun;
static bool start(LPTHREAD_START_ROUTINE f,void*p=0,HANDLE*keep=0){HANDLE t=CreateThread(0,0,f,p,0,0);if(keep){if(*keep)CloseHandle(*keep);*keep=t;}else if(t)CloseHandle(t);return t!=0;}
static void check(){if(autoUpdate&&!updating)start(checkJob);}
/* a version that did not work is left alone after three tries, or at once if its files are wrong */
static int tries(const Str&v){return getIni(L"tried",L"")==v?_wtoi(getIni(L"tries",L"0").c_str()):0;}
static void setTries(const Str&v,int n){setIni(L"tried",v.c_str());setIni(L"tries",std::to_wstring(n).c_str());}


// ---- what the page shows ----
static void state(const char*err=0,bool force=false){
  LONG on=allOn(),open=premieres().n>0;if(!force&&!err&&on==shownOn&&open==shownOpen)return;bool other=on&&!busy&&!closing&&on!=bits;if(other)bits=on;shownOn=on;shownOpen=open;   // another program chose other functions: show those
  Str s=L"{\"t\":\"state\",\"open\":"+std::to_wstring(open)+L",\"on\":"+(on?L"1":L"0")+L",\"busy\":"+(busy?L"1":L"0");if(other)s+=L",\"bits\":"+std::to_wstring(bits);if(err)s+=L",\"err\":\""+wide(err)+L"\"";post(s+L"}");}
static void drag(){POINT p;GetCursorPos(&p);ReleaseCapture();PostMessageW(win,WM_NCLBUTTONDOWN,HTCAPTION,MAKELPARAM(p.x,p.y));}
static void message(const Str&m){
  auto is=[&](const wchar_t*k){return m.compare(0,wcslen(k),k)==0;};Str arg=m.find(':')==m.npos?L"":m.substr(m.find(':')+1);
  if(m==L"ready"){ready=true;if(LONG on=someOn())bits=on;   // already on: show what is really on
    Str l=getIni(L"language",L"");for(wchar_t c:l)if(c<'a'||c>'z'){l.clear();break;}
    Str look=getIni(L"theme",L"");if(look!=L"dark"&&look!=L"light")look.clear();
    post(L"{\"t\":\"init\",\"theme\":\""+look+L"\",\"bits\":"+std::to_wstring(bits)+L",\"auto\":"+(autoUpdate?L"1":L"0")+L",\"updated\":"+(updated?anyLoaded()?L"2":L"1":L"0")+L",\"self\":"+(runs()?L"1":L"0")+L",\"boot\":"+(boots()?L"1":L"0")+L",\"version\":\"" VERSION L"\",\"lang\":\""+l+L"\"}");state(0,true);}
  else if(m==L"shown"){if(tucked)ShowWindow(win,SW_SHOWMINNOACTIVE);else{ShowWindow(win,SW_SHOW);SetForegroundWindow(win);if(ctl)ctl->MoveFocus(0);}if(!updating){cleanUp();if(!updated)check();}}   // in this order: the clean-up must never meet a download
  else if(m==L"drag")drag();
  else if(m==L"min")ShowWindow(win,SW_MINIMIZE);
  else if(m==L"close")PostMessageW(win,WM_CLOSE,0,0);
  else if(m==L"github")ShellExecuteW(win,0,PAGE,0,0,SW_SHOW);
  else if(m==L"releases")ShellExecuteW(win,0,PAGE L"/releases/latest",0,0,SW_SHOW);
  else if(m==L"off"){changeOn(0);paused.n=0;state(0,true);}
  else if(m==L"on"){if(busy)return;paused.n=0;if(!premieres().n||!bits){state(0,true);return;}busy=true;if(!start(engineJob,new Job{bits},&engineRun)){busy=false;state("fail",true);}}
  else if(is(L"set:")){LONG was=bits;bits=_wtoi(arg.c_str())&TTW_ALL;LONG on=busy?0:someOn();if(on)bits=(on^was^bits)&TTW_ALL;   // only the one that was switched: another program may have changed the others
    writeBits(bits);if(!busy)changeOn(bits);shownOn=allOn();shownOpen=premieres().n>0;
    post(L"{\"t\":\"state\",\"open\":"+std::to_wstring(shownOpen)+L",\"on\":"+(shownOn?L"1":L"0")+L",\"bits\":"+std::to_wstring(bits)+L"}");}
  else if(is(L"lang:")){if(arg.size()==2&&arg[0]>='a'&&arg[0]<='z'&&arg[1]>='a'&&arg[1]<='z')setIni(L"language",arg.c_str());}
  else if(is(L"self:")||is(L"boot:")){if(m[0]=='s')setRuns(arg==L"1");else setBoots(arg==L"1");post(L"{\"t\":\"self\",\"self\":"+Str(runs()?L"1":L"0")+L",\"boot\":"+(boots()?L"1":L"0")+L"}");}
  else if(is(L"theme:")){if(arg==L"dark"||arg==L"light")setIni(L"theme",arg.c_str());}
  else if(is(L"auto:")){InterlockedExchange(&autoUpdate,arg==L"1");setIni(L"auto_update",autoUpdate?L"1":L"0");if(updating&&!autoUpdate)stopped=true;check();}
  else if(is(L"release:")){if(!autoUpdate||updating)return;Release r;
    if(!readRelease(arg,r)){up(L"offline");return;}if(!newer(r.version,VERSION)){up(L"ok");return;}
    rel=r;if(tries(r.version)>=3){up(L"bad");return;}   // it was already tried: do not go round in circles
    updating=true;stopped=false;if(!start(updateJob,0,&updateRun)){updating=false;up(L"bad");}}}

// ---- the window ----
static double fit(HMONITOR mon,int&w,int&h){UINT dpi=win?GetDpiForWindow(win):GetDpiForSystem();MONITORINFO i={sizeof i};GetMonitorInfoW(mon,&i);double s=dpi/96.0,f=min(1.0,min((i.rcWork.right-i.rcWork.left)/(W*s),(i.rcWork.bottom-i.rcWork.top)/(H*s)));w=(int)(W*s*f+.5);h=(int)(H*s*f+.5);return f;}
static void layout(){if(!ctl)return;int w,h;double f=fit(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),w,h);RECT r;GetClientRect(win,&r);ctl->PutBoundsAndZoom(r,f);}
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
  switch(m){
  case WM_NCCALCSIZE:if(w)return 0;break;                                  // the page draws the title bar
  case WM_SIZE:if(ctl){ctl->PutVisible(w!=SIZE_MINIMIZED);layout();}break;
  case WM_MOVE:if(ctl)ctl->ParentMoved();break;
  case WM_SETFOCUS:if(ctl)ctl->MoveFocus(0);return 0;
  case WM_DPICHANGED:{RECT*r=(RECT*)l;int x,y;fit(MonitorFromRect(r,MONITOR_DEFAULTTONEAREST),x,y);SetWindowPos(h,0,r->left,r->top,x,y,SWP_NOZORDER|SWP_NOACTIVATE);layout();return 0;}
  case WM_TIMER:if(w==1)state();else{KillTimer(h,2);if(!IsWindowVisible(h))ShowWindow(h,tucked?SW_SHOWMINNOACTIVE:SW_SHOW);}return 0;
  case WM_POST:{Str*s=(Str*)l;post(*s);delete s;return 0;}
  case WM_RELEASE:{Str*s=(Str*)l;post(L"{\"t\":\"release\",\"data\":"+*s+L"}");delete s;return 0;}
  case WM_ENGINE:{busy=false;LONG on=someOn();if(!*(const char*)l&&on&&on!=bits)changeOn(bits);state((const char*)l,true);return 0;}   // a function may have been switched meanwhile
  case WM_FAILED:if(l==1){ready=false;if(web)web->NavigateToString(wide(page()).c_str());}else DestroyWindow(h);return 0;   // the page crashed: show it again. The whole browser did: close
  case WM_UPDATED:{Got g=(Got)w;updating=false;
    if(g==GOT){Str c=L"\"" EXE L"\" --updated";if(!IsIconic(h)){RECT r;GetWindowRect(h,&r);c+=L" "+std::to_wstring(r.left)+L" "+std::to_wstring(r.top);}std::vector<wchar_t>z(c.begin(),c.end());z.push_back(0);
      STARTUPINFOW si={sizeof si};PROCESS_INFORMATION pi;wchar_t e[700];path(e,EXE);
      if(CreateProcessW(e,z.data(),0,0,0,0,0,dir,&si,&pi)){keep();installed=false;setTries(rel.version,3);AllowSetForegroundWindow(pi.dwProcessId);CloseHandle(pi.hThread);CloseHandle(pi.hProcess);DestroyWindow(h);return 0;}   // 3: installed once is enough
      undo();installed=false;g=BUSY;}
    if(g!=LOST)setTries(rel.version,g==WRONG?3:tries(rel.version)+1);
    if(g==LOST&&stopped&&autoUpdate)check();else up(!autoUpdate?L"":g==LOST?L"offline":L"bad");return 0;}
  case WM_DESTROY:closing=true;cancelRequest();if(ctl){ctl->Close();ctl->Release();ctl=0;}PostQuitMessage(0);return 0;}
  return DefWindowProcW(h,m,w,l);}

static void drop(){DestroyWindow(win);MSG m;while(PeekMessageW(&m,0,0,0,PM_REMOVE)){}}   // also takes back the quit message, or the next box would close at once
/* no WebView2 on this PC: turn on or off with settings.ini, like version 1.0 */
static int plain(){
  const wchar_t*no=missing?L"WebView2Loader.dll is missing, so the window cannot open. Extract the whole folder and keep the files together.\n\n":L"The window needs Microsoft Edge WebView2, which is not on this PC.\n\n";Str t;bool pid=premieres().n>0;
  if(!pid)t=Str(no)+L"Open Premiere Pro and your project, then run this program again to turn the mod on with the choices in settings.ini.";
  else if(someOn()){changeOn(0);t=L"Timeline Tweaks: OFF";}
  else if(!bits)t=L"Every function is set to 0 in settings.ini, so there is nothing to turn on.";
  else{Str e=wide(turnOn(bits));t=e.empty()?Str(no)+L"Timeline Tweaks: ON, with the choices in settings.ini.\n\nRun this program again to turn it off.":
    e==L"version"?L"This only works with Premiere Pro 2026 and 2027. Nothing was changed.":e==L"access"?L"No access to Premiere Pro. If it runs as administrator, run this program as administrator too.":
    e==L"missing"?DLL L" is missing. Extract the whole folder and keep the files together.":L"Could not turn on. Close Premiere Pro, open it again and try once more.";}
  MessageBoxW(0,t.c_str(),TITLE,MB_OK|MB_ICONINFORMATION|MB_TOPMOST);return 0;}

static HRESULT onMessage(IWebView*,IWebMessageArgs*a){LPWSTR s=0;if(SUCCEEDED(a->AsString(&s))&&s){message(s);CoTaskMemFree(s);}return S_OK;}
static HRESULT onNavigate(IWebView*,INavigationArgs*a){if(ready)a->PutCancel(TRUE);return S_OK;}   // the page never goes anywhere else
static HRESULT onFailed(IWebView*,IFailedArgs*a){int k=9;if(SUCCEEDED(a->Kind(&k))&&k<2)PostMessageW(win,WM_FAILED,0,k);return S_OK;}
static HRESULT onController(HRESULT e,IWebController*c){
  if(FAILED(e)||!c){PostMessageW(win,WM_PLAIN,0,0);return S_OK;}ctl=c;c->AddRef();c->GetWebView(&web);IWebSettings*s=0;
  if(SUCCEEDED(web->GetSettings(&s))&&s){s->PutScriptDialogs(FALSE);s->PutStatusBar(FALSE);s->PutContextMenus(FALSE);s->PutHostObjects(FALSE);s->PutZoomControl(FALSE);
#ifndef TTW_TEST
    s->PutDevTools(FALSE);
#endif
    s->Release();}
  LONG64 t;auto*m=new Callback<IMessageHandler,IWebView*,IWebMessageArgs*>(onMessage);web->AddMessage(m,&t);m->Release();auto*n=new Callback<INavigationHandler,IWebView*,INavigationArgs*>(onNavigate);web->AddNavigationStarting(n,&t);n->Release();auto*p=new Callback<IFailedHandler,IWebView*,IFailedArgs*>(onFailed);web->AddProcessFailed(p,&t);p->Release();
  layout();if(FAILED(web->NavigateToString(wide(page()).c_str())))PostMessageW(win,WM_PLAIN,0,0);return S_OK;}
static HRESULT onEnvironment(HRESULT e,IWebEnvironment*v){
  auto*c=new Callback<IControllerDone,HRESULT,IWebController*>(onController);if(FAILED(e)||!v||FAILED(v->CreateController(win,c)))PostMessageW(win,WM_PLAIN,0,0);c->Release();return S_OK;}
static bool writable(const Str&d){if(!isDir(d)&&!CreateDirectoryW(d.c_str(),0))return false;Str t=d+L"\\write.test";HANDLE f=CreateFileW(t.c_str(),GENERIC_WRITE,0,0,CREATE_ALWAYS,FILE_FLAG_DELETE_ON_CLOSE,0);if(f==INVALID_HANDLE_VALUE)return false;CloseHandle(f);return true;}

int WINAPI wWinMain(HINSTANCE in,HINSTANCE,LPWSTR cmd,int){
  GetModuleFileNameW(0,dir,560);*(wcsrchr(dir,L'\\')+1)=0;if(wcsstr(cmd,L"--wait"))return waitForPremiere();tucked=wcsstr(cmd,L"--startup")!=0;updated=wcsstr(cmd,L"--updated")!=0;int px=0,py=0;bool at=updated&&swscanf(cmd,L"--updated %d %d",&px,&py)==2;
  HANDLE one=CreateMutexW(0,0,L"Local\\" CLASS);
  for(int i=0;one&&WaitForSingleObject(one,i?200:0)==WAIT_TIMEOUT;i++){HWND o=updated&&i<50?0:FindWindowW(CLASS,0);if(o){if(IsIconic(o))ShowWindow(o,SW_RESTORE);SetForegroundWindow(o);return 0;}if(i>500)return 0;}   // already open: show that one. Still finishing: wait for it
  recover();refreshWait();bits=readBits();autoUpdate=getIni(L"auto_update",L"1")!=L"0";
  CoInitializeEx(0,COINIT_APARTMENTTHREADED);wchar_t l[700];path(l,L"WebView2Loader.dll");HMODULE lib=LoadLibraryExW(l,0,LOAD_WITH_ALTERED_SEARCH_PATH);CreateEnvironment make=lib?(CreateEnvironment)GetProcAddress(lib,"CreateCoreWebView2EnvironmentWithOptions"):0;if(!make){missing=true;return plain();}
  WNDCLASSEXW c={sizeof c};c.lpfnWndProc=proc;c.hInstance=in;c.lpszClassName=CLASS;c.hCursor=LoadCursorW(0,MAKEINTRESOURCEW(32512));c.hbrBackground=CreateSolidBrush(dark()?RGB(0x0B,0x0F,0x16):RGB(0xF5,0xF8,0xFC));c.hIcon=LoadIconW(in,MAKEINTRESOURCEW(1));RegisterClassExW(&c);
  int w,h;POINT z={px,py};if(!at)GetCursorPos(&z);HMONITOR mon=MonitorFromPoint(z,MONITOR_DEFAULTTONEAREST);
  win=CreateWindowExW(0,CLASS,TITLE,WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,z.x,z.y,100,100,0,0,in,0);if(!win)return plain();
  fit(mon,w,h);MONITORINFO mi={sizeof mi};GetMonitorInfoW(mon,&mi);if(at){px=max(mi.rcWork.left,min(px,mi.rcWork.right-w));py=max(mi.rcWork.top,min(py,mi.rcWork.bottom-h));}else{px=(mi.rcWork.left+mi.rcWork.right-w)/2;py=(mi.rcWork.top+mi.rcWork.bottom-h)/2;}
  MARGINS g={0,0,1,0};DwmExtendFrameIntoClientArea(win,&g);SetWindowPos(win,0,px,py,w,h,SWP_NOZORDER|SWP_FRAMECHANGED|SWP_NOACTIVATE);
  Str data=Str(dir)+L"webview";if(!writable(data)){wchar_t t[300];GetTempPathW(300,t);data=Str(t)+L"TimelineTweaks";}
  {wchar_t a[2000]=L"";GetEnvironmentVariableW(L"WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS",a,1800);SetEnvironmentVariableW(L"WEBVIEW2_ADDITIONAL_BROWSER_ARGUMENTS",(Str(a)+L" --disable-background-networking --disable-component-update").c_str());}   // the page needs no internet: ask WebView2 to keep quiet too
  auto*e=new Callback<IEnvironmentDone,HRESULT,IWebEnvironment*>(onEnvironment);if(FAILED(make(0,data.c_str(),0,e))){drop();return plain();}e->Release();
  SetTimer(win,1,1000,0);SetTimer(win,2,6000,0);bool bad=false;MSG m;
  while(GetMessageW(&m,0,0,0)>0){if(m.message==WM_PLAIN){bad=true;break;}TranslateMessage(&m);DispatchMessageW(&m);}
  if(bad){drop();return plain();}
  for(HANDLE t:{engineRun,updateRun})if(t)WaitForSingleObject(t,90000);if(busy){LONG on=someOn();if(on&&on!=bits)changeOn(bits);}if(installed)keep();return 0;}   // closed while installing: the new version is there the next time
