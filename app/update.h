#pragma once
// Updates from the releases of this project on GitHub, and from nowhere else. Only runs while "Update automatically" is on.
//   1 checkRelease   asks GitHub for the latest release
//   2 download       gets the zip over HTTPS and compares its SHA-256 with the one GitHub gives for it
//   3 install        unpacks it, checks the version and swaps the three files of the program. A failure puts them back
// Everything happens in the "update" folder next to the program. No other file of the person is ever renamed or deleted.
#include <winhttp.h>
#include <bcrypt.h>
#include <string>
#include <vector>
#define REPO L"mechugo/timeline-tweaks"
#define EXE L"Timeline Tweaks.exe"
#ifdef TTW_TEST
#define API_HOST L"127.0.0.1"
#define API_PORT 8765
#define DOWNLOADS L"http://127.0.0.1:8765/" REPO L"/releases/download/"
#else
#define API_HOST L"api.github.com"
#define API_PORT INTERNET_DEFAULT_HTTPS_PORT
#define DOWNLOADS L"https://github.com/" REPO L"/releases/download/"
#endif
typedef std::wstring Str;
struct Release{Str version,url,sha;DWORD size=0;};
struct Net{HINTERNET h=0;~Net(){if(h)WinHttpCloseHandle(h);}operator HINTERNET(){return h;}};
static void*volatile request[2];   // what is under way: 0 the question about the latest release, 1 the download. Whoever takes it out closes it, so that closing the window does not have to wait for a dead connection
static void cancelRequest(){for(auto&r:request)if(HINTERNET h=InterlockedExchangePointer(&r,0))WinHttpCloseHandle(h);}
/* GET. got(data, bytes) returns false to stop */
template<class F>static bool get(int k,const wchar_t*host,INTERNET_PORT port,const wchar_t*what,bool secure,F got){
  Net s,c,r;s.h=WinHttpOpen(L"Timeline-Tweaks/" VERSION,WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,0,0,0);if(!s.h)return false;WinHttpSetTimeouts(s,10000,10000,15000,20000);
  c.h=WinHttpConnect(s,host,port,0);if(!c.h)return false;r.h=WinHttpOpenRequest(c,L"GET",what,0,0,0,secure?WINHTTP_FLAG_SECURE:0);if(!r.h)return false;
  HINTERNET q=r.h;r.h=0;InterlockedExchangePointer(&request[k],q);struct End{int k;HINTERNET q;~End(){if(InterlockedCompareExchangePointer(&request[k],0,q)==q)WinHttpCloseHandle(q);}}end={k,q};
  if(!WinHttpSendRequest(q,L"Accept: application/vnd.github+json, application/octet-stream\r\n",(DWORD)-1,0,0,0,0)||!WinHttpReceiveResponse(q,0))return false;
  DWORD code=0,n=sizeof code;if(!WinHttpQueryHeaders(q,WINHTTP_QUERY_STATUS_CODE|WINHTTP_QUERY_FLAG_NUMBER,0,&code,&n,0)||code!=200)return false;
  std::vector<BYTE>b(65536);for(;;){DWORD k=0;if(!WinHttpReadData(q,b.data(),(DWORD)b.size(),&k))return false;if(!k)return true;if(!got(b.data(),k))return false;}}
static bool checkRelease(std::string&json){json.clear();return get(0,API_HOST,API_PORT,L"/repos/" REPO L"/releases/latest",API_PORT==INTERNET_DEFAULT_HTTPS_PORT,[&](BYTE*d,DWORD n){json.append((char*)d,n);return json.size()<2000000;})&&!json.empty()&&json[0]=='{';}
static bool numbers(const Str&v,int(&o)[4]){memset(o,0,sizeof o);int i=0,d=0;for(wchar_t c:v){if(c=='.'){if(!d||++i>3)return false;d=0;}else if(c>='0'&&c<='9'&&d<5){o[i]=o[i]*10+c-'0';d++;}else return false;}return d>0;}
static bool newer(const Str&a,const Str&b){int x[4],y[4];if(!numbers(a,x)||!numbers(b,y))return false;for(int i=0;i<4;i++)if(x[i]!=y[i])return x[i]>y[i];return false;}
/* "version|url|sha256|size" from the page. Nothing in it is trusted: it has to be exactly this project's file for that version */
static bool readRelease(const Str&s,Release&r){Str p[4];int i=0;for(wchar_t c:s){if(c=='|'){if(++i>3)return false;}else p[i]+=c;}if(i!=3)return false;
  int v[4];if(!numbers(p[0],v)||p[1]!=Str(DOWNLOADS L"v")+p[0]+L"/Timeline-Tweaks-v"+p[0]+L".zip")return false;
  if(p[2].size()!=64)return false;for(wchar_t c:p[2])if(!(c>='0'&&c<='9'||c>='a'&&c<='f'))return false;
  r.version=p[0];r.url=p[1];r.sha=p[2];r.size=(DWORD)_wtoi(p[3].c_str());return r.size>1000&&r.size<60000000;}
static bool isDir(const Str&p){DWORD a=GetFileAttributesW(p.c_str());return a!=INVALID_FILE_ATTRIBUTES&&(a&FILE_ATTRIBUTE_DIRECTORY);}
static bool isFile(const Str&p){DWORD a=GetFileAttributesW(p.c_str());return a!=INVALID_FILE_ATTRIBUTES&&!(a&FILE_ATTRIBUTE_DIRECTORY);}
template<class F>static void files(const Str&d,const wchar_t*mask,F f){WIN32_FIND_DATAW w;HANDLE h=FindFirstFileW((d+mask).c_str(),&w);if(h==INVALID_HANDLE_VALUE)return;do if(wcscmp(w.cFileName,L".")&&wcscmp(w.cFileName,L".."))f(w);while(FindNextFileW(h,&w));FindClose(h);}
/* the "update" folder, made and emptied by this program. d ends with a backslash; links are removed, never followed */
#define MARK L"timeline-tweaks.update"
static bool clear(const Str&d,int deep=0){bool all=deep<9;if(all)files(d,L"*",[&](WIN32_FIND_DATAW&w){Str p=d+w.cFileName;if(!deep&&!_wcsicmp(w.cFileName,MARK))return;   // the mark goes last
    if(!(w.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)){SetFileAttributesW(p.c_str(),FILE_ATTRIBUTE_NORMAL);if(!DeleteFileW(p.c_str()))all=false;}
    else{if(!(w.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT))clear(p+L"\\",deep+1);if(!RemoveDirectoryW(p.c_str()))all=false;}});return all;}
static Str updateDir(){return Str(dir)+L"update\\";}
static bool ours(const Str&u){return isDir(u)&&isFile(u+MARK);}
/* the only files an update touches */
static const wchar_t*const PARTS[]={EXE,DLL,L"WebView2Loader.dll"};
/* put the files of the last swap back. "swap" holds the name of the folder they were moved to, and exists only while a swap is not finished */
static bool undo(){Str u=updateDir();wchar_t o[64];GetPrivateProfileStringW(L"swap",L"old",L"",o,64,(u+L"swap").c_str());if(!ours(u)||!*o)return false;bool ok=true;
  for(auto p:PARTS){Str old=u+o+L"\\"+p,now=Str(dir)+p;if(!isFile(old))continue;bool back=false;
    for(int i=0;i<20&&!back;i++){if(isFile(now)){Str away=u+L"away"+std::to_wstring(GetTickCount()+i)+p;MoveFileW(now.c_str(),away.c_str());}back=MoveFileW(old.c_str(),now.c_str())!=0;if(!back)Sleep(100);}if(!back)ok=false;}
  if(ok)DeleteFileW((u+L"swap").c_str());return ok;}
/* at every start: a swap cut off half way (power, log off) is taken back */
static void recover(){if(isFile(updateDir()+L"swap"))undo();}
/* once the window works: the old files are not needed any more. What is still in use goes the next time */
static void cleanUp(){Str u=updateDir();if(ours(u)&&!isFile(u+L"swap")&&clear(u)){DeleteFileW((u+MARK).c_str());RemoveDirectoryW(u.c_str());}}
/* progress(percent) returns false to stop. LOST: no connection or stopped, worth another try later. BUSY: this PC did not let it, worth a few tries. WRONG: not the right files, never again */
enum Got{GOT,LOST,BUSY,WRONG};
template<class F>static Got download(const Release&r,F progress){
  Str u=updateDir();if(isDir(u)&&!ours(u)){bool empty=true;files(u,L"*",[&](WIN32_FIND_DATAW&){empty=false;});if(!empty)return BUSY;}   // a folder of the person's own: leave it alone
  if(isDir(u))clear(u);CreateDirectoryW(u.c_str(),0);HANDLE mk=CreateFileW((u+MARK).c_str(),GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0);if(mk==INVALID_HANDLE_VALUE)return BUSY;CloseHandle(mk);
  HANDLE f=CreateFileW((u+L"package.zip").c_str(),GENERIC_WRITE,0,0,CREATE_ALWAYS,0,0);if(f==INVALID_HANDLE_VALUE)return BUSY;
  BCRYPT_ALG_HANDLE a=0;BCRYPT_HASH_HANDLE h=0;bool ok=BCryptOpenAlgorithmProvider(&a,BCRYPT_SHA256_ALGORITHM,0,0)>=0&&BCryptCreateHash(a,&h,0,0,0,0,0)>=0;DWORD n=0;
  URL_COMPONENTS c={sizeof c};wchar_t host[100],what[500];c.lpszHostName=host;c.dwHostNameLength=100;c.lpszUrlPath=what;c.dwUrlPathLength=500;ok=ok&&WinHttpCrackUrl(r.url.c_str(),0,0,&c);
  ok=ok&&get(1,host,c.nPort,what,c.nScheme==INTERNET_SCHEME_HTTPS,[&](BYTE*d,DWORD k){DWORD w=0;n+=k;return n<=r.size&&BCryptHashData(h,d,k,0)>=0&&WriteFile(f,d,k,&w,0)&&w==k&&progress((int)(n*100.0/r.size));});
  CloseHandle(f);BYTE o[32];wchar_t x[65]=L"";if(ok&&n==r.size&&BCryptFinishHash(h,o,32,0)>=0)for(int i=0;i<32;i++)wsprintfW(x+i*2,L"%02x",o[i]);
  if(h)BCryptDestroyHash(h);if(a)BCryptCloseAlgorithmProvider(a,0);return !ok||n<r.size?LOST:r.sha==x?GOT:WRONG;}
static Str fileVersion(const Str&p){static BYTE b[8192];VS_FIXEDFILEINFO*f=0;UINT l;if(!GetFileVersionInfoW(p.c_str(),0,sizeof b,b)||!VerQueryValueW(b,L"\\",(void**)&f,&l))return L"";wchar_t s[64];wsprintfW(s,L"%d.%d.%d",HIWORD(f->dwFileVersionMS),LOWORD(f->dwFileVersionMS),HIWORD(f->dwFileVersionLS));return s;}
#define STILL_RUNNING 99999
static Got install(const Release&r){
  Str u=updateDir(),out=u+L"new\\";CreateDirectoryW(out.c_str(),0);wchar_t sys[300];GetSystemDirectoryW(sys,280);Str tar=Str(sys)+L"\\tar.exe",cmd=L"tar.exe -xf ..\\package.zip";   // tar is part of Windows and reads zip files
  std::vector<wchar_t>line(cmd.begin(),cmd.end());line.push_back(0);STARTUPINFOW si={sizeof si};PROCESS_INFORMATION pi;if(!CreateProcessW(tar.c_str(),line.data(),0,0,0,CREATE_NO_WINDOW,0,out.c_str(),&si,&pi))return BUSY;
  DWORD code=1;if(WaitForSingleObject(pi.hProcess,60000)==WAIT_OBJECT_0)GetExitCodeProcess(pi.hProcess,&code);else{TerminateProcess(pi.hProcess,1);WaitForSingleObject(pi.hProcess,3000);code=STILL_RUNNING;}CloseHandle(pi.hThread);CloseHandle(pi.hProcess);if(code)return code==STILL_RUNNING?BUSY:WRONG;
  if(!isFile(out+EXE))out+=L"Timeline Tweaks\\";   // the zip has one folder with everything in it
  for(auto p:PARTS)if(!isFile(out+p))return WRONG;if(fileVersion(out+EXE)!=r.version)return WRONG;
  Turn one(30000);if(!one.got)return BUSY;            // never while a mod is being turned on
  Str name=L"old"+std::to_wstring(GetTickCount()),old=u+name+L"\\";if(!CreateDirectoryW(old.c_str(),0)||!WritePrivateProfileStringW(L"swap",L"old",name.c_str(),(u+L"swap").c_str()))return BUSY;WritePrivateProfileStringW(0,0,0,(u+L"swap").c_str());
  bool ok=true;for(auto p:PARTS){Str now=Str(dir)+p;if(ok&&isFile(now))ok=MoveFileW(now.c_str(),(old+p).c_str())!=0;if(ok)ok=MoveFileW((out+p).c_str(),now.c_str())!=0;}   // only renames on the same disk; a file in use can be renamed too
  if(!ok){undo();return BUSY;}return GOT;}
/* the new version was started: the swap is final */
static void keep(){DeleteFileW((updateDir()+L"swap").c_str());}
