// ---- dragging the playhead ----
/* The pictures of the timeline are kept without the playhead; the playhead itself is drawn on top, right under the pointer.
   When it reaches an edge the host scrolls from a timer in large jumps: the pictures glide after those. Included by smooth.cpp. */
static struct{IDCompositionVisual*v[2];IDCompositionSurface*s[2];}hv={};   // head, line
static struct{int yb,lo,hi,hx,px,y0,y1;double off,offT,fx;bool end;DWORD col;int h0,miss;double v;}hd;   // client pixels; hx: the host's own playhead in the last picture
const int HW=15,HH=13;
static void hDrop(){for(int i=0;i<2;i++){REL(hv.v[i]);REL(hv.s[i]);}headOn=false;}
static void hGone(){for(int i=0;i<2;i++)if(hv.v[i])topV->RemoveVisual(hv.v[i]);hDrop();}
static bool blue(DWORD c){return (int)(c&255)-(int)(c>>16&255)>70;}
static int headIn(const DWORD*p){int y=hd.yb-10-G.top;if(y<0||y>=Ht)return -1;const DWORD*r=p+(size_t)y*W;int run=0;for(int x=0;x<=W;x++){if(x<W&&blue(r[x])){run++;continue;}if(run>=6&&run<=HW)return G.left+(x-run==0?x-6:x==W?x-run+5:x-1-run/2);run=0;}return -1;}
/* take the playhead out of the fresh picture: the line gives way to the column beside it, the head to what was seen there before */
static void scrubHead(){
  DWORD*p=(DWORD*)cur;const DWORD*q=(const DWORD*)prv;int h=headIn(p);hd.hx=h;if(h<0)return;int x=h-G.left,yb=hd.yb-G.top;
  int lx=x;for(int d:{0,-1,1})if(x+d>=0&&x+d<W&&blue(p[(size_t)min(Ht-1,yb+3)*W+x+d])){lx=x+d;break;}
  DWORD c=p[(size_t)min(Ht-1,yb+3)*W+lx];int y1=yb;while(y1<Ht&&p[(size_t)y1*W+lx]==c)y1++;if(y1>yb+8&&G.top+y1>=hd.y1){hd.col=c;hd.y0=hd.yb;hd.y1=G.top+y1;}   // it only ever turns out longer: a clip may be drawn across it
  int sx=lx>0?lx-1:lx+1;for(int y=max(0,yb-1);y<Ht&&(y<y1||G.top+y<hd.y1);y++)if(y<y1||p[(size_t)y*W+lx]==c)p[(size_t)y*W+lx]=p[(size_t)y*W+sx];
  int far_=hd.fx<-1e8?0:abs(h-(int)hd.fx);bool old=havePrev&&hd.fx>-1e8&&far_>HW;   // the previous picture shows what is under the head now
  for(int y=max(0,yb-HH);y<yb&&y<Ht;y++)for(int i=-HW/2-1;i<=HW/2+1;i++){int k=x+i;if(k<0||k>=W)continue;DWORD&d=p[(size_t)y*W+k];if(old)d=q[(size_t)y*W+k];else if(blue(d)||i==0)d=0xff1d1d1d;}}
static void hPlace(double dt){
  int x=hd.end?hd.px:pointerX()-hOrg;double w=max((double)hd.lo,min((double)hd.hi,(double)x));hd.off+=(hd.offT-hd.off)*(1-exp(-30*dt));double at=max((double)hd.lo,min((double)hd.hi,w+hd.off));
  hv.v[0]->SetOffsetX((float)(at-HW/2));D2D_MATRIX_3X2_F m={1,0,0,(float)max(1,hd.y1-hd.y0),(float)floor(at+.5),(float)hd.y0};hv.v[1]->SetTransform(m);hShown=at;if(L->n<20000){Tick&t=L->t[L->n];t.t=now();t.s=(float)at;t.target=(float)(TB+res);t.kind=30;t.p=x;L->n++;}}
static bool hSprites(){ // drawn from the host's own playhead
  int h=hd.hx;if(h<0||!bits)return false;static DWORD px[HW*HH],ln[1];const DWORD*p=(const DWORD*)bits;int x=h-G.left,y0=hd.yb-HH-G.top;
  for(int j=0;j<HH;j++)for(int i=0;i<HW;i++){int k=x-HW/2+i,y=y0+j;DWORD c=k>=0&&k<W&&y>=0&&y<Ht?p[(size_t)y*W+k]:0;px[j*HW+i]=blue(c)?c|0xff000000:0;}
  ln[0]=hd.col|0xff000000;for(int i=0;i<2;i++){int w=i?1:HW,hh=i?1:HH;if(!ok(dc->CreateVisual(&hv.v[i]))||!ok(dc->CreateSurface(w,hh,DXGI_FORMAT_B8G8R8A8_UNORM,i?DXGI_ALPHA_MODE_IGNORE:DXGI_ALPHA_MODE_PREMULTIPLIED,&hv.s[i]))||!put(hv.s[i],i?ln:px,w,w,hh))return false;hv.v[i]->SetContent(hv.s[i]);hv.v[i]->SetBorderMode(DCOMPOSITION_BORDER_MODE_HARD);hv.v[i]->SetBitmapInterpolationMode(i?DCOMPOSITION_BITMAP_INTERPOLATION_MODE_NEAREST_NEIGHBOR:DCOMPOSITION_BITMAP_INTERPOLATION_MODE_LINEAR);}
  hv.v[0]->SetOffsetY((float)(hd.yb-HH));topV->AddVisual(hv.v[1],TRUE,root);topV->AddVisual(hv.v[0],TRUE,hv.v[1]);return true;}
static void hOff(){hGone();if(active)hide(2);else{rootOff();dc->Commit();}}
/* why a start was refused, for the log: 1 not ready, 2 no picture, 3 no playhead seen, 4 it is not under the pointer yet, 5 line not found */
static void hNote(int k,int p){if(L->n<20000){Tick&t=L->t[L->n];t.t=now();t.s=(float)k;t.target=(float)hd.hx;t.kind=31;t.p=p;L->n++;}}
void smHeadSpeed(double v){hd.v=v;}
double smHeadLeft(){return headOn?fabs(res):0;}
bool smHeadOn(){return headOn&&!hd.end;}
bool smHeadStart(HWND h,int yb,int lo,int hi,int pointer,int origin,volatile LONG*e,volatile LONG*ex){ // yb: bottom of the ruler; pointer in client pixels, origin: screen x of client 0
  if(!smReady(h)||!ready||pan){hNote(1,pointer);return false;}AcquireSRWLockExclusive(&lk);bool r=false;
  if(ready){if(vOn)vHide(12);if(active)hide(3);if(headOn)hGone();hd={yb,lo,hi,-1,pointer,yb,yb,0,0,-1e9,false,0,0,0,600};hOrg=origin;
    if(scene()){headOn=true;bool g=grab();if(g&&hd.hx>=0&&abs(hd.hx-pointer)<=12&&hd.y1>hd.y0+20){TA=1;TB=0;la=va=res=vr=0;Xf=W/2;hd.fx=hd.h0=hd.hx;hd.offT=hd.off=hd.hx-max(lo,min(hi,pointer));pEmu=e;pEmuX=ex;
        if(push(false)&&hSprites()){place();hPlace(0);tgt->SetRoot(topV);if(ok(dc->Commit())){active=true;L->active=1;L->shows++;lastT=now();stiff=30;havePrev=true;r=true;lg(1);}}}
      if(!r)hNote(!g?2:hd.hx<0?3:abs(hd.hx-pointer)>12?4:5,pointer);
      if(!r){for(int i=0;i<2;i++)if(hv.v[i])topV->RemoveVisual(hv.v[i]);hDrop();if(!active){for(auto&f:fr)if(f.on){root->RemoveVisual(f.v);f.on=false;}newest=-1;}}}}
  ReleaseSRWLockExclusive(&lk);if(r)SetEvent(wake);return r;}
bool smHeadStep(HWND h,int pointer){ // after the host drew: where is its playhead, and did the timeline scroll? true = it scrolled
  if(!headOn||!active||!smReady(h))return false;if(!grab())return false;double e0=sad(0),best=e0;int dx=0;bool far_=false,moved_=false;
  bool edge=pointer<=hd.lo+14||pointer>=hd.hi-14;   // only there does the host scroll, and only outwards
  if(e0>.6&&edge){int lim=W*7/10,dir=pointer>=(hd.lo+hd.hi)/2?-1:1;double score=e0;for(int i=1;i<=lim;i++){int v=dir*i;double e=sad(v),q=e+i*.0003;if(q<score){score=q;best=e;dx=v;}}
    if(dx&&best<e0*.5)moved_=true;else{dx=0;if(e0>6&&(pointer<=hd.lo+2||pointer>=hd.hi-2)){dx=dir*W;far_=moved_=true;}}}
  L->err0=(LONG)(e0*1000);L->errBest=(LONG)(best*1000);if(moved_)L->dx=dx;
  AcquireSRWLockExclusive(&lk);if(headOn&&active){
    if(hd.hx>=0){hd.offT=hd.hx-max(hd.lo,min(hd.hi,pointer));if(fabs(hd.offT)>14){hd.offT=0;if(hd.hx==hd.h0&&pointer>hd.lo+2&&pointer<hd.hi-2&&++hd.miss>=6){hOff();ReleaseSRWLockExclusive(&lk);return false;}}else hd.miss=0;hd.fx=hd.hx;}   // the host's playhead stays behind: something else is being dragged
    if(moved_){double b=dx;if(far_||fabs(res-dx)>W*1.7){double cap=W*1.7,room=b<0?cap-res:cap+res;b=b*res>0?(b<0?-1:1)*(fabs(res)+W):(b<0?-1:1)*max(0.0,min(min(fabs(b),(double)W),room));}
      TB+=b;res-=b;L->frames++;}
    if(push(!moved_)){place();dc->Commit();lg(1);}else hide(3);}
  ReleaseSRWLockExclusive(&lk);SetEvent(wake);return moved_;}
void smHeadEnd(bool now_){AcquireSRWLockExclusive(&lk);if(headOn){if(now_||!active)hOff();else{hd.end=true;hd.px=hd.hx>=0?hd.hx:hd.px;double x=hShown;hd.off=x-hd.px;hd.offT=0;}}stiff=26;ReleaseSRWLockExclusive(&lk);SetEvent(wake);}
