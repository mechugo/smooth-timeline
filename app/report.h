#pragma once
// "Report a problem": writes down what is needed to find the cause of a problem. It is only shown in the window; the person copies it and decides where it goes. Nothing is sent from here.
// Left out on purpose: names of people, of this PC, of folders, of projects and of windows.
#include <wbemidl.h>
#include <dxgi.h>
#include <winternl.h>
#pragma comment(lib,"wbemuuid.lib")
#pragma comment(lib,"oleaut32.lib")
#pragma comment(lib,"dxgi.lib")
static Str num(long long n){return std::to_wstring(n);}
static Str regText(const wchar_t*k,const wchar_t*v){wchar_t b[300]=L"";DWORD n=sizeof b;return RegGetValueW(HKEY_LOCAL_MACHINE,k,v,RRF_RT_REG_SZ,0,b,&n)==ERROR_SUCCESS?b:L"";}
static DWORD regNum(const wchar_t*k,const wchar_t*v,DWORD d){DWORD b=0,n=sizeof b;return RegGetValueW(HKEY_LOCAL_MACHINE,k,v,RRF_RT_REG_DWORD,0,&b,&n)==ERROR_SUCCESS?b:d;}
static Str trim(Str s){size_t a=s.find_first_not_of(L" \t"),b=s.find_last_not_of(L" \t");return a==s.npos?L"":s.substr(a,b-a+1);}
static Str fileVersion(const wchar_t*p){DWORD z,n=GetFileVersionInfoSizeW(p,&z);std::vector<BYTE>b(n+1);UINT l;VS_FIXEDFILEINFO*f=0;if(!n||!GetFileVersionInfoW(p,0,n,b.data())||!VerQueryValueW(b.data(),L"\\",(void**)&f,&l))return L"?";
  return num(HIWORD(f->dwFileVersionMS))+L"."+num(LOWORD(f->dwFileVersionMS))+L"."+num(HIWORD(f->dwFileVersionLS))+L"."+num(LOWORD(f->dwFileVersionLS));}

// ---- this PC ----
static Str windowsLine(){
  const wchar_t*K=L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion";RTL_OSVERSIONINFOW v={sizeof v};auto f=(LONG(WINAPI*)(RTL_OSVERSIONINFOW*))GetProcAddress(GetModuleHandleW(L"ntdll.dll"),"RtlGetVersion");if(f)f(&v);
  USHORT p=0,m=0;auto w=(BOOL(WINAPI*)(HANDLE,USHORT*,USHORT*))GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"IsWow64Process2");if(w)w(GetCurrentProcess(),&p,&m);
  return Str(v.dwBuildNumber>=22000?L"Windows 11 ":L"Windows 10 ")+regText(K,L"EditionID")+L" "+regText(K,L"DisplayVersion")+L", build "+num(v.dwBuildNumber)+L"."+num(regNum(K,L"UBR",0))+(m==IMAGE_FILE_MACHINE_ARM64?L", ARM processor":L"");}
static Str graphics(){
  Str o;IDXGIFactory1*f=0;if(FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory1),(void**)&f))||!f)return L"?";IDXGIAdapter1*a;
  for(UINT i=0;f->EnumAdapters1(i,&a)!=DXGI_ERROR_NOT_FOUND&&i<8;i++){DXGI_ADAPTER_DESC1 d={};a->GetDesc1(&d);a->Release();if(d.Flags&DXGI_ADAPTER_FLAG_SOFTWARE||o.find(d.Description)!=o.npos)continue;
    Str v;for(int k=0;k<20&&v.empty();k++){wchar_t q[200];swprintf(q,200,L"SYSTEM\\CurrentControlSet\\Control\\Class\\{4d36e968-e325-11ce-bfc1-08002be10318}\\%04d",k);if(regText(q,L"DriverDesc")==d.Description)v=regText(q,L"DriverVersion");}
    o+=(o.empty()?L"":L"; ")+Str(d.Description)+(v.empty()?L"":L" (driver "+v+L")");}
  f->Release();return o.empty()?L"?":o;}
static BOOL CALLBACK oneMonitor(HMONITOR m,HDC,RECT*,LPARAM p){
  Str&o=*(Str*)p;MONITORINFOEXW i;i.cbSize=sizeof i;DEVMODEW d={};d.dmSize=sizeof d;if(!GetMonitorInfoW(m,&i)||!EnumDisplaySettingsW(i.szDevice,ENUM_CURRENT_SETTINGS,&d))return TRUE;UINT x=96,y=96;
  static auto f=(HRESULT(WINAPI*)(HMONITOR,int,UINT*,UINT*))GetProcAddress(LoadLibraryExW(L"shcore.dll",0,LOAD_LIBRARY_SEARCH_SYSTEM32),"GetDpiForMonitor");if(f)f(m,0,&x,&y);
  o+=(o.empty()?L"":L"; ")+num(d.dmPelsWidth)+L"x"+num(d.dmPelsHeight)+L" at "+num(d.dmDisplayFrequency)+L" Hz, "+num(x*100/96)+L"%";return TRUE;}
/* the antivirus programs Windows knows. Asked in a thread of its own, because that part of Windows can be stuck */
static DWORD WINAPI antivirusJob(void*p){
  Str&o=*(Str*)p;CoInitializeEx(0,COINIT_MULTITHREADED);IWbemLocator*l=0;IWbemServices*s=0;IEnumWbemClassObject*e=0;BSTR ns=SysAllocString(L"root\\SecurityCenter2"),ql=SysAllocString(L"WQL"),q=SysAllocString(L"SELECT displayName,productState FROM AntiVirusProduct");
  if(SUCCEEDED(CoCreateInstance(__uuidof(WbemLocator),0,CLSCTX_INPROC_SERVER,__uuidof(IWbemLocator),(void**)&l))&&SUCCEEDED(l->ConnectServer(ns,0,0,0,WBEM_FLAG_CONNECT_USE_MAX_WAIT,0,0,&s))){
    CoSetProxyBlanket(s,RPC_C_AUTHN_WINNT,RPC_C_AUTHZ_NONE,0,RPC_C_AUTHN_LEVEL_CALL,RPC_C_IMP_LEVEL_IMPERSONATE,0,EOAC_NONE);
    if(SUCCEEDED(s->ExecQuery(ql,q,WBEM_FLAG_FORWARD_ONLY|WBEM_FLAG_RETURN_IMMEDIATELY,0,&e))){IWbemClassObject*c;ULONG n;
      while(e->Next(4000,1,&c,&n)==S_OK&&n){VARIANT a,b;VariantInit(&a);VariantInit(&b);c->Get(L"displayName",0,&a,0,0);c->Get(L"productState",0,&b,0,0);if(a.vt==VT_BSTR)o+=(o.empty()?L"":L"; ")+Str(a.bstrVal)+(b.vt==VT_I4?b.lVal&0x1000?L" (on)":L" (off)":L"");VariantClear(&a);VariantClear(&b);c->Release();}
      e->Release();}}
  if(s)s->Release();if(l)l->Release();SysFreeString(ns);SysFreeString(ql);SysFreeString(q);CoUninitialize();return 0;}
static Str antivirus(){Str*o=new Str;HANDLE t=CreateThread(0,0,antivirusJob,o,0,0);if(!t){delete o;return L"?";}bool k=WaitForSingleObject(t,8000)==WAIT_OBJECT_0;CloseHandle(t);if(!k)return L"Windows did not answer";Str r=*o;delete o;return r.empty()?L"none found":r;}   // stuck: the text is left to that thread

// ---- this program ----
static Str elevated(HANDLE p){HANDLE t;TOKEN_ELEVATION e={};DWORD n;if(!p||!OpenProcessToken(p,TOKEN_QUERY,&t))return L"not known";bool k=GetTokenInformation(t,TokenElevation,&e,sizeof e,&n)!=0;CloseHandle(t);return k?e.TokenIsElevated?L"yes":L"no":L"not known";}
static Str names(LONG b){static const struct{LONG b;const wchar_t*n;}N[]={{TTW_SMOOTH,L"smooth timeline"},{TTW_WHEEL_ZOOM,L"scroll to zoom"},{TTW_CLICK_HEAD,L"click moves the playhead"},{TTW_MIDDLE_PAN,L"middle button"},{TTW_MONITORS,L"monitors"},{TTW_EFFECTS,L"keyframes"},{TTW_RULER_IN_OUT,L"In and Out"}};
  Str o;for(auto&n:N)if(b&n.b)o+=(o.empty()?L"":L", ")+Str(n.n);return o.empty()?L"none":o;}
static Str fileLine(const wchar_t*f){
  wchar_t p[700];path(p,f);WIN32_FILE_ATTRIBUTE_DATA d;Str o=Str(f)+L": ";if(!GetFileAttributesExW(p,GetFileExInfoStandard,&d))return o+L"MISSING";
  DWORD r=refused(p);bool web=GetFileAttributesW((Str(p)+L":Zone.Identifier").c_str())!=INVALID_FILE_ATTRIBUTES;Str v=fileVersion(p);
  return o+num(d.nFileSizeLow)+L" bytes"+(v==L"?"?L"":L", version "+v)+(web?L", marked as downloaded":L"")+(r?L", WINDOWS REFUSES IT: "+errorText(r):L", accepted by Windows");}
/* what kind of place, never the path itself */
static Str place(){Str d=dir;for(auto&c:d)c=towlower(c);UINT t=GetDriveTypeW(d.substr(0,3).c_str());
  return Str(d[0]=='\\'||t==DRIVE_REMOTE?L"network folder":t==DRIVE_REMOVABLE?L"removable drive":L"on this PC")+(d.find(L"onedrive")!=d.npos?L", in OneDrive":L"")+(d.find(L"\\temp\\")!=d.npos?L", temporary folder (not extracted?)":L"")+(writable(Str(dir)+L"webview")?L"":L", cannot be written to");}

// ---- Premiere Pro ----
static Str installed_(){
  wchar_t r[300]=L"";if(!GetEnvironmentVariableW(L"ProgramW6432",r,300))return L"?";Str b=Str(r)+L"\\Adobe\\",o;WIN32_FIND_DATAW f;HANDLE h=FindFirstFileW((b+L"Adobe Premiere Pro*").c_str(),&f);if(h==INVALID_HANDLE_VALUE)return L"not in the usual folder";
  do{Str e=b+f.cFileName+L"\\Adobe Premiere Pro.exe";if(GetFileAttributesW(e.c_str())!=INVALID_FILE_ATTRIBUTES)o+=(o.empty()?L"":L"; ")+fileVersion(e.c_str());}while(FindNextFileW(h,&f));FindClose(h);return o.empty()?L"not in the usual folder":o;}
/* files of other companies inside Premiere Pro: overlays and other mods can get in the way. Those of Windows and of Adobe are left out. Only the names of the files */
static Str guests(DWORD pid,Str exe){
  HANDLE s=INVALID_HANDLE_VALUE;for(int i=0;i<5&&s==INVALID_HANDLE_VALUE;i++){s=CreateToolhelp32Snapshot(TH32CS_SNAPMODULE,pid);if(s==INVALID_HANDLE_VALUE&&GetLastError()!=ERROR_BAD_LENGTH)break;}
  if(s==INVALID_HANDLE_VALUE)return L"could not be read (error "+num(GetLastError())+L")";auto low=[](Str t){for(auto&c:t)c=towlower(c);return t;};
  wchar_t w[300]=L"";GetWindowsDirectoryW(w,300);Str win_=low(w)+L"\\",home=low(exe.substr(0,exe.rfind(L'\\')+1)),o;int n=0;MODULEENTRY32W m={sizeof m};
  for(BOOL k=Module32FirstW(s,&m);k;k=Module32NextW(s,&m)){Str p=low(m.szExePath);if(!p.compare(0,win_.size(),win_)||!p.compare(0,home.size(),home)||p.find(L"\\adobe\\")!=p.npos)continue;if(++n<=40)o+=(o.empty()?L"":L", ")+Str(m.szModule);}
  CloseHandle(s);if(n>40)o+=L" and "+num(n-40)+L" more";return o.empty()?L"none":o;}
static Str premiereLines(DWORD pid){
  HANDLE p=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,0,pid);wchar_t x[600]=L"";DWORD l=600;if(!p)return L"Premiere Pro: open, but it cannot be read (error "+num(GetLastError())+L")\n";QueryFullProcessImageNameW(p,0,x,&l);
  FILETIME a={},b,c,d,now;GetProcessTimes(p,&a,&b,&c,&d);GetSystemTimeAsFileTime(&now);long long m=((((long long)now.dwHighDateTime<<32)|now.dwLowDateTime)-(((long long)a.dwHighDateTime<<32)|a.dwLowDateTime))/600000000;
  Str o=L"Premiere Pro: "+fileVersion(x)+L", open for "+num(m)+L" min, as administrator: "+elevated(p)+L"\n";CloseHandle(p);LONG on=ttw_get(pid);o+=L"  Mods: "+Str(!ttw_loaded(pid)?GetLastError()==ERROR_ACCESS_DENIED?L"cannot be read, access denied":L"not loaded":on?L"on, "+names(on):L"loaded, all off")+L"\n";
  if(void*v=ttw__open(pid,0)){Shared*s=(Shared*)v;o+=L"  Counters: "+num(s->hooked)+L" functions, "+num(s->wheel)+L" messages, "+num(s->hz)+L" Hz\n";UnmapViewOfFile(v);}
  return o+L"  Other programs' files inside (without plug-ins in Adobe's folders): "+guests(pid,x)+L"\n";}

/* the whole text. In English whatever the language of the window: it is for whoever repairs the problem */
struct Ask{Open open;LONG bits;Str now;};
static Str reportText(const Ask&q){
  SYSTEMTIME t;GetSystemTime(&t);wchar_t when[60];swprintf(when,60,L"%04d-%02d-%02d %02d:%02d UTC",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute);MEMORYSTATUSEX m={sizeof m};GlobalMemoryStatusEx(&m);Str mon;EnumDisplayMonitors(0,0,oneMonitor,(LPARAM)&mon);
  DWORD sac=regNum(L"SYSTEM\\CurrentControlSet\\Control\\CI\\Policy",L"VerifiedAndReputablePolicyState",9);auto last=[](const wchar_t*k){Str s=lastStart(k);return s.empty()?Str(L"never tried"):s;};
  auto yes=[](bool b){return Str(b?L"on":L"off");};HANDLE hw=OpenMutexW(SYNCHRONIZE,0,WAIT_NAME);DWORD he=hw?0:GetLastError();if(hw)CloseHandle(hw);
  Str o=L"Timeline Tweaks " VERSION L" report, "+Str(when)+L"\n\nSTARTING THE MODS\n";
  o+=L"With the button: "+(q.now.empty()?last(L"button"):q.now)+L"\nWith Premiere Pro: "+(runs()||!lastStart(L"with_premiere").empty()?last(L"with_premiere"):L"switched off")+L"\n\nPREMIERE PRO\nInstalled: "+installed_()+L"\n";
  if(!q.open.n)o+=L"Premiere Pro: not open\n";for(int i=0;i<q.open.n;i++)o+=premiereLines(q.open.p[i]);
  o+=L"\nTIMELINE TWEAKS\nChosen: "+names(q.bits)+L"\nStart with Premiere Pro: "+yes(runs())+(runs()?he==ERROR_FILE_NOT_FOUND?L", but its helper is not running":L", helper running":L"")+L". Open with Windows: "+yes(boots())+L". Automatic updates: "+yes(getIni(L"auto_update",L"1")!=L"0")+L"\nAs administrator: "+elevated(GetCurrentProcess())+L". Folder: "+place()+L"\n"+fileLine(EXE)+L"\n"+fileLine(DLL)+L"\n";
  o+=L"\nTHIS PC\n"+windowsLine()+L"\nProcessor: "+trim(regText(L"HARDWARE\\DESCRIPTION\\System\\CentralProcessor\\0",L"ProcessorNameString"))+L"\nMemory: "+num((m.ullTotalPhys+(1<<29))>>30)+L" GB\nGraphics: "+graphics()+L"\nMonitors: "+(mon.empty()?L"?":mon)+L"\nAntivirus: "+antivirus()+L"\nSmart App Control: "+(sac==1?L"on":sac==2?L"evaluating":sac==0?L"off":L"not on this Windows")+L"\n";
  return o;}
static Str json(const Str&s){Str o;for(wchar_t c:s){if(c=='"'||c=='\\'){o+=L'\\';o+=c;}else if(c=='\n')o+=L"\\n";else if(c<32)o+=L' ';else o+=c;}return o;}
static bool copyText(HWND w,const Str&s){
  Str t;for(wchar_t c:s){if(c=='\n')t+=L'\r';t+=c;}bool k=false;for(int i=0;i<10&&!k;i++)if(!(k=OpenClipboard(w)!=0))Sleep(20);if(!k)return false;   // another program may be using it
  EmptyClipboard();HGLOBAL g=GlobalAlloc(GMEM_MOVEABLE,(t.size()+1)*2);k=false;if(g){memcpy(GlobalLock(g),t.c_str(),(t.size()+1)*2);GlobalUnlock(g);k=SetClipboardData(CF_UNICODETEXT,g)!=0;if(!k)GlobalFree(g);}CloseClipboard();return k;}
