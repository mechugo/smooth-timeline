// Merges InvalidateRect calls made while the host handles ONE mouse-wheel message.
// In-memory import-table hook of the main exe only; no host file or host function is modified.
#include "shared.h"
#pragma comment(lib,"version.lib")
#pragma comment(lib,"gdi32.lib")
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <initializer_list>
static Shared* S; static Shared dummy;
/* Automated tests build with /DTTW_TEST and feed keys and pointer through shared memory. Normal builds only ever use the real mouse and keyboard. */
#ifdef TTW_TEST
#define EMU (S->emu)
#define EMU_ON (&S->emu)
#define EMU_X (&S->emuX)
#define EMU_Y (&S->emuY)
#else
#define EMU 0
#define EMU_ON 0
#define EMU_X 0
#define EMU_Y 0
#endif
static DWORD owner=0; static bool active=false, inFlush=false;   // touched only by the thread that owns the scope
struct Pend{HWND h;int n;bool full;RECT r[32];};
static Pend P[16]; static int np=0;
static LONG64 now(){LARGE_INTEGER q;QueryPerformanceCounter(&q);return q.QuadPart;}
struct Hook{const char*name;void*fn;void*orig;void**slot;};
extern Hook H[];
enum{hInv,hUpd,hDispW,hDispA,hBegin,hGUR,hGURect,hVal,hValRgn,hInvRgn,hRedraw,hSWP,hShow,hDestroy,hScrollEx,hPeekW,hPeekA,hGetW,hGetA,hMsgWaitEx,hMsgWait,hGKS,hGAKS,hGCP,hSetCur,hN};
#define O(i,T) ((T)H[i].orig)
typedef BOOL(WINAPI*tInv)(HWND,const RECT*,BOOL);
static void lg(int t,HWND h,const RECT*r,int n,LONG64 us){if(!S->logOn||S->logN>=6000)return;auto&e=S->ev[S->logN];e.type=t;e.step=(LONG)S->wheel;e.h=(LONG64)h;if(r)e.r=*r;else SetRect(&e.r,-1,-1,-1,-1);e.n=n;e.us=(LONG)us;S->logN++;}
static bool mine(){return active&&owner==GetCurrentThreadId();}
static void realInv(HWND h,const RECT*r){lg(1,h,r,0,0);LONG64 t=now();O(hInv,tInv)(h,r,FALSE);S->invTicks+=now()-t;S->invReal++;}
// Horizontal scrolling leaves the track-header column unchanged, yet it is redrawn on every step.
// Mode 2 leaves that column out while scrolling and redraws it once when the scrolling stops.
static bool plain=false,noTrim=false; static HWND healH=0; static RECT healR,healQ; static UINT_PTR healT=0;
static void CALLBACK healProc(HWND,UINT,UINT_PTR id,DWORD){KillTimer(0,id);healT=0;if(healH&&IsWindow(healH)){O(hInv,tInv)(healH,&healQ,FALSE);O(hInv,tInv)(healH,&healR,FALSE);S->heals++;}healH=0;}
static HWND tl=0;static RECT gQ,gR;static int gTop=-1,gBot=0,gRight=0;/* gTop: -1 = not seen yet. In 2024 the ruler starts at row 0 */static bool learned=false,gStale=false;static RECT gCli;static HWND lastDown=0;
static void trim(Pend&p){
  if(S->mode<2||S->mode==3||!plain||p.full)return;
  for(int a=0;a<p.n;a++)for(int b=0;b<p.n;b++){RECT&q=p.r[a];RECT&r=p.r[b];
    if(a!=b&&q.bottom-q.top<=4&&q.bottom==r.top&&q.left>=100&&r.left<=8&&r.right>=q.right&&r.bottom-r.top>40&&q.right-q.left>100){
      tl=p.h;gQ=q;gR=r;learned=true;gStale=false;GetClientRect(p.h,&gCli);if(noTrim)return;
      if(healH&&healH!=p.h)return;
      RECT z=r; /* redraw the whole area together at the end, as Premiere does */ if(healH)UnionRect(&healR,&healR,&z);else healR=z;healQ=q;healH=p.h;
      
      r.left=q.left;S->trims++;healT=SetTimer(0,healT,150,healProc);return;}}}
static void flush(){
  if(!np||inFlush)return; inFlush=true;S->flushes++;
  for(int i=0;i<np;i++){Pend&p=P[i];if(!IsWindow(p.h))continue;trim(p);if(p.full)realInv(p.h,0);else for(int k=0;k<p.n;k++)realInv(p.h,&p.r[k]);}
  np=0;inFlush=false;}
static inline void F(){if(mine())flush();}
static bool in(const RECT&a,const RECT&b){return a.left>=b.left&&a.top>=b.top&&a.right<=b.right&&a.bottom<=b.bottom;}
static void learn(HWND h,const RECT*r){ // ruler top, scrollbar top and right edge, from the host's own requests
  if(!r||h!=tl)return;int H=r->bottom-r->top;
  if(abs(r->left-gQ.left)<=2&&r->top<gQ.top&&r->bottom>=gQ.top&&r->right-r->left>200)gTop=r->top;
  else if(r->left<=12&&r->top>gR.top+40&&abs(r->bottom-gR.bottom)<40&&r->right-r->left>300&&H<40)gBot=r->top;
  else if(r->left>=gQ.left&&r->right<gQ.right&&H>=4&&H<=60&&r->right>gRight)gRight=r->right;}
static short hist[2401];static RECT lastR;static HWND lastH=0;
static void note(HWND h,const RECT*r){if(!r||!tl||h!=tl){lastH=0;return;}
  if(lastH==h&&lastR.top==r->top&&lastR.bottom==r->bottom&&lastR.right-lastR.left==r->right-r->left&&r->left>gQ.left+1&&lastR.left>gQ.left+1){int d=r->left-lastR.left;if(d&&d>=-1200&&d<=1200)hist[d+1200]++;}
  lastR=*r;lastH=h;}
static int suggest(int*out){int n=0;for(;n<6;n++){int b=0;for(int i=1;i<2401;i++)if(hist[i]>hist[b])b=i;if(hist[b]<3)break;out[n]=b-1200;hist[b]=0;}memset(hist,0,sizeof hist);lastH=0;return n;}
static void add(HWND h,const RECT*r){learn(h,r);note(h,r);
  Pend*p=0;for(int i=0;i<np;i++)if(P[i].h==h)p=&P[i];
  if(!p){if(np==16)flush();p=&P[np++];p->h=h;p->n=0;p->full=false;}
  if(p->full)return;
  if(!r){p->full=true;p->n=0;return;}
  if(r->left>=r->right||r->top>=r->bottom)return;
  for(int k=0;k<p->n;k++)if(in(*r,p->r[k]))return;
  int w=0;for(int k=0;k<p->n;k++)if(!in(p->r[k],*r))p->r[w++]=p->r[k];p->n=w;
  if(p->n==32){RECT b=*r;for(int k=0;k<32;k++)UnionRect(&b,&b,&p->r[k]);p->r[0]=b;p->n=1;S->collapsed++;return;}
  p->r[p->n++]=*r;}
static BOOL WINAPI xInv(HWND h,const RECT*r,BOOL e){
  if(!mine())return O(hInv,tInv)(h,r,e);
  S->invCalls++;
  if(S->logOn==2)lg(4,h,r,0,0);
  if((S->mode!=1&&S->mode!=2&&S->mode!=4)||inFlush||!h||e){flush();LONG64 t=now();BOOL b=O(hInv,tInv)(h,r,e);S->invTicks+=now()-t;S->invReal++;return b;}
  add(h,r);return TRUE;}
static BOOL WINAPI xUpd(HWND h){typedef BOOL(WINAPI*T)(HWND);if(!mine())return O(hUpd,T)(h);flush();LONG64 t=now();BOOL b=O(hUpd,T)(h);S->updTicks+=now()-t;S->updCalls++;lg(3,h,0,0,(now()-t)/10);return b;}
typedef LRESULT(WINAPI*tDisp)(const MSG*);
static void unhook();
static LRESULT disp(const MSG*m,tDisp f);
static bool ui();
static LRESULT traced(const MSG*m,tDisp f){ // optional timeline of every message the UI thread handles
  if(EMU&&m&&m->message==WM_MOUSELEAVE&&ui())return 0;   /* tests only: the real pointer is elsewhere, keep the hover look */
  if(m&&m->message==WM_LBUTTONDOWN&&m->hwnd==tl&&tl){if(S->trN>6000)S->trN=0;S->tr=1;}
  bool up=m&&m->message==WM_LBUTTONUP;if(!S->tr||!m||(S->tid&&S->tid!=(LONG)GetCurrentThreadId()))return disp(m,f);
  LONG64 a=now();LONG id=m->message,h=(LONG)(LONG64)m->hwnd;LPARAM lp=m->lParam;LRESULT r=disp(m,f);LONG i=S->trN;if(i<8000){auto&t=S->trc[i];t.a=a;t.b=now();t.msg=id;t.hwnd=id==WM_MOUSEMOVE?(LONG)(short)LOWORD(lp):h;S->trN=i+1;}if(up)S->tr=0;return r;}
static LRESULT WINAPI xDispW(const MSG*m){return traced(m,O(hDispW,tDisp));}
static LRESULT WINAPI xDispA(const MSG*m){return traced(m,O(hDispA,tDisp));}
#define PASS(i,ret,sig,args) static ret WINAPI x##i sig{typedef ret(WINAPI*T)sig;F();return O(i,T)args;}
PASS(hBegin,HDC,(HWND a,LPPAINTSTRUCT b),(a,b))
static int WINAPI xhGUR(HWND a,HRGN b,BOOL c){typedef int(WINAPI*T)(HWND,HRGN,BOOL);F();int r=O(hGUR,T)(a,b,c);
  if(mine()&&S->logOn){static BYTE q[8192];DWORD z=GetRegionData(b,sizeof q,(RGNDATA*)q);if(z){auto d=(RGNDATA*)q;auto k=(RECT*)d->Buffer;for(DWORD i=0;i<d->rdh.nCount&&i<12;i++)lg(2,a,k+i,d->rdh.nCount,0);}}
  return r;}
PASS(hGURect,BOOL,(HWND a,LPRECT b,BOOL c),(a,b,c))
PASS(hVal,BOOL,(HWND a,const RECT*b),(a,b))
PASS(hValRgn,BOOL,(HWND a,HRGN b),(a,b))
PASS(hInvRgn,BOOL,(HWND a,HRGN b,BOOL c),(a,b,c))
PASS(hRedraw,BOOL,(HWND a,const RECT*b,HRGN c,UINT d),(a,b,c,d))
PASS(hSWP,BOOL,(HWND a,HWND b,int c,int d,int e,int f,UINT g),(a,b,c,d,e,f,g))
PASS(hShow,BOOL,(HWND a,int b),(a,b))
PASS(hDestroy,BOOL,(HWND a),(a))
PASS(hScrollEx,int,(HWND a,int b,int c,const RECT*d,const RECT*e,HRGN f,LPRECT g,UINT h),(a,b,c,d,e,f,g,h))
PASS(hPeekW,BOOL,(LPMSG a,HWND b,UINT c,UINT d,UINT e),(a,b,c,d,e))
PASS(hPeekA,BOOL,(LPMSG a,HWND b,UINT c,UINT d,UINT e),(a,b,c,d,e))
PASS(hGetW,BOOL,(LPMSG a,HWND b,UINT c,UINT d),(a,b,c,d))
PASS(hGetA,BOOL,(LPMSG a,HWND b,UINT c,UINT d),(a,b,c,d))
PASS(hMsgWaitEx,DWORD,(DWORD a,const HANDLE*b,DWORD c,DWORD d,DWORD e),(a,b,c,d,e))
PASS(hMsgWait,DWORD,(DWORD a,const HANDLE*b,BOOL c,DWORD d,DWORD e),(a,b,c,d,e))
/* what the host is told about keys and the pointer. Bits: 1 Alt, 2 Shift, 4 left button, 8 Ctrl */
static int bitOf(int v){switch(v){case VK_MENU:case VK_LMENU:return 1;case VK_SHIFT:case VK_LSHIFT:return 2;case VK_LBUTTON:return 4;case VK_CONTROL:case VK_LCONTROL:return 8;case VK_RMENU:case VK_RSHIFT:case VK_RCONTROL:return 16;}return 0;}
static bool ui(){return S->tid&&S->tid==(LONG)GetCurrentThreadId();}
struct Ov{bool on;BYTE m;POINT p;};static Ov ov={};
static SHORT WINAPI xGKS(int v){int b=bitOf(v);if(b&&ov.on&&ui())return (ov.m&b)?(SHORT)0xff80:0;if(b&&EMU&&ui())return (S->emuMods&b)?(SHORT)0xff80:0;return O(hGKS,SHORT(WINAPI*)(int))(v);}
static SHORT eff(int v){return xGKS(v);}
static SHORT WINAPI xGAKS(int v){int b=bitOf(v);if(b&&ov.on&&ui())return (ov.m&b)?(SHORT)0x8000:0;if(b&&EMU&&ui())return (S->emuMods&b)?(SHORT)0x8000:0;return O(hGAKS,SHORT(WINAPI*)(int))(v);}
static BOOL WINAPI xGCP(LPPOINT q){if(ov.on&&ui()){*q=ov.p;return TRUE;}if(EMU&&ui()){q->x=S->emuX;q->y=S->emuY;return TRUE;}return O(hGCP,BOOL(WINAPI*)(LPPOINT))(q);}
#include "cursor.inl"
static int ioHover=0;   // 1 the In/Out brackets are shown, 2 the arrows over an existing In or Out
static HCURSOR ioCursor(int k){static HCURSOR a=0;if(k==1&&!a)a=makeInOut();return k==1&&a?a:LoadCursorW(0,MAKEINTRESOURCEW(k==1?32515:32644));}
static HCURSOR WINAPI xSetCur(HCURSOR c){if(ui()){S->cur=(LONG64)c;S->curN++;if(EMU)return 0;if(ioHover)c=ioCursor(ioHover);}return O(hSetCur,HCURSOR(WINAPI*)(HCURSOR))(c);}
#define E(n,f) {n,(void*)f,0,0}
Hook H[]={E("InvalidateRect",xInv),E("UpdateWindow",xUpd),E("DispatchMessageW",xDispW),E("DispatchMessageA",xDispA),E("BeginPaint",xhBegin),E("GetUpdateRgn",xhGUR),E("GetUpdateRect",xhGURect),E("ValidateRect",xhVal),E("ValidateRgn",xhValRgn),E("InvalidateRgn",xhInvRgn),E("RedrawWindow",xhRedraw),E("SetWindowPos",xhSWP),E("ShowWindow",xhShow),E("DestroyWindow",xhDestroy),E("ScrollWindowEx",xhScrollEx),E("PeekMessageW",xhPeekW),E("PeekMessageA",xhPeekA),E("GetMessageW",xhGetW),E("GetMessageA",xhGetA),E("MsgWaitForMultipleObjectsEx",xhMsgWaitEx),E("MsgWaitForMultipleObjects",xhMsgWait),E("GetKeyState",xGKS),E("GetAsyncKeyState",xGAKS),E("GetCursorPos",xGCP),E("SetCursor",xSetCur)};
static bool put(void**slot,void*v){DWORD o;if(!VirtualProtect(slot,8,PAGE_READWRITE,&o))return false;InterlockedExchangePointer(slot,v);VirtualProtect(slot,8,o,&o);return true;}
/* every import entry that is replaced. Newer versions of Premiere Pro are one big exe; older ones keep the interface in DLLs next to it, each with its own entries */
struct Slot{void**at;void*was;int i;};static Slot L[160];static int lN=0;
static void unhook(){for(int k=0;k<lN;k++)if(L[k].at&&*L[k].at==H[L[k].i].fn)put(L[k].at,L[k].was);S->hooked=0;S->mode=0;}
static bool panning;
/* dragging the horizontal scrollbar or one of its round handles */
static struct{bool on;int part,x;}sbar;static int barH=0;   // barH: height of the thumb last seen, 13 at 100% display scaling
static bool zoomBar(HWND h,int&y,int&x0,int&x1,int deep);static bool ecView(HWND h,int y,int x0,int x1,int&k0,int&k1);
static bool vFind(HWND h,int cy,int&cx,int&k0,int&k1,int&r0,int&r1);static struct{bool on;int y,at;}vbar;   // dragging a vertical scrollbar; at: a row inside its track
static void barStop(){if(sbar.on){sbar.on=false;smBarEnd();}if(vbar.on){vbar.on=false;vsBarEnd();}}
/* dragging the playhead in the ruler */
static struct{bool on;int x;HWND th;WPARAM tid;}phd;/* th, tid: the timer the host scrolls from */static int gRightEdge();
static void headStop(bool now_){if(phd.on){phd.on=false;smHeadEnd(now_);}}
static bool onMarker(POINT);static bool range(int&,int&);static int splitY();
static bool onOther(int x,int cy){POINT c={x,cy};int a,b;return onMarker(c)||(cy<splitY()&&range(a,b)&&(abs(x-a)<=6||abs(x-b)<=6));}   // a marker or an In/Out edge is taken instead
static const BYTE LBT_=4;
/* how far past the right edge the pointer has to be before the host scrolls: up to 2026 Premiere Pro starts some pixels later than 2027 */
static int hostMajor(){static int v=-1;if(v<0){v=0;wchar_t p[600];static BYTE b[8192];VS_FIXEDFILEINFO*i=0;UINT l;if(GetModuleFileNameW(0,p,600)&&GetFileVersionInfoW(p,0,sizeof b,b)&&VerQueryValueW(b,L"\\",(void**)&i,&l))v=HIWORD(i->dwFileVersionMS);}return v;}
static int edgeOut(){int v=hostMajor();return v&&v<=26?20:12;}
/* the interface was redrawn in 2025. Before, the scrollbars were darker (thumb 49 on a track of 29) and their handles at most 138 bright */
static bool oldLook(){static int v=-1;if(v<0){int m=hostMajor();v=m&&m<=24;smOldLook=v==1;}return v==1;}
static void headTry(){ // the host may move its playhead a moment after the press: keep trying while the button is down
  if(smHeadOn())return;O(hUpd,BOOL(WINAPI*)(HWND))(tl);POINT o={0,0};ClientToScreen(tl,&o);if(smHeadStart(tl,gQ.top,gQ.left+2,gRightEdge(),phd.x,o.x,EMU_ON,EMU_X))S->vN[4]++;}
static LRESULT barDown(const MSG*m,tDisp f){int x=(short)LOWORD(m->lParam),cy=(short)HIWORD(m->lParam),y,x0,x1,k0,k1;barStop();headStop(true);
  if(S->mode==4&&!ov.on&&m->message==WM_LBUTTONDOWN&&tl&&m->hwnd==tl&&!gStale&&smReady(tl)&&cy>=gTop&&cy<gQ.bottom&&x>=gQ.left&&x<gRightEdge()&&!onOther(x,cy)){LRESULT r=f(m);
    if(IsWindow(tl)&&(EMU||GetKeyState(VK_LBUTTON)<0)){phd.on=true;phd.x=x;phd.th=0;headTry();}return r;}
  if(S->mode==4&&tl&&m->hwnd==tl&&!gStale&&smReady(tl)&&x>=gR.right-44&&cy>gQ.bottom&&cy<gR.bottom-24){int cx,r0,r1;bool ok=vFind(tl,cy,cx,k0,k1,r0,r1)&&abs(x-cx)<=7&&cy>r0+7&&cy<r1-7;
    POINT p={x,cy};ClientToScreen(tl,&p);LRESULT r=f(m);if(ok&&IsWindow(tl)&&(EMU||GetKeyState(VK_LBUTTON)<0)&&vsBarStart(tl,cx,k0,k1,r0,r1,p.y,EMU_ON,EMU_Y)){vbar.on=true;vbar.y=cy;vbar.at=(k0+k1)/2;S->vN[0]++;}else S->vN[1]++;return r;}
  bool hit=S->mode==4&&tl&&m->hwnd==tl&&!gStale&&smReady(tl)&&cy>=gR.bottom-34&&zoomBar(tl,y,x0,x1,62)&&barH>=11&&barH<=14&&abs(cy-y)<=9&&x>=x0-8&&x<=x1+8&&ecView(tl,y,x0,x1,k0,k1);
  POINT p={x,cy};ClientToScreen(tl,&p);LRESULT r=f(m);
  if(hit&&m->message==WM_LBUTTONDBLCLK)hit=IsWindow(tl)&&zoomBar(tl,y,x0,x1,62)&&x>=x0-8&&x<=x1+8&&ecView(tl,y,x0,x1,k0,k1);   // it may have changed the zoom
  if(hit&&IsWindow(tl)&&(EMU||GetKeyState(VK_LBUTTON)<0)){int part=abs(x-x0)<=8?1:abs(x-x1)<=8?2:0;
    if(smBarStart(tl,part,y,x0,x1,k0,k1,p.x,EMU_ON,EMU_X)){sbar.on=true;sbar.part=part;sbar.x=x;S->barN[0]++;}else S->barN[1]++;}
  else if(tl&&m->hwnd==tl&&cy>=gR.bottom-34)S->barN[3]++;   // pressed on the scrollbar row but not recognised
  return r;}
/* Shift + wheel: the host sometimes draws the step a moment later; keep the pictures up and glide when it comes */
static struct{UINT_PTR t;int g;DWORD at;int idle;}late={};
static void CALLBACK lateProc(HWND,UINT,UINT_PTR id,DWORD){if(active)return;bool ok=!panning&&S->mode==4&&IsWindow(tl);
  if(ok&&vsPoll(tl,late.g)){late.at=GetTickCount();late.idle=0;return;}   // there may be another one behind it
  DWORD t=GetTickCount()-late.at;late.idle++;if(!ok||(t>300&&late.idle>=8)||t>1000){KillTimer(0,id);late.t=0;if(!vpLive())vpHold(false);}}
static LRESULT core(const MSG*m,tDisp f){
  if(m){UINT q=m->message;if(q==WM_LBUTTONDOWN||q==WM_RBUTTONDOWN||q==WM_MBUTTONDOWN||q==WM_LBUTTONDBLCLK)lastDown=m->hwnd;else if(q==WM_KEYDOWN)lastDown=0;} /* which panel the host considers active */
  DWORD t=GetCurrentThreadId();
  if(mine()){flush();active=false;LRESULT r=0;__try{r=f(m);}__finally{active=true;}return r;}   // nested loop: no deferral inside it
  if(S->mode==3){smRelease();unhook();return f(m);}
  if(m&&((m->message>=WM_LBUTTONDOWN&&m->message<=WM_MBUTTONDBLCLK&&m->message!=WM_LBUTTONUP&&m->message!=WM_RBUTTONUP&&m->message!=WM_MBUTTONUP)||(m->message==WM_KEYDOWN&&m->wParam!=VK_SHIFT&&m->wParam!=VK_CONTROL)))smCancel();   /* a held Shift or Ctrl repeats itself: part of the gesture */
  if((sbar.on||vbar.on)&&ui()&&m&&(S->mode!=4||!IsWindow(tl)||(m->message==WM_MOUSEMOVE&&!EMU&&!(m->wParam&MK_LBUTTON))))barStop();
  if(m&&(m->message==WM_LBUTTONDOWN||m->message==WM_LBUTTONDBLCLK)&&!active&&ui())return barDown(m,f);
  if(phd.on&&m&&ui()&&!active){UINT q=m->message;
    if(S->mode!=4||!IsWindow(tl)||q==WM_MOUSEWHEEL||q==WM_MOUSEHWHEEL||q==WM_KEYDOWN||(q==WM_MOUSEMOVE&&!EMU&&!(m->wParam&MK_LBUTTON)))headStop(true);
    else if(q==WM_MOUSEMOVE||q==WM_TIMER||q==WM_LBUTTONUP){
      int x=q==WM_TIMER?phd.x:(short)LOWORD(m->lParam);phd.x=x;if(EMU)x=phd.x;
      POINT c;if(q==WM_TIMER&&xGCP(&c)){ScreenToClient(tl,&c);phd.x=x=c.x;}
      /* at an edge the host scrolls about six views per second from a timer. Let it go on only as fast as the pictures should move:
         half a view per second at the edge, up to two views with the pointer 300 px outside */
      int lo=gQ.left+2,hi=gRightEdge(),out=x<lo?lo-x:x>hi?x-hi:0;double view=hi-lo,v=view*(.5+1.5*min(1.0,out/300.0));smHeadSpeed(v);
      bool scroller=q==WM_TIMER&&m->hwnd==phd.th&&m->wParam==phd.tid&&phd.th!=(HWND)-1;
      if(smHeadOn()&&(x<=lo+4||x>=hi-4)&&(scroller||(q==WM_MOUSEMOVE&&out>4))&&smHeadLeft()>max(v*.1,50.0))return 0;
      owner=t;active=true;np=0;plain=false;LONG64 c0=S->invCalls;LRESULT r=0;
      /* the further outside the pointer, the larger the host's jumps: it only ever sees it just past the edge */
      MSG n=*m;Ov keep=ov;if(out>edgeOut()&&smHeadOn()){int cx=x<lo?lo-12:hi+edgeOut();POINT s={cx,0};ClientToScreen(tl,&s);POINT g={0,0};xGCP(&g);ov.on=true;ov.m=q==WM_LBUTTONUP?0:LBT_;ov.p.x=s.x;ov.p.y=g.y;if(q!=WM_TIMER)n.lParam=MAKELPARAM(cx,HIWORD(m->lParam));}
      __try{r=f(&n);}__finally{ov=keep;flush();active=false;}
      if(IsWindow(tl)&&(S->invCalls!=c0||q==WM_LBUTTONUP)){
        if(!smHeadOn()){if(q!=WM_LBUTTONUP)headTry();}
        else{O(hUpd,BOOL(WINAPI*)(HWND))(tl);if(smHeadStep(tl,x)&&q==WM_TIMER){phd.th=m->hwnd;phd.tid=m->wParam;}}}
      if(q==WM_LBUTTONUP)headStop(false);return r;}}
  bool bar=sbar.on&&m&&m->hwnd==tl&&(m->message==WM_LBUTTONUP||(m->message==WM_MOUSEMOVE&&(short)LOWORD(m->lParam)!=sbar.x));
  bool vdr=vbar.on&&m&&m->hwnd==tl&&(m->message==WM_LBUTTONUP||(m->message==WM_MOUSEMOVE&&(short)HIWORD(m->lParam)!=vbar.y));
  if(!m||(m->message!=WM_MOUSEWHEEL&&m->message!=WM_MOUSEHWHEEL&&!bar&&!vdr)||active||(S->tid&&S->tid!=(LONG)t))return f(m);
  bool shift=eff(VK_SHIFT)<0,ctrl=eff(VK_CONTROL)<0;noTrim=shift&&!bar;
  bool vert=ctrl&&panning&&!bar;if(vert||(panning&&vpOn()))noTrim=true;
  plain=!(LOWORD(m->wParam)&(MK_LBUTTON|MK_RBUTTON|MK_MBUTTON))&&(!ctrl||vert);if(bar)plain=true;
  bool zoom=eff(VK_MENU)<0,sm=S->mode==4&&plain&&tl&&IsWindow(tl);
  /* up and down: Ctrl + wheel as the host knows it, or the scrollbar at the right */
  bool vs=false;int vg=0,v0=0,vy=0;double vk=0;if(vdr){sm=false;plain=false;}
  if(S->mode==4&&tl&&m->hwnd==tl&&!panning&&(vdr||(m->message==WM_MOUSEWHEEL&&ctrl&&!shift&&!zoom&&!(LOWORD(m->wParam)&(MK_LBUTTON|MK_RBUTTON|MK_MBUTTON))))){
    POINT c={(short)LOWORD(m->lParam),(short)HIWORD(m->lParam)};if(!vdr)ScreenToClient(tl,&c);else c.y=vbar.at;int cx,k0,k1,r0,r1;
    if(c.y>gQ.bottom&&c.y<gR.bottom-24&&vFind(tl,c.y,cx,k0,k1,r0,r1)&&c.y>=k0-5&&c.y<=k1+5&&(r0>k0+8||r1<k1-8)){RECT z={0,k0-4,cx-6,k1+5};vs=vsBegin(tl,z);v0=r0;vy=c.y;vk=(double)(k1-k0+9)/(r1-r0);vg=(short)HIWORD(m->wParam)>0?1:-1;S->vN[vs?2:3]++;}}
  if(!sm&&!vs)smCancel();
  S->tid=t;owner=t;active=true;np=0;LONG64 a=now();LRESULT r=0;learned=false;
  if(sm)smBegin(tl);
  __try{r=f(m);}__finally{
    flush();
    if((sm&&(learned||bar))||vs||vdr||(S->mode==2&&learned&&tl&&IsWindow(tl)&&(gTop<0||!gRight))){O(hUpd,BOOL(WINAPI*)(HWND))(tl);flush();}   // the ruler is repainted late by the host; bring it in step
    active=false;S->wheel++;S->wheelTicks+=now()-a;if(AbnormalTermination())smStepDone();}
  POINT cp={(short)LOWORD(m->lParam),(short)HIWORD(m->lParam)};if(sm)ScreenToClient(tl,&cp);int cxs=cp.x;
  int cd[6],nc=suggest(cd);S->hz=smHz;smTestHz=S->testHz;
  if(vdr){int cx,k0,k1,r0,r1;vbar.y=(short)HIWORD(m->lParam);POINT p={0,vbar.y};if(IsWindow(tl)){ClientToScreen(tl,&p);if(vFind(tl,vbar.at,cx,k0,k1,r0,r1))vsBarStep(tl,p.y,r0);}smStepDone();if(m->message==WM_LBUTTONUP)barStop();return r;}
  if(vs){int cx,k0,k1,r0,r1;bool th=IsWindow(tl)&&vFind(tl,vy,cx,k0,k1,r0,r1);double est=th?-(r0-v0)*vk:0;bool lt=th&&est==0&&(vg>0?r0>k0+8:r1<k1-7);if(lt)vpHold(true);
    vsEnd(tl,vg,est);smStepDone();if(lt||late.t){late.g=vg;late.at=GetTickCount();late.idle=0;if(!late.t)late.t=SetTimer(0,0,10,lateProc);if(!late.t)vpHold(false);}return r;}
  if(bar){int y,x0,x1;sbar.x=(short)LOWORD(m->lParam);POINT p={sbar.x,0};if(IsWindow(tl)){ClientToScreen(tl,&p);if(sm&&zoomBar(tl,y,x0,x1,62))smBarStep(tl,p.x,x0,x1);}S->barN[2]++;
    smStepDone();if(m->message==WM_LBUTTONUP)barStop();return r;}
  if(sm){
    if(learned&&gTop>=0&&gBot&&gRight>gQ.left+200){RECT g={gQ.left+1,gTop,min(gRight,(int)gR.right-20),min(gBot+5,(int)gR.bottom)};
      static RECT last;if(EqualRect(&g,&last)||!smReady(tl)){last=g;smEnd(tl,zoom,vert?0:(short)HIWORD(m->wParam),cd,shift?nc:-1,cxs);smGeometry(tl,g);}else{last=g;smCancel();smGeometry(tl,g);}}
    else smEnd(tl,zoom,vert?0:(short)HIWORD(m->wParam),cd,shift?nc:-1,cxs);}
  smStepDone();
  return r;}
#include "nav.inl"
static LRESULT disp(const MSG*m,tDisp f){oldLook();
  if(m&&!S->tid&&(m->message==WM_MOUSEWHEEL||m->message==WM_MOUSEMOVE))S->tid=GetCurrentThreadId();
  if(m&&ui()){if(m->message==WM_MOUSELEAVE&&m->hwnd==tl)ioHover=0;LRESULT r=0;if(nav(m,f,&r)){if(m->message==WM_MOUSEMOVE)ioPointer(m);return r;}}
  LRESULT q=core(m,f);if(m&&S->nav&&m->message==WM_MOUSEMOVE&&ui()&&tl)toolWatch(m,false);if(m&&ui()&&m->message==WM_MOUSEMOVE)ioPointer(m);return q;}
static Start noStart,*T0=&noStart;   // where the DLL says how far it came
static bool stop(LONG s){T0->step=s;return false;}
static bool collect(HMODULE m){   // the entries of one module. false: it has no import table
  BYTE*b=(BYTE*)m;auto nt=(IMAGE_NT_HEADERS*)(b+((IMAGE_DOS_HEADER*)b)->e_lfanew);auto d=nt->OptionalHeader.DataDirectory[1];if(!d.Size)return false;
  for(auto im=(IMAGE_IMPORT_DESCRIPTOR*)(b+d.VirtualAddress);im->Name;im++){
    if(_stricmp((char*)b+im->Name,"user32.dll")||!im->OriginalFirstThunk)continue;
    auto n=(IMAGE_THUNK_DATA*)(b+im->OriginalFirstThunk);auto a=(void**)(b+im->FirstThunk);
    for(;n->u1.AddressOfData;n++,a++){if(IMAGE_SNAP_BY_ORDINAL(n->u1.Ordinal))continue;auto nm=((IMAGE_IMPORT_BY_NAME*)(b+n->u1.AddressOfData))->Name;
      for(int i=0;i<hN;i++)if(!strcmp(nm,H[i].name)&&lN<160){L[lN++]={a,*a,i};if(!H[i].slot){H[i].slot=a;H[i].orig=*a;}}}}
  return true;}
/* where older versions (seen in 25.6) keep the interface. Only these: other programs' plug-ins stay as they are */
static const wchar_t*const PARTS[]={L"dvaui.dll",L"Frontend.dll",L"UIFramework.dll",L"HandlerTimeline.dll",L"HandlerEffectControls.dll",L"dvaworkspace.dll",L"dvacore.dll"};
static bool install(){
  HMODULE u=GetModuleHandleW(L"user32.dll"),exe=GetModuleHandleW(0);if(!collect(exe))return stop(3);
  if(!H[hInv].slot){wchar_t f[640];DWORD n=GetModuleFileNameW(exe,f,600);wchar_t*e=n&&n<600?wcsrchr(f,L'\\'):0;
    if(e)for(auto p:PARTS){lstrcpyW(e+1,p);if(HMODULE m=GetModuleHandleW(f))collect(m);}}   // with the full path: a file of that name from another folder is not Premiere Pro's
  // need the essentials, and refuse if somebody else already hooked InvalidateRect
  T0->missing=(H[hInv].slot?0:1)|(H[hUpd].slot?0:2)|(H[hDispW].slot||H[hDispA].slot?0:4);if(T0->missing)return stop(4);
  void*real=(void*)GetProcAddress(u,"InvalidateRect");for(int k=0;k<lN;k++)if(L[k].i==hInv&&L[k].was!=real){
    HMODULE o=0;wchar_t f[600]=L"";if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,(LPCWSTR)L[k].was,&o))GetModuleFileNameW(o,f,599);
    const wchar_t*n=wcsrchr(f,L'\\');lstrcpynW(T0->who,n?n+1:f,64);return stop(5);}
  for(int i=0;i<hN;i++)if(!H[i].orig)H[i].orig=(void*)GetProcAddress(u,H[i].name);   // not used by the host, but the mod may call it
  int c=0;auto gate=[](int i){return i==hDispW||i==hDispA;};
  for(int g=0;g<2;g++)for(int k=lN-1;k>=0;k--)if(gate(L[k].i)==(g==1)&&put(L[k].at,H[L[k].i].fn))c++;   // the gate goes in last
  S->hooked=c;return true;}
BOOL APIENTRY DllMain(HMODULE m,DWORD why,LPVOID){
  if(why==DLL_PROCESS_ATTACH){DisableThreadLibraryCalls(m);S=&dummy;
    wchar_t n[64];wsprintfW(n,SHNAME,GetCurrentProcessId());
    wchar_t q[64];wsprintfW(q,STNAME,GetCurrentProcessId());HANDLE t=OpenFileMappingW(FILE_MAP_ALL_ACCESS,0,q);void*tv=t?MapViewOfFile(t,FILE_MAP_ALL_ACCESS,0,0,sizeof(Start)):0;if(tv)T0=(Start*)tv;T0->step=1;
    auto done=[&](BOOL r){T0=&noStart;if(tv)UnmapViewOfFile(tv);if(t)CloseHandle(t);return r;};
    HANDLE h=CreateFileMappingW(INVALID_HANDLE_VALUE,0,PAGE_READWRITE,0,sizeof(Shared),n);DWORD e=GetLastError();if(!h||e==ERROR_ALREADY_EXISTS){T0->error=e;stop(2);if(h)CloseHandle(h);return done(FALSE);}
    S=(Shared*)MapViewOfFile(h,FILE_MAP_ALL_ACCESS,0,0,sizeof(Shared));if(!S){T0->error=GetLastError();stop(2);S=&dummy;CloseHandle(h);return done(FALSE);}
    S->magic=0x50505243;smInit(&S->sm);if(!install()){UnmapViewOfFile(S);S=&dummy;CloseHandle(h);return done(FALSE);}T0->step=9;done(TRUE);}
  return TRUE;}
