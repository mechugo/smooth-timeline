// ---- pixels of a panel ----
struct Shot{int w,h;DWORD*p;DWORD at(int x,int y)const{return x>=0&&y>=0&&x<w&&y<h?p[y*w+x]:0;}};
static int R_(DWORD c){return c>>16&255;}static int G_(DWORD c){return c>>8&255;}static int B_(DWORD c){return c&255;}
static bool shot(HWND h,RECT a,Shot&s){static HDC dc=0;static HBITMAP bm=0;static DWORD*bits=0;static int bw=0,bh=0;s.w=a.right-a.left;s.h=a.bottom-a.top;if(s.w<4||s.h<1||s.w>8000||s.h>400)return false;
  if(!dc)dc=CreateCompatibleDC(0);if(bw!=s.w||bh!=s.h){BITMAPINFO bi={{40,s.w,-s.h,1,32}};void*px=0;HBITMAP n=CreateDIBSection(0,&bi,0,&px,0,0);if(!n)return false;SelectObject(dc,n);if(bm)DeleteObject(bm);bm=n;bits=(DWORD*)px;bw=s.w;bh=s.h;}
  HDC d=GetDC(h);BitBlt(dc,0,0,s.w,s.h,d,a.left,a.top,SRCCOPY);ReleaseDC(h,d);GdiFlush();s.p=bits;return true;}

// ---- which panel is this? ----
static bool isPanel(HWND h){wchar_t t[48];return GetWindowTextW(h,t,48)&&!wcscmp(t,L"DroverLord - TabPanel Window");}
static BOOL CALLBACK subProc(HWND h,LPARAM p){wchar_t t[24];if(GetWindowTextW(h,t,24)&&!wcscmp(t,L"SubWindow")&&IsWindowVisible(h)){RECT r;GetWindowRect(h,&r);if(r.right-r.left>=160&&r.bottom-r.top>=120){*(HWND*)p=h;return FALSE;}}return TRUE;}
static HWND imageOf(HWND panel){HWND h=0;EnumChildWindows(panel,subProc,(LPARAM)&h);return h;}   // monitors hold their picture in a child window
/* zoom bar with a round handle at each end (timeline and Effect Controls): row and handle centres in client coordinates */
static bool zoomBar(HWND h,int&y,int&x0,int&x1,int deep){RECT q;GetClientRect(h,&q);int hh=min(deep,(int)q.bottom);Shot s;RECT a={0,q.bottom-hh,q.right,q.bottom};if(!shot(h,a,s))return false;
  const bool old=oldLook();const int lo_=old?44:60,lit_=old?118:140;auto grey=[&](DWORD c){int l=min(R_(c),min(G_(c),B_(c))),u=max(R_(c),max(G_(c),B_(c)));return l>=lo_&&u<=(old?110:135)&&u-l<6;};   /* the thumb is brighter while the pointer is on it */auto lit=[&](DWORD c){return min(R_(c),min(G_(c),B_(c)))>lit_;};
  for(int row=4;row<s.h-6;row++){int run=0;for(int x=0;x<=s.w;x++){if(x<s.w&&grey(s.at(x,row))&&(!run||abs(R_(s.at(x,row))-R_(s.at(x-1,row)))<=4)){run++;continue;}
      if(run>=6){int l=x-run,rr=x-1,nl=0,nr=0;for(int i=1;i<=13;i++){nl+=lit(s.at(l-i,row));nr+=lit(s.at(rr+i,row));}
        if(nl>=2&&nr>=2){int ca=0,cb=0;for(int k=1;k<8;k++){ca+=lit(s.at(l-6,row-k))||lit(s.at(l-7,row-k));cb+=lit(s.at(l-6,row+k))||lit(s.at(l-7,row+k));}
          if(ca&&cb&&grey(s.at((l+rr)/2,row-4))&&grey(s.at((l+rr)/2,row+4))){int c=(l+rr)/2,t=row,u=row;while(grey(s.at(c,t-1)))t--;while(grey(s.at(c,u+1)))u++;y=a.top+(t+u)/2;barH=u-t+1;t=(t+u)/2;int lo=c,hi=c;while(lo>0&&!lit(s.at(lo,t)))lo--;while(hi<s.w&&!lit(s.at(hi,t)))hi++;x0=lo-5;x1=hi+5;return true;}}}
      run=0;}}
  return false;}
/* vertical scrollbar next to client row cy: centre column, ends of its track, centres of its two round handles */
static bool vFind(HWND h,int cy,int&cx,int&k0,int&k1,int&r0,int&r1){static HDC dc=0;static HBITMAP bm=0;static DWORD*px=0;static int bh=0;RECT q;GetClientRect(h,&q);const int w=48;int n=q.bottom;if(q.right<200||n<60||n>6000||cy<0||cy>=n)return false;
  if(!dc)dc=CreateCompatibleDC(0);if(bh!=n){BITMAPINFO bi={{40,w,-n,1,32}};void*p=0;HBITMAP b=CreateDIBSection(0,&bi,0,&p,0,0);if(!b)return false;SelectObject(dc,b);if(bm)DeleteObject(bm);bm=b;px=(DWORD*)p;bh=n;}
  HDC d=GetDC(h);BitBlt(dc,0,0,w,n,d,q.right-w,0,SRCCOPY);ReleaseDC(h,d);GdiFlush();auto g=[&](int x,int y){return G_(px[y*w+x]);};
  const bool old=oldLook();const int lit_=old?108:140,thin=old?10:11;auto bg=[&](int v){return v>=(old?32:24)&&v<=36;};   /* old look: the bare track is 29, the panel 35 */int c=-1,row=0;
  for(int i=0;i<40&&c<0;i++)for(int y:{cy-i,cy+i}){if(y<0||y>=n||c>=0)continue;int run=0;for(int x=w-1;x>=w-30;x--){int v=g(x,y);if(v>=44&&v<=120){run++;continue;}if(run>=thin&&run<=14&&bg(v)&&x+run+1<w&&bg(g(x+run+1,y))){c=x+1+run/2;row=y;break;}run=0;}}
  if(c<0)return false;int a=row,b=row;while(a>0&&!(bg(g(c,a-1))&&(a<2||bg(g(c,a-2)))))a--;while(b<n-1&&!(bg(g(c,b+1))&&(b>n-3||bg(g(c,b+2)))))b++;if(b-a<40)return false;
  r0=r1=-1;for(int y=a;y<=b;y++)if(g(c,y)>lit_){r0=y+6;break;}for(int y=b;y>=a;y--)if(g(c,y)>lit_){r1=y-5;break;}if(r0<0||r1-r0<10)return false;
  cx=q.right-w+c;k0=a;k1=b;return true;}
static const int BARMIN=60;
/* ends of the zoom bar track */
static bool ecView(HWND h,int y,int x0,int x1,int&k0,int&k1){Shot s;RECT q;GetClientRect(h,&q);RECT a={0,y,q.right,y+1};if(!shot(h,a,s))return false;const bool old=oldLook();auto tr=[&](DWORD c){int l=min(R_(c),min(G_(c),B_(c)));return old?l>=26&&l<=31:l>=38&&l<=95;};
  /* old look: the list beside it has the colour of the track, only a thin border between them */
  auto next=[&](int a,int b){return tr(s.at(b,0))&&(!old||tr(s.at(a,0))&&tr(s.at((a+b)/2,0)));};
  k0=x0-6;if(next(x0-7,x0-9))for(k0=x0-9;k0>0&&tr(s.at(k0-1,0));)k0--;k1=x1+6;if(next(x1+7,x1+9))for(k1=x1+9;k1<s.w-1&&tr(s.at(k1+1,0));)k1++;return k1-k0>BARMIN+30;}
/* scroll one step and back so the timeline reveals its layout; on any other panel this has no effect */
static bool probeTl(const MSG*m,tDisp f,HWND h,POINT s){
  static HWND last=0;static DWORD at=0;if(h==last&&!(h==tl&&gStale)&&GetTickCount()-at<3000)return false;last=h;at=GetTickCount();
  int y,a,b;int k0,k1;if(!isPanel(h)||imageOf(h)||!zoomBar(h,y,a,b,62)||!ecView(h,y,a,b,k0,k1)||k0>60)return false;   // the timeline's bar starts at its left border, Effect Controls' does not
 
  for(int d:{-120,120})give(m,f,h,WM_MOUSEWHEEL,0,s,d);S->navN[13]++;return tlKnown()&&!gStale&&tl==h;}

// ---- host commands, found by their menu text ----
static HWND top(){return GetAncestor(tl,GA_ROOT);}
static UINT findCmd(HMENU h,const wchar_t*want){for(int i=0,n=GetMenuItemCount(h);i<n;i++){if(HMENU q=GetSubMenu(h,i)){if(UINT r=findCmd(q,want))return r;continue;}
    wchar_t t[160],o[160];if(!GetMenuStringW(h,i,t,160,MF_BYPOSITION))continue;int k=0;for(wchar_t*c=t;*c&&*c!=L'\t';c++)if(*c!=L'&')o[k++]=*c;o[k]=0;if(!wcscmp(o,want))return GetMenuItemID(h,i);}return 0;}
static BOOL CALLBACK menuProc(HWND h,LPARAM p){if(IsWindowVisible(h)&&GetMenu(h)){*(HWND*)p=h;return FALSE;}return TRUE;}
static HWND menuWnd(){HWND h=top();if(GetMenu(h))return h;h=GetAncestor(tl,GA_ROOTOWNER);if(h&&GetMenu(h))return h;h=0;EnumThreadWindows(GetCurrentThreadId(),menuProc,(LPARAM)&h);return h;}   // the timeline may float in its own window
static bool cmd(const wchar_t*name){HWND w=menuWnd();HMENU h=w?GetMenu(w):0;UINT id=h?findCmd(h,name):0;if(!id||id==(UINT)-1)return false;SendMessageW(w,WM_COMMAND,id,0);return true;}

// ---- split ruler: upper half marks In/Out ----
static struct{int mode;int x0,off;bool moved;HWND band;}io;   // mode 1 marking a new range, 2 adjusting an existing edge
static int splitY(){return gQ.top-14;}
static bool range(int&l,int&r){Shot s;RECT a={gQ.left+1,gTop+16,gRightEdge(),gTop+17};if(!shot(tl,a,s))return false;l=-1;int run=0;for(int x=0;x<s.w;x++){DWORD c=s.at(x,0);int lo=min(R_(c),min(G_(c),B_(c))),hi=max(R_(c),max(G_(c),B_(c)));if(lo>60&&lo<130&&hi-lo<12){run++;if(run>=4){if(l<0)l=x-3+a.left;r=x+a.left;}}else run=0;}return l>=0;} /* the 1 px hover line is not a range */
static bool onMarker(POINT c){if(c.y>=gTop+15)return false;Shot s;RECT a={c.x-1,c.y,c.x+3,c.y+1};if(!shot(tl,a,s))return false;DWORD q=s.at(1,0);int lo=min(R_(q),min(G_(q),B_(q))),hi=max(R_(q),max(G_(q),B_(q)));return hi-lo>25||lo>130;}
static int headX(){Shot s;RECT a={gQ.left-8,gQ.top-11,gRightEdge()+8,gQ.top-9};if(!shot(tl,a,s))return -1;int run=0;for(int x=0;x<=s.w;x++){DWORD c=s.at(x,0);if(x<s.w&&B_(c)-R_(c)>70){run++;continue;}if(run>=7)return a.left+x-1-run/2;run=0;}return -1;}
static LRESULT CALLBACK bandProc(HWND h,UINT m,WPARAM w,LPARAM l){return m==WM_NCHITTEST?HTTRANSPARENT:DefWindowProcW(h,m,w,l);}
static void band(int x0,int x1){ // translucent feedback while marking
  if(!io.band){WNDCLASSW k={};k.lpfnWndProc=bandProc;k.hInstance=GetModuleHandleW(0);k.lpszClassName=L"MouseScrollZoomBand";static HBRUSH br=CreateSolidBrush(RGB(70,150,255));k.hbrBackground=br;RegisterClassW(&k);
    io.band=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,k.lpszClassName,L"",WS_POPUP,0,0,1,1,top(),0,k.hInstance,0);if(io.band)SetLayeredWindowAttributes(io.band,0,110,LWA_ALPHA);}
  if(!io.band)return;int a=max((int)gQ.left,min(x0,x1)),b=min(gRightEdge(),max(x0,x1));POINT p=scr(tl,a,gTop);SetWindowPos(io.band,0,p.x,p.y,max(1,b-a),gQ.top-gTop,SWP_NOACTIVATE|SWP_NOZORDER|SWP_SHOWWINDOW);}
static void bandOff(){if(io.band){DestroyWindow(io.band);io.band=0;}}
static void dragHost(const MSG*m,tDisp f,int xa,int xb,int y){POINT a=scr(tl,xa,y),b=scr(tl,xb,y);
  give(m,f,tl,WM_MOUSEMOVE,0,a);give(m,f,tl,WM_LBUTTONDOWN,LBT,a);for(int i=1;i<=4;i++)give(m,f,tl,WM_MOUSEMOVE,LBT,scr(tl,xa+(xb-xa)*i/4,y));give(m,f,tl,WM_LBUTTONUP,0,b);}
static void markRange(const MSG*m,tDisp f,int a,int b){       // both ends start at the playhead and are pulled into place, so the playhead stays
  if(a>b){int t=a;a=b;b=t;}int l,r,y=gTop+23,p=headX();   // the row of the numbers: below the markers, above the playhead
  if(lastDown!=tl){POINT q=scr(tl,a,rulerY());give(m,f,tl,WM_MOUSEMOVE,0,q);give(m,f,tl,WM_MBUTTONDOWN,0,q);give(m,f,tl,WM_MBUTTONUP,0,q);UpdateWindow(tl);}   // Mark In/Out act on the active panel
  if(range(l,r))cmd(L"Clear In and Out");
  if(p<gQ.left+6||p>gRightEdge()-6){                          // playhead out of view: mark with it instead
    clickRuler(m,f,a);cmd(L"Mark In");clickRuler(m,f,b);cmd(L"Mark Out");return;}
  /* one end at a time: with both on the playhead the host would drag them together. In is caught on its line, Out 3 px after its end */
  auto pull=[&](bool out,int to){UpdateWindow(tl);int i,o;if(range(i,o)){
      if(out?(o>=p-5&&o<gRightEdge()-3&&o-p<=(gRightEdge()-gQ.left)/4):abs(i-p)<=5){dragHost(m,f,out?o+3:i,to+(out?3:0),y);return;}}
    clickRuler(m,f,to);cmd(out?L"Mark Out":L"Mark In");clickRuler(m,f,p);};      // edge not recognised: place it with the playhead
  if(a<=p){if(!cmd(L"Mark In"))return;if(a<p-1)pull(false,a);cmd(L"Mark Out");if(abs(b-p)>1)pull(true,b);}
  else{if(!cmd(L"Mark Out"))return;pull(true,b);cmd(L"Mark In");pull(false,a);}}
static void ioStop(){if(io.mode==1&&GetCapture()==tl)ReleaseCapture();io.mode=0;bandOff();}
/* the pointer tells that this part of the ruler marks In and Out */
static void ioPointer(const MSG*m){
  POINT c={(short)LOWORD(m->lParam),(short)HIWORD(m->lParam)};int k=0,a,b;
  if(io.mode&&on(NAV_RULER))k=io.mode;
  else if(on(NAV_RULER)&&m->hwnd==tl&&tlKnown()&&!gStale&&!pan.on&&!(m->wParam&(MK_LBUTTON|MK_RBUTTON|MK_MBUTTON))&&!mods()&&c.x>=gQ.left&&c.x<gRightEdge()&&c.y>=gTop&&c.y<splitY()&&!onMarker(c)){
    k=1;if(range(a,b)&&((abs(c.x-b)<=6&&b<gRightEdge()-2)||(abs(c.x-a)<=6&&a>gQ.left+2)))k=2;}
  int was=ioHover;ioHover=k;S->vN[5]=k;if(EMU)return;
  if(k)O(hSetCur,HCURSOR(WINAPI*)(HCURSOR))(ioCursor(k));else if(was)O(hSetCur,HCURSOR(WINAPI*)(HCURSOR))((HCURSOR)S->cur);}
static bool rulerMsg(const MSG*m,tDisp f,LRESULT*r){
  POINT c={(short)LOWORD(m->lParam),(short)HIWORD(m->lParam)};
  if(m->message==WM_LBUTTONDOWN||m->message==WM_LBUTTONDBLCLK){ioStop();
    if(m->hwnd!=tl||mods()||c.x<gQ.left||c.x>=gRightEdge()||c.y<gTop||c.y>=splitY()||onMarker(c))return false;
    if(m->message==WM_LBUTTONDBLCLK){cmd(L"Clear In and Out");DONE(8);}
    int a,b;io.moved=false;io.x0=c.x;
    if(range(a,b)&&(abs(c.x-a)<=6||abs(c.x-b)<=6)){bool out=abs(c.x-b)<=abs(c.x-a);if((out&&b<gRightEdge()-2)||(!out&&a>gQ.left+2)){
        io.mode=2;io.off=(out?b+3:a)-c.x;POINT p=scr(tl,c.x+io.off,gTop+23);give(m,f,tl,WM_MOUSEMOVE,0,p);give(m,f,tl,WM_LBUTTONDOWN,LBT,p);DONE(9);}}
    io.mode=1;SetCapture(tl);*r=0;return true;}
  if(!io.mode)return false;
  if(m->message==WM_MOUSEMOVE&&!EMU&&!(m->wParam&MK_LBUTTON)){if(io.mode==1)ioStop();else io.mode=0;return false;}   // the button was released elsewhere
  if(m->message==WM_KEYDOWN||m->message==WM_RBUTTONDOWN||m->message==WM_CAPTURECHANGED){if(io.mode==1)ioStop();return false;}
  if(io.mode==2){if(m->message!=WM_MOUSEMOVE&&m->message!=WM_LBUTTONUP)return false;bool up=m->message==WM_LBUTTONUP;
    give(m,f,tl,m->message,up?0:LBT,scr(tl,c.x+io.off,gTop+23));if(up){io.mode=0;hoverBack(m,f,scr(tl,c.x,c.y));}*r=0;return true;}
  if(m->message==WM_MOUSEMOVE){if(!io.moved&&abs(c.x-io.x0)<4){*r=0;return true;}io.moved=true;band(io.x0,c.x);*r=0;return true;}
  if(m->message==WM_LBUTTONUP){int x0=io.x0,x1=max((int)gQ.left,min(gRightEdge()-1,(int)c.x));bool mv=io.moved;ioStop();
    if(mv)markRange(m,f,x0,x1);else clickRuler(m,f,x0);hoverBack(m,f,scr(tl,c.x,c.y));DONE(10);}
  return false;}

// ---- monitors and Effect Controls ----
static HWND panelAt(const MSG*m,POINT s){HWND h=m->hwnd;for(int k=0;k<2;k++){for(HWND w=h;w;w=GetAncestor(w,GA_PARENT))if(isPanel(w)){RECT r;GetWindowRect(w,&r);if(PtInRect(&r,s))return w;break;}h=WindowFromPoint(s);DWORD p=0;GetWindowThreadProcessId(h,&p);if(p!=GetCurrentProcessId())break;}return 0;}
struct Find{HWND h;int x;};
static BOOL CALLBACK monProc(HWND h,LPARAM p){if(IsWindowVisible(h)&&isPanel(h)&&imageOf(h)){RECT r;GetWindowRect(h,&r);Find*f=(Find*)p;if(r.left>f->x){f->x=r.left;f->h=h;}}return TRUE;}
static bool frameStep(const MSG*m,tDisp f,HWND mon,int d){ // the wheel over a monitor's time ruler steps frame by frame
  int y,a,b;if(!mon||!zoomBar(mon,y,a,b,200))return false;POINT p={(a+b)/2,y-(oldLook()?14:30)};ClientToScreen(mon,&p);
  give(m,f,mon,WM_MOUSEMOVE,0,p);give(m,f,mon,WM_MOUSEWHEEL,0,p,d);return true;}
/* Effect Controls: Shift + wheel over the keyframe area steps frame by frame; everything else stays with the host */
static bool wheelEc(const MSG*m,tDisp f,HWND h,POINT s,int d,int k){
  if(k!=SHF||m->message!=WM_MOUSEWHEEL)return false;int y,x0,x1,k0,k1;if(!zoomBar(h,y,x0,x1,62)||!ecView(h,y,x0,x1,k0,k1))return false;
  POINT c=s;ScreenToClient(h,&c);if(k0<=60||c.x<k0||c.x>k1||c.y>=y-8)return false;   // property list: untouched
  Find w={0,-99999};EnumChildWindows(GetAncestor(h,GA_ROOT),monProc,(LPARAM)&w);if(!frameStep(m,f,w.h,d))return false;
  give(m,f,h,WM_MOUSEMOVE,mods(),s);S->navN[11]++;return true;}
static bool wheelOther(const MSG*m,tDisp f,LRESULT*r){
  POINT s={(short)LOWORD(m->lParam),(short)HIWORD(m->lParam)};HWND h=panelAt(m,s);if(!h||h==tl)return false;int d=(short)HIWORD(m->wParam),k=mods();
  if(HWND im=imageOf(h)){if(!on(NAV_MON)||m->message!=WM_MOUSEWHEEL)return false;RECT q;GetWindowRect(im,&q);if(!PtInRect(&q,s))return false;
    if(k==SHF){if(!frameStep(m,f,h,d))return false;give(m,f,h,WM_MOUSEMOVE,k,s);DONE(12);}
    if(k==CTL){give(m,f,m->hwnd,WM_MOUSEHWHEEL,0,s,-d);DONE(12);}
    return false;}                                            // plain and Alt already zoom the picture
  if(on(NAV_EC)&&wheelEc(m,f,h,s,d,k)){*r=0;return true;}
  return false;}
