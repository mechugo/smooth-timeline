#pragma once
// "Start with Premiere Pro": off until the person switches it on in the window.
// It adds one line to the programs that start with this Windows user (no administrator, nothing in Premiere's folders):
//     "...\\Timeline Tweaks.exe" --wait
// That copy has no window. It looks every two seconds whether Premiere Pro was opened, and turns on once what is chosen in settings.ini.
#define RUN_KEY L"Software\\Microsoft\\Windows\\CurrentVersion\\Run"
#ifdef TTW_TEST
#define RUN_NAME L"Timeline Tweaks test"
#define WAIT_NAME L"Local\\TimelineTweaksWaitTest"
#else
#define RUN_NAME L"Timeline Tweaks"
#define WAIT_NAME L"Local\\TimelineTweaksWait"
#endif
static bool runs(){wchar_t v[900]=L"";DWORD n=sizeof v;return RegGetValueW(HKEY_CURRENT_USER,RUN_KEY,RUN_NAME,RRF_RT_REG_SZ,0,v,&n)==ERROR_SUCCESS&&v[0];}
static std::wstring runLine(){return L"\""+std::wstring(dir)+EXE+L"\" --wait";}
/* the helper leaves when this event is set */
static void stopWait(){HANDLE e=OpenEventW(EVENT_MODIFY_STATE,0,WAIT_NAME L"Stop");if(e){SetEvent(e);CloseHandle(e);}for(int i=0;i<30;i++){HANDLE m=OpenMutexW(SYNCHRONIZE,0,WAIT_NAME);if(!m)return;CloseHandle(m);Sleep(100);}}
static void startWait(){std::wstring c=runLine();std::vector<wchar_t>z(c.begin(),c.end());z.push_back(0);STARTUPINFOW si={sizeof si};PROCESS_INFORMATION pi;wchar_t e[700];path(e,EXE);if(CreateProcessW(e,z.data(),0,0,0,0,0,dir,&si,&pi)){CloseHandle(pi.hThread);CloseHandle(pi.hProcess);}}
static bool setRuns(bool on){
  if(!on){stopWait();LSTATUS s=RegDeleteKeyValueW(HKEY_CURRENT_USER,RUN_KEY,RUN_NAME);return s==ERROR_SUCCESS||s==ERROR_FILE_NOT_FOUND;}
  std::wstring c=runLine();if(RegSetKeyValueW(HKEY_CURRENT_USER,RUN_KEY,RUN_NAME,REG_SZ,c.c_str(),(DWORD)(c.size()+1)*2)!=ERROR_SUCCESS)return false;startWait();return true;}
/* "Open with Windows": a second line, for the window itself, minimized. Also off until it is switched on */
static bool boots(){wchar_t v[900]=L"";DWORD n=sizeof v;return RegGetValueW(HKEY_CURRENT_USER,RUN_KEY,RUN_NAME L" launcher",RRF_RT_REG_SZ,0,v,&n)==ERROR_SUCCESS&&v[0];}
static void setBoots(bool on){if(!on){RegDeleteKeyValueW(HKEY_CURRENT_USER,RUN_KEY,RUN_NAME L" launcher");return;}std::wstring c=L"\""+std::wstring(dir)+EXE+L"\" --startup";RegSetKeyValueW(HKEY_CURRENT_USER,RUN_KEY,RUN_NAME L" launcher",REG_SZ,c.c_str(),(DWORD)(c.size()+1)*2);}
/* every time the window opens: the folder may have been moved, or the program updated */
static void refreshWait(){if(boots())setBoots(true);if(!runs())return;stopWait();setRuns(true);}
/* Premiere Pro is ready when its main window is there, can be used and answers */
struct Seen{DWORD pid;bool ok;};
static BOOL CALLBACK mainWnd(HWND h,LPARAM p){Seen*s=(Seen*)p;DWORD q=0;wchar_t c[40];GetWindowThreadProcessId(h,&q);if(q!=s->pid||!IsWindowVisible(h)||!GetClassNameW(h,c,40)||wcscmp(c,L"Premiere Pro"))return TRUE;
  DWORD_PTR z;s->ok=IsWindowEnabled(h)&&SendMessageTimeoutW(h,WM_NULL,0,0,SMTO_ABORTIFHUNG,1000,&z);return FALSE;}
static bool isReady(DWORD pid){
#ifdef TTW_TEST
  if(GetEnvironmentVariableW(L"TTW_PID",0,0))return true;
#endif
  Seen s={pid,false};EnumWindows(mainWnd,(LPARAM)&s);return s.ok;}
static int waitForPremiere(){
  HANDLE m=CreateMutexW(0,0,WAIT_NAME);if(!m||GetLastError()==ERROR_ALREADY_EXISTS)return 0;HANDLE stop=CreateEventW(0,TRUE,FALSE,WAIT_NAME L"Stop");
  std::vector<DWORD>done;std::vector<std::pair<DWORD,int>>ready;   // done: every Premiere gets one try, so that turning it off by hand stays off
  while(WaitForSingleObject(stop,2000)==WAIT_TIMEOUT){Open o=premieres();std::vector<DWORD>keep;std::vector<std::pair<DWORD,int>>now;
    for(int i=0;i<o.n;i++){DWORD p=o.p[i];bool was=false;for(DWORD d:done)was|=d==p;if(was){keep.push_back(p);continue;}if(!known(p))continue;
      if(ttw_get(p)){keep.push_back(p);continue;}                                 // somebody was faster
      int n=0;for(auto&r:ready)if(r.first==p)n=r.second;n=isReady(p)?n+1:0;if(n<3){now.push_back({p,n});continue;}   // calm for some seconds, not in the middle of its start
      LONG b=readBits();wchar_t d[700];path(d,DLL);if(b){int e=ttw_set(p,d,b);keepTry(L"with_premiere",tryText(p,e,d));}keep.push_back(p);}
    done=keep;ready=now;}
  CloseHandle(stop);CloseHandle(m);return 0;}
