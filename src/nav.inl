// Mouse Scroll Zoom: translates the user's gestures into gestures the host already understands.
// S->nav bits: 1 wheel, 2 click moves the playhead, 4 middle-button pan, 8 split ruler, 16 monitors, 32 Effect Controls
enum{NAV_WHEEL=1,NAV_CLICK=2,NAV_PAN=4,NAV_RULER=8,NAV_MON=16,NAV_EC=32};
enum{ALT=1,SHF=2,LBT=4,CTL=8};
static LRESULT core(const MSG*m,tDisp f);
static int mods(){int r=0;if(eff(VK_MENU)<0)r|=ALT;if(eff(VK_SHIFT)<0)r|=SHF;if(eff(VK_CONTROL)<0)r|=CTL;return r;}
static POINT scr(HWND h,int x,int y){POINT p={x,y};ClientToScreen(h,&p);return p;}
/* deliver one gesture to the host with the keys and pointer it should see */
static LRESULT give(const MSG*src,tDisp f,HWND h,UINT id,int key,POINT s,int delta=0){
  Ov keep=ov;ov.on=true;ov.m=(BYTE)key;ov.p=s;MSG m=*src;m.hwnd=h;m.message=id;m.pt=s;
  WPARAM w=(key&SHF?MK_SHIFT:0)|(key&CTL?MK_CONTROL:0)|(key&LBT?MK_LBUTTON:0);
  if(id==WM_MOUSEWHEEL||id==WM_MOUSEHWHEEL){m.wParam=w|((WPARAM)(WORD)(short)delta<<16);m.lParam=MAKELPARAM(s.x,s.y);}
  else{POINT c=s;ScreenToClient(h,&c);m.wParam=w;m.lParam=MAKELPARAM(c.x,c.y);}
  LRESULT r=0;__try{r=core(&m,f);}__finally{ov=keep;}return r;}
static bool on(int b){return (S->nav&b)&&S->mode;}
static bool inTl(POINT c){return tl&&c.x>=0&&c.y>=0&&c.x<gR.right&&c.y<gR.bottom;}
static bool tlKnown(){if(!tl||!IsWindow(tl)||gQ.left<=50||gR.bottom<=gQ.bottom)return false;if(!gTop||gTop>gQ.top-20)gTop=max(0,(int)gQ.top-43);return true;}
static int rulerY(){return gQ.top-8;}                         // lower half of the ruler
static void clickRuler(const MSG*m,tDisp f,int x){            // same as the user clicking the ruler there
  POINT p=scr(tl,x,rulerY());give(m,f,tl,WM_MOUSEMOVE,0,p);give(m,f,tl,WM_LBUTTONDOWN,LBT,p);give(m,f,tl,WM_LBUTTONUP,0,p);}
static void hoverBack(const MSG*m,tDisp f,POINT s){give(m,f,tl,WM_MOUSEMOVE,mods(),s);}
#define DONE(k) do{S->navN[k]++;*r=0;return true;}while(0)

// ---- wheel over the timeline ----
static int zoomDelta(int d){double v=d*2.11797;return (int)(v<-745?-745:v>745?745:v<0?v-.5:v+.5);}   // 1.25x per notch, 0.5..2 per event
static bool wheelTl(const MSG*m,tDisp f,LRESULT*r){
  POINT s={(short)LOWORD(m->lParam),(short)HIWORD(m->lParam)},c=s;ScreenToClient(tl,&c);
  if(!inTl(c)||c.y>=gR.bottom-5)return false;                 // the bottom scrollbar stays with the host
  int d=(short)HIWORD(m->wParam),k=mods();bool head=c.x<gQ.left;
  /* the host scrolls at least one step per message, so gather the small amounts of touchpads and fine wheels */
  static int acc=0,akey=-1;int steps=d;{int id=(k&(CTL|SHF))|(head?16:0)|(m->message==WM_MOUSEHWHEEL?32:0);if(id!=akey||(acc>0)!=(d>0))acc=0;akey=id;acc+=d;steps=acc/120*120;}
  bool zooms=m->message==WM_MOUSEWHEEL&&!head&&!(k&(CTL|SHF));if(!zooms){acc-=steps;d=steps;if(!d){*r=0;return true;}}else acc=0;
  if(m->message==WM_MOUSEHWHEEL){*r=give(m,f,tl,WM_MOUSEWHEEL,0,s,-d);S->navN[0]++;return true;}
  if(head&&c.y<gQ.bottom)return false;                        // timecode and buttons
  if((k&CTL)&&(k&SHF)){                                       // height of every track in this half: the host does it from the header
    if(c.y<gQ.bottom)DONE(1);
    POINT h=scr(tl,gQ.left/2,c.y);give(m,f,tl,WM_MOUSEMOVE,SHF,h);give(m,f,tl,WM_MOUSEWHEEL,SHF,h,d);hoverBack(m,f,s);DONE(1);}
  if(head){
    if(k==ALT){give(m,f,tl,WM_MOUSEWHEEL,ALT,s,d);DONE(2);}
    if(k==CTL){give(m,f,tl,WM_MOUSEWHEEL,0,s,d);DONE(3);}
    give(m,f,tl,WM_MOUSEWHEEL,CTL,s,d);DONE(4);}
  if(k==CTL){give(m,f,tl,WM_MOUSEWHEEL,0,s,d);DONE(3);}
  if(k==SHF){if(c.y<gQ.bottom)DONE(4);give(m,f,tl,WM_MOUSEWHEEL,CTL,s,d);DONE(4);}
  if(k==0||k==ALT){give(m,f,tl,WM_MOUSEWHEEL,ALT,s,zoomDelta(d));DONE(5);}
  return false;}

// ---- click anywhere moves the playhead ----
static struct{bool on;POINT c;}ck;
static int gRightEdge(){return gRight>gQ.left+100?min(gRight,(int)gR.right-20):(int)gR.right-20;}
/* The selection tool shows the plain arrow over clips and empty space. Once seen, it counts as active until a key or a click
   elsewhere may have changed the tool, so clicks near clip edges (trim cursor) also move the playhead. */
static bool selTool=false;
static bool arrow(){static HCURSOR a=LoadCursorW(0,MAKEINTRESOURCEW(32512));return (HCURSOR)S->cur==a;}
static bool inTracks(HWND h,POINT c){return h==tl&&c.x>=gQ.left&&c.x<gRightEdge()&&c.y>=gQ.bottom&&c.y<gR.bottom-5;}
static void toolWatch(const MSG*m,bool before){POINT c={(short)LOWORD(m->lParam),(short)HIWORD(m->lParam)};
  if(before){if(m->message==WM_KEYDOWN||(m->message==WM_LBUTTONDOWN&&m->hwnd!=tl))selTool=false;}
  else if(m->message==WM_MOUSEMOVE&&inTracks(m->hwnd,c)&&arrow())selTool=true;}
static void clickWatch(const MSG*m){                           // sees the user's real messages before the host does
  POINT c={(short)LOWORD(m->lParam),(short)HIWORD(m->lParam)};
  switch(m->message){
    case WM_LBUTTONDOWN: ck.on=!mods()&&inTracks(m->hwnd,c)&&(selTool||arrow());ck.c=c;break;
    case WM_MOUSEMOVE: if(ck.on&&!EMU&&!(m->wParam&MK_LBUTTON))ck.on=false;if(ck.on&&(abs(c.x-ck.c.x)>=GetSystemMetrics(SM_CXDRAG)||abs(c.y-ck.c.y)>=GetSystemMetrics(SM_CYDRAG)))ck.on=false;break;
    case WM_LBUTTONDBLCLK:case WM_RBUTTONDOWN:case WM_MBUTTONDOWN:case WM_KEYDOWN:case WM_CAPTURECHANGED: ck.on=false;break;}}

// ---- middle button pans like a hand ----
static struct{bool on,smooth,moved,noV,fx,fy,was;   // fx, fy: the hand is moving the timeline this way; was: it closed and opened again
  int out,fin,idle,up,r0,end;double vk;   // wx, wy, wt: start of the running 0.12 s window; sx, sy: distance covered per second in the last ones
  int wx,wy,hx,hy;DWORD wt;double sx,sy;DWORD tOut;UINT_PTR tm;MSG msg;tDisp f;int dir,diry,ix,iy,rfx,rfy;DWORD tx,ty,tv;double vx,vy;POINT at,last;double rx,ry,perPx;}pan;
/* rows of the header column, to see how far the host really scrolled vertically (its step depends on the track heights) */
struct Strip{int w,h;BYTE*p;};static BYTE sb[2][200*2200];
static bool strip(Strip&s,int k){static HDC dc=0;static HBITMAP bm=0;static BYTE*bits=0;static int bh=0;s.w=200;s.h=min(2200,(int)(gR.bottom-5-gQ.bottom));if(s.h<30||gQ.left<90)return false;
  if(!dc)dc=CreateCompatibleDC(0);if(bh!=s.h){BITMAPINFO bi={{40,200,-s.h,1,32}};void*px=0;HBITMAP n=CreateDIBSection(0,&bi,0,&px,0,0);if(!n)return false;SelectObject(dc,n);if(bm)DeleteObject(bm);bm=n;bits=(BYTE*)px;bh=s.h;}
  HDC d=GetDC(tl);BitBlt(dc,0,0,min(200,(int)gQ.left-25),s.h,d,20,gQ.bottom,SRCCOPY);ReleaseDC(tl,d);GdiFlush();s.p=sb[k];for(int i=0;i<200*s.h;i++)s.p[i]=bits[i*4+1];return true;}
static int stripMove(const Strip&a,const Strip&b,int lim,int g,bool&seen){ // only rows that changed count; search in the direction asked for
  static bool ch[2200];int n=0;for(int y=0;y<b.h;y++){ch[y]=memcmp(a.p+y*200,b.p+y*200,200)!=0;n+=ch[y];}seen=n>=6;if(!seen)return 0;
  double best=1e18;int bd=0;for(int i=0;i<=lim;i++){int d=i*g;long long t=0;int c=0;for(int y=0;y<b.h;y++){int o=y-d;if(!ch[y]||o<0||o>=b.h)continue;for(int x=0;x<200;x+=4)t+=abs(a.p[o*200+x]-b.p[y*200+x]);c++;}
    if(c<n/3)continue;double e=(double)t/c+i*.02;if(e<best){best=e;bd=d;}}return bd;}
// panning (declared above) tells core() to keep the picture up during vertical steps
static bool vFind(HWND h,int cy,int&cx,int&k0,int&k1,int&r0,int&r1);
static void panQuiet(){pan.out=pan.fin=0;vpHold(false);vpEnd();}
static void panStop(){if(!pan.on)return;pan.on=panning=false;if(GetCapture()==tl)ReleaseCapture();if(!pan.fin){if(vpOn()&&S->mode==4&&IsWindow(tl)){vpFreeze(pan.last.y);pan.fin=4;}else vpEnd();}smPanEnd();}   // panPoll brings the host to where the pictures are
/* Up and down the host is asked for one step at a time: it may apply it up to 0.1 s later. The pictures show exactly where
   the pointer is; the host is kept ahead of the hand, further ahead the faster it moves. */
/* where to come to rest once the hand lets go: on in the direction it was moving, never back; q = distance left, in host steps */
static int panRest(double q,int dir,bool rest){int fw=(int)(dir<0?floor(q+.08):ceil(q-.08)),nr=(int)floor(q+.5);return !dir||(rest&&fabs(fw-q)>.75)?nr:fw;}
static double panSt(){return pan.perPx>0?pan.perPx:17;}
static void panGot(int d){if(d*pan.end<0||pan.out*pan.end>0)pan.end=0;if(pan.out&&abs(d)/abs(pan.out)>=6)pan.perPx=(double)abs(d)/abs(pan.out);pan.out=0;vpHold(false);}
static bool panRoom(int n){POINT c=pan.at;ScreenToClient(tl,&c);int cx,k0,k1,r0,r1;return !vFind(tl,c.y,cx,k0,k1,r0,r1)||(n>0?r0>k0+8:r1<k1-7);}   // does the host's scrollbar still have room that way?
static bool panLate(){DWORD t=GetTickCount()-pan.tOut;if(t>=1000)return true;if(pan.idle<2)return false;bool room=panRoom(pan.out);   // the time the host was busy drawing does not count
  if(room&&t>=60&&vpOn()&&vpFlat((int)(pan.out*panSt()))){POINT c=pan.at;ScreenToClient(tl,&c);int cx,k0,k1,r0,r1;if(pan.vk>0&&vFind(tl,c.y,cx,k0,k1,r0,r1)&&(pan.r0-r0)*pan.out>0)return true;return t>=220&&pan.idle>=8;}   // looks the same everywhere: only the scrollbar can tell
  return pan.idle>=8&&t>=(DWORD)(room?900:450);}
static bool panMissed(){ // it moved further than can be compared: the host's own scrollbar tells how far
  if(!vpMiss())return false;int n=pan.out;pan.out=0;vpHold(false);POINT c=pan.at;ScreenToClient(tl,&c);int cx,k0,k1,r0,r1;double d=n&&pan.vk>0&&vFind(tl,c.y,cx,k0,k1,r0,r1)?(pan.r0-r0)*pan.vk:0;
  if(d*n>0){if(fabs(d/n)>=6)pan.perPx=fabs(d/n);vpMoved(d);}else vpWall(pan.last.y);return true;}
static bool panWait(){ // true while a requested step is still to come
  if(!pan.out)return false;int d=vpStep(tl,pan.out,pan.perPx,false);if(d){panGot(d);return false;}if(panMissed())return false;return !panLate();}
static bool panEnd(){if(!pan.out)return false;bool e=!panRoom(pan.out);pan.end=e?(pan.out>0?1:-1):0;pan.out=0;vpHold(false);return e;}   // gave up waiting: the end of the tracks, or just very late
static bool panBlind(){ // nothing seemed to move, yet the scrollbar has room that way: an empty stretch of a very tall track looks the same everywhere
  POINT c=pan.at;ScreenToClient(tl,&c);int n=pan.out;if(!n||!vpOn()||!panRoom(n)||!vpFlat((int)(n*(pan.perPx>0?pan.perPx:17))))return false;
  if(!(pan.perPx>0))pan.perPx=17;vpBlind((int)(n*panSt()));pan.out=0;vpHold(false);return true;}
static bool panAsk(int n){ // false: that end of the tracks is reached
  int cap=pan.perPx>0?max(1,min(12,(int)(vpMax()/max(panSt(),17.0)))):1;   // tall tracks move much further per notch: try one first
  n=max(-cap,min(cap,n));POINT c=pan.at;ScreenToClient(tl,&c);int cx,k0,k1,r0,r1;
  if(n*pan.end>0)return false;bool th=vFind(tl,c.y,cx,k0,k1,r0,r1);pan.r0=r0;pan.vk=th?(double)(k1-k0+9)/(r1-r0):0;
  pan.out=n;pan.idle=0;pan.tOut=GetTickCount();vpHold(true);vpMiss();bool k=panning;panning=true;give(&pan.msg,pan.f,tl,WM_MOUSEWHEEL,CTL,pan.at,n*120);panning=k;
  if(int d=vpStep(tl,n,pan.perPx,false))panGot(d);else panMissed();if(!vpOn())pan.ry=0;return true;}
static void panStepY(int y){
  bool was=pan.out!=0;if(panWait())return;(void)was;if(pan.out&&!panBlind()){if(panEnd())vpWall(y);return;}   // nothing came: the end of the tracks
  bool rest=GetTickCount()-pan.tv>60;double st=panSt(),lag=vpLag(y),ah=rest?0:min(pan.vy*.12,vpMax()*.6),go=lag*pan.diry+ah;int n=0;
  if(lag*pan.diry>1||(ah>st&&go>st))n=(int)ceil(go/st)*pan.diry;else if(fabs(lag)>(rest?st*2.5:max(st*1.5,(double)vpMax())))n=(int)(lag/st);
  if(n&&!panAsk(n)&&lag*pan.diry>0)vpWall(y);}
/* the hand let go, or no longer moves this way: bring the host to the step nearest to where the pictures are */
static void panSettle(){
  while(pan.fin){if(panWait())return;if(pan.out){panEnd();pan.fin=1;}
    double st=panSt(),lag=vpLag(0);int n=panRest(lag/st,pan.hy,GetTickCount()-pan.tv>150);
    if(n&&pan.fin>1&&vpOn()){pan.fin--;if(panAsk(n)){if(pan.out)return;continue;}}
    pan.fin=0;if(pan.on)vpFree(false,0);else vpEnd();}}
/* joining late: start from where the hand is, with at most a few px to catch up */
static int panRef(int now,int ref){int d=now-ref;return now-max(-4,min(4,d));}
static void panStepX(const MSG*m,tDisp f,int x,bool last);
static void panSpeed(double&x,double&y){DWORD t=GetTickCount();double w=max(60,(int)(t-pan.wt))/1000.0;x=max(pan.sx,abs(pan.last.x-pan.wx)/w);y=max(pan.sy,abs(pan.last.y-pan.wy)/w);}
static void panWindow(){DWORD t=GetTickCount();if(t-pan.wt<120)return;double w=(t-pan.wt)/1000.0;pan.sx=pan.sx*.4+abs(pan.last.x-pan.wx)/w*.6;pan.sy=pan.sy*.4+abs(pan.last.y-pan.wy)/w*.6;
  if(!pan.fx&&pan.sx*3<=pan.sy)pan.rfx=pan.last.x;if(!pan.fy&&pan.sy*3<=pan.sx)pan.rfy=pan.last.y;   // mere drift does not add up
  pan.wx=pan.last.x;pan.wy=pan.last.y;pan.wt=t;}
static void panIdle(){ // a direction the hand no longer uses closes, so no edge of the pictures stays open
  if(!pan.on||!pan.smooth)return;panWindow();DWORD t=GetTickCount();bool ix=t-pan.tx>300,iy=t-pan.ty>300;if(ix==iy)return;double vx,vy;panSpeed(vx,vy);
  if(ix&&pan.fx&&vx*5<vy){pan.fx=false;pan.was=true;pan.rfx=pan.last.x;pan.hx=0;panStepX(&pan.msg,pan.f,pan.last.x,true);smPanFree(false,0);}
  if(iy&&pan.fy&&vy*5<vx){pan.fy=false;pan.was=true;pan.rfy=pan.last.y;if(vpOn()){vpFreeze(pan.last.y);pan.hy=0;pan.fin=3;panSettle();}}}
static void CALLBACK panPoll(HWND,UINT,UINT_PTR id,DWORD){
  if(active||ov.on)return;
  if(pan.on&&!EMU&&GetAsyncKeyState(VK_MBUTTON)>=0)pan.up++;else pan.up=0;                  // released where the host never hears of it
  if(pan.on&&(pan.up>10||S->mode!=4||!on(NAV_PAN)||!IsWindow(tl)))panStop();
  if(!IsWindow(tl)||(!pan.on&&!vpLive())){KillTimer(0,id);pan.tm=0;pan.out=pan.fin=0;if(!late.t)vpHold(false);return;}
  if(pan.out)pan.idle++;else if(vpOn()&&GetTickCount()-pan.tOut<1500&&vpStep(tl,0,panSt(),false))pan.end=0;   // it did move after all, just very late
  if(pan.fin&&vpOn())panSettle();else if(pan.on&&pan.fy&&vpOn())panStepY(pan.last.y);else if(pan.out&&!panWait()){pan.out=0;vpHold(false);}
  panIdle();}
static void panStepX(const MSG*m,tDisp f,int x,bool last){
  double step=(gRightEdge()-gQ.left)*.05,lag=pan.smooth?smPanLag(x):pan.rx;int n=0;
  if(last)n=panRest(lag/step,pan.smooth?pan.hx:0,GetTickCount()-pan.tv>150);         // end on the nearest step the host can show
  else if(!pan.smooth)n=fabs(lag)>=step*.6?(int)floor(lag/step+.5):0;   // without smooth motion every step shows: only the nearest one, so a trembling hand does not shake the view
  else{double ah=GetTickCount()-pan.tv<60?min(pan.vx*.035,step*8):0,go=lag*pan.dir+ah;   // keep the host just ahead of the hand, further ahead the faster it moves
    if(lag*pan.dir>1||(ah>step&&go>step))n=(int)ceil(go/step)*pan.dir;
  else if(fabs(lag)>step*1.5+ah)n=(int)(lag/step);}
  if(!n)return;n=max(-12,min(12,n));
  give(m,f,tl,WM_MOUSEWHEEL,0,pan.at,n*120);if(vpLive()){if(int d=vpStep(tl,pan.out,pan.perPx,true))panGot(d);else panMissed();}
  if(!pan.smooth)pan.rx-=n*step;
  else if(fabs(smPanLag(x)-lag)<1&&!last)smPanWall(x);}         // reached the start of the timeline
static bool panMsg(const MSG*m,tDisp f,LRESULT*r){
  POINT c={(short)LOWORD(m->lParam),(short)HIWORD(m->lParam)};
  if((m->message==WM_MBUTTONDOWN||m->message==WM_MBUTTONDBLCLK)&&m->hwnd==tl&&c.x>=gQ.left&&c.x<gRightEdge()&&c.y>=gTop&&c.y<gR.bottom-5){
    bool keep=vpOn()&&vpIn(c.y);if(!keep){panQuiet();pan.perPx=0;pan.end=0;}   // taking hold again before the last pull has settled
    pan.at=pan.last=scr(tl,c.x,c.y);pan.rx=pan.ry=0;pan.dir=pan.diry=pan.hx=pan.hy=0;pan.moved=pan.fx=pan.fy=pan.was=false;pan.noV=c.y<gQ.bottom;pan.up=0;pan.vx=pan.vy=pan.sx=pan.sy=0;pan.wx=pan.at.x;pan.wy=pan.at.y;pan.wt=GetTickCount();pan.ix=pan.rfx=pan.at.x;pan.iy=pan.rfy=pan.at.y;pan.tx=pan.ty=pan.tv=GetTickCount();pan.msg=*m;pan.f=f;SetCapture(tl);give(m,f,tl,WM_MOUSEMOVE,0,pan.at);
    pan.smooth=S->mode==4&&smPanStart(tl,pan.at.x,EMU_ON,EMU_X);if(keep&&!pan.smooth)panQuiet();pan.on=panning=true;if(pan.smooth&&!pan.tm)pan.tm=SetTimer(0,0,10,panPoll);
    O(hSetCur,HCURSOR(WINAPI*)(HCURSOR))(LoadCursorW(0,MAKEINTRESOURCEW(32646)));*r=0;return true;}
  if(!pan.on)return false;
  if(m->message==WM_MBUTTONUP){POINT p=scr(tl,c.x,c.y);if(pan.moved){if(!pan.smooth||pan.fx)panStepX(m,f,p.x,true);if(vpOn()&&!pan.fin){vpFreeze(p.y);pan.fin=4;panSettle();}}panStop();hoverBack(m,f,p);DONE(6);}
  if(m->message==WM_LBUTTONDOWN||m->message==WM_RBUTTONDOWN||m->message==WM_KEYDOWN||m->message==WM_CAPTURECHANGED){panStop();return false;}
  if(m->message!=WM_MOUSEMOVE)return m->message==WM_MOUSEWHEEL;
  if(m->hwnd!=tl||(!EMU&&GetKeyState(VK_MBUTTON)>=0)){panStop();return false;}
  POINT p;if(!pan.smooth||!xGCP(&p))p=scr(tl,c.x,c.y);int d=p.x-pan.last.x;
  if(!pan.moved&&abs(p.x-pan.at.x)<3&&abs(p.y-pan.at.y)<3){*r=0;return true;}pan.moved=true;
  DWORD t=GetTickCount();double dt=max(4,(int)(t-pan.tv));if(t-pan.tv>120)pan.vx=pan.vy=0;else{pan.vx=pan.vx*.7+abs(d)*300.0/dt;pan.vy=pan.vy*.7+abs(p.y-pan.last.y)*300.0/dt;}pan.tv=t;   // px per second, smoothed
  if(abs(p.x-pan.ix)>=6){pan.hx=p.x>pan.ix?1:-1;pan.ix=p.x;pan.tx=t;}if(abs(p.y-pan.iy)>=6){pan.hy=p.y>pan.iy?1:-1;pan.iy=p.y;pan.ty=t;}   // hx, hy: where the hand is going, a trembling finger aside
  if(p.y!=pan.last.y)pan.diry=p.y>pan.last.y?1:-1;
  if(d)pan.dir=d>0?1:-1;pan.rx+=d;if(vpOn())pan.ry=vpLag(pan.last.y);pan.ry+=p.y-pan.last.y;pan.last=p;
  POINT a=pan.at;ScreenToClient(tl,&a);
  if(!pan.smooth)panStepX(m,f,p.x,false);
  else{
    /* each direction joins in once the hand clearly uses it: the main one at once, the other after 6 px that are not just drift */
    int ax=abs(p.x-pan.rfx),ay=abs(p.y-pan.rfy);bool first=!pan.fx&&!pan.fy&&!pan.was,rec=pan.was||pan.fx||pan.fy||pan.noV,ox=false,oy=false;double vx,vy;panSpeed(vx,vy);
    if(first){ox=ax>=3&&ax>=ay;oy=ay>=3&&ay>ax;}
    if(!pan.fx&&!ox&&ax>=6){if(rec?vx*3>vy:ax*4>=ay)ox=true;}
    if(!pan.fy&&!oy&&ay>=6){if(rec?vy*3>vx:ay*4>=ax)oy=true;}
    if(ox&&!pan.fx){pan.fx=true;pan.tx=t;smPanFree(true,pan.was?p.x:panRef(p.x,pan.rfx));}
    if(oy&&!pan.fy&&a.y>=gQ.bottom&&!pan.noV){pan.ty=t;
      if(vpOn()){pan.fin=0;vpFree(true,p.y);pan.fy=true;}
      else{int cx,k0,k1,r0,r1;if(vFind(tl,a.y,cx,k0,k1,r0,r1)&&a.y>=k0-5&&a.y<=k1+5&&(r0>k0+8||r1<k1-8)){RECT z={0,k0-4,cx-6,k1+5};smBegin(tl);smStepDone();pan.fy=vpStart(tl,z,gQ.left+1,pan.was?p.y:panRef(p.y,pan.rfy),EMU_ON,EMU_Y);}
        if(!pan.fy)pan.noV=true;}}
    if(pan.fx)panStepX(m,f,p.x,false);
    if(pan.fy&&vpOn()&&!pan.fin)panStepY(p.y);
    panIdle();if(!pan.noV){*r=0;return true;}}   // no smooth motion up and down here: the host's own steps below
  double st=pan.perPx>0?pan.perPx:14;   // height of one vertical step, learned below
  if(pan.smooth&&a.y>=gQ.bottom&&fabs(pan.ry)>=st*.6&&!panRoom(pan.ry>0?1:-1))pan.ry=0;   // nothing to scroll that way: a useless step would only throw the sideways pictures away
  if(a.y>=gQ.bottom&&fabs(pan.ry)>=st*.6){int k=min(12,max(1,(int)(fabs(pan.ry)/st+.4))),g=pan.ry>0?1:-1;Strip u,v;bool ok=strip(u,0),seen=false;int mv=0;
    give(m,f,tl,WM_MOUSEWHEEL,CTL,pan.at,g*k*120);
    if(ok&&strip(v,1))mv=stripMove(u,v,pan.perPx>0?(int)(k*pan.perPx*1.5)+10:min(v.h*2/3,k*200),g,seen);else seen=true;
    if(mv){pan.ry-=mv;double q=abs(mv)/(double)k;if(q>=6)pan.perPx=q;}      // a step cut short by the end of the tracks teaches nothing
    else if(seen)pan.ry-=g*k*(pan.perPx>0?pan.perPx:40);else if(S->mode==2&&panRoom(g))pan.ry-=g*k*(pan.perPx>0?pan.perPx:17);   /* not drawn yet, but it will be */
    else{pan.ry=0;pan.perPx=0;}}
  *r=0;return true;}

#include "panels.inl"

static bool nav(const MSG*m,tDisp f,LRESULT*r){                // true = handled here
  if(ov.on||active)return false;
  /* switched off in the middle of a gesture: let go of it */
  if(pan.on&&!on(NAV_PAN))panStop();if(io.mode&&!on(NAV_RULER))ioStop();if(!on(NAV_CLICK))ck.on=selTool=false;
  /* smooth motion was just turned on: learn the layout again, this time for the pictures too */
  static LONG was=0;if(S->mode!=was&&!pan.on&&!io.mode){if(S->mode==4&&tl)gStale=true;was=S->mode;}
  if(!S->mode||(!S->nav&&S->mode!=4))return false;
  UINT id=m->message;bool wheel=id==WM_MOUSEWHEEL||id==WM_MOUSEHWHEEL;
  if(!wheel&&(id<WM_MOUSEFIRST||id>WM_MOUSELAST)&&id!=WM_KEYDOWN&&id!=WM_CAPTURECHANGED)return false;
  /* never step into a drag the user is making with another button */
  if(!pan.on&&(wheel||id==WM_MBUTTONDOWN||id==WM_MBUTTONDBLCLK)&&(m->wParam&(MK_LBUTTON|MK_RBUTTON)))return false;
  /* the panel was resized, or its header column dragged: the layout must be learned again */
  static int dn=-99999;POINT mp={(short)LOWORD(m->lParam),(short)HIWORD(m->lParam)};
  bool onBar=m->hwnd==tl&&mp.y>=gR.bottom-34;            // the horizontal scrollbar runs below the header column too
  if(m->hwnd==tl&&id==WM_LBUTTONDOWN)dn=onBar?-99999:mp.x;
  if(m->hwnd==tl&&id==WM_LBUTTONUP){if(dn<gQ.left+8&&abs(mp.x-dn)>=3&&dn>-99999)gStale=true;dn=-99999;}
  RECT cl;if(tl&&IsWindow(tl)&&!pan.on&&!io.mode&&GetClientRect(tl,&cl)&&(cl.right!=gCli.right||cl.bottom!=gCli.bottom)){gStale=true;gRight=0;}
  if(wheel&&!pan.on&&(pan.fin||pan.out))panQuiet();
  if(wheel){HWND h=panelAt(m,mp);if(h&&(h!=tl||gStale||!tlKnown()))probeTl(m,f,h,mp);}
  if(wheel&&on(NAV_MON|NAV_EC)&&wheelOther(m,f,r))return true;
  if(!tlKnown()||gStale||(m->hwnd!=tl&&!wheel)){                       // new or reopened timeline: learn it while the pointer passes over
    if(id==WM_MOUSEMOVE&&!onBar&&!(m->wParam&(MK_LBUTTON|MK_RBUTTON|MK_MBUTTON))&&!GetCapture()&&!mods()){POINT c={(short)LOWORD(m->lParam),(short)HIWORD(m->lParam)};probeTl(m,f,m->hwnd,scr(m->hwnd,c.x,c.y));}
    if(!tlKnown())return false;if(gStale&&!wheel&&!pan.on&&!io.mode){ck.on=false;return false;}}
  if(!S->nav)return false;                                     // gestures off: only the layout above is kept current
  if(pan.on||on(NAV_PAN))if(panMsg(m,f,r))return true;
  if(wheel){if(!on(NAV_WHEEL))return false;
    if(m->hwnd!=tl){POINT s={(short)LOWORD(m->lParam),(short)HIWORD(m->lParam)};HWND w=WindowFromPoint(s);if(w!=tl&&!IsChild(tl,w))return false;}
    return wheelTl(m,f,r);}
  if(on(NAV_RULER)&&rulerMsg(m,f,r))return true;
  toolWatch(m,true);if(!on(NAV_CLICK)){ck.on=false;return false;}
  if(id==WM_LBUTTONUP&&ck.on&&m->hwnd==tl){ck.on=false;*r=core(m,f);
    if(IsWindow(tl)&&!mods()){clickRuler(m,f,ck.c.x);hoverBack(m,f,scr(tl,ck.c.x,ck.c.y));S->navN[7]++;}return true;}
  clickWatch(m);return false;}
