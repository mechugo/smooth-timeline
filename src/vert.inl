// ---- vertical motion: one half of the tracks (video or audio), headers included ----
/* Same idea as the sideways motion, but only a shift up or down. Included by smooth.cpp; lk is held where noted. */
/* v2: the header part, only while a hand moves the tracks both ways */
struct VFrame{IDCompositionVisual*v,*v2;IDCompositionSurface*s;double B,Bx;bool on;};static VFrame vf[N];static int vNew=-1;
static IDCompositionVisual*vRoot=0,*vHead=0;   // VX: width of the header part, 0 = everything moves together
static volatile bool vHold=false,vFree=false;static bool vMiss=false;static LONG64 vOdd=0;static double vpan0=0;static int vpY=0;
static int VW=0,VH=0;static double vT=0,vRes=0,vVr=0,vStiff=26;
static HDC vdc=0;static HBITMAP vbm=0;static BYTE*vbits=0,*vg0=0,*vg1=0;static int vcw=0,vch=0; // vg1 newest grey picture, vg0 the one before
static struct{IDCompositionVisual*v[2];IDCompositionSurface*s[2];}vv={};   // bare track, thumb
static struct{int x,k0,k1,len;double h0;int py;bool wall;double ratio,sumD,sumX;int steps;}vb;static volatile LONG*pEmuY=0;
const int VBW=12,VBC=8;   // width of the scrollbar, half height kept around each round handle
static int pointerY(){if(pEmu&&*pEmu&&pEmuY)return *pEmuY;POINT p;GetCursorPos(&p);return p.y;}
static void lgv(int k){if(L->n<20000){Tick&t=L->t[L->n];t.t=now();t.s=(float)vRes;t.target=(float)vT;t.kind=k;t.p=k==10&&vPan?pointerY():0;L->n++;}}
static void vbDrop(){for(int i=0;i<2;i++){REL(vv.v[i]);REL(vv.s[i]);}vbOn=false;}
static void vDrop(){vbDrop();for(auto&f:vf){REL(f.v);REL(f.v2);REL(f.s);f.on=false;}REL(vRoot);REL(vHead);VW=VH=VX=0;vNew=-1;vOn=vPan=false;}
static void vOut(VFrame&f){vRoot->RemoveVisual(f.v);if(VX)vHead->RemoveVisual(f.v2);f.on=false;}
static void vPlace(){double x=VX?vB():0;for(auto&f:vf)if(f.on){float y=(float)(vT+vRes-f.B);f.v->SetOffsetY(y);if(VX){f.v2->SetOffsetY(y);f.v->SetOffsetX((float)(x-f.Bx-VX));}}}
static void rootOff(){if(!active&&!barOn&&!vOn&&!vbOn&&!headOn)tgt->SetRoot(0);}
static void vHide(int kind){if(!vOn)return;vOn=vPan=false;for(auto&f:vf)if(f.on)vOut(f);vNew=-1;vRes=vVr=0;rootOff();dc->Commit();lgv(kind);if(dead)drop();}
static bool vScene(const RECT&r,int split=0){ // lock held
  if(!scene())return false;if(vRoot&&EqualRect(&r,&VR)&&split==VX)return true;
  if(vRoot)topV->RemoveVisual(vRoot);if(vHead)topV->RemoveVisual(vHead);for(auto&f:vf){REL(f.v);REL(f.v2);REL(f.s);f.on=false;}REL(vRoot);REL(vHead);vNew=-1;vOn=vPan=false;VX=split;
  VR=r;VW=r.right-r.left;VH=r.bottom-r.top;if(!ok(dc->CreateVisual(&vRoot)))return false;
  vRoot->SetOffsetX((float)(r.left+VX));vRoot->SetOffsetY((float)r.top);D2D_RECT_F c={0,0,(float)(VW-VX),(float)VH};vRoot->SetClip(c);topV->AddVisual(vRoot,TRUE,root);
  if(VX){if(!ok(dc->CreateVisual(&vHead)))return false;vHead->SetOffsetX((float)r.left);vHead->SetOffsetY((float)r.top);D2D_RECT_F q={0,0,(float)VX,(float)VH};vHead->SetClip(q);topV->AddVisual(vHead,TRUE,vRoot);}
  for(auto&f:vf){if(!ok(dc->CreateVisual(&f.v))||!ok(dc->CreateSurface(VW,VH,DXGI_FORMAT_B8G8R8A8_UNORM,DXGI_ALPHA_MODE_IGNORE,&f.s)))return false;f.v->SetContent(f.s);f.v->SetBitmapInterpolationMode(DCOMPOSITION_BITMAP_INTERPOLATION_MODE_LINEAR);f.v->SetBorderMode(DCOMPOSITION_BORDER_MODE_HARD);
    if(VX){D2D_RECT_F q={(float)VX,0,(float)VW,(float)VH};f.v->SetClip(q);if(!ok(dc->CreateVisual(&f.v2)))return false;f.v2->SetContent(f.s);f.v2->SetBitmapInterpolationMode(DCOMPOSITION_BITMAP_INTERPOLATION_MODE_LINEAR);f.v2->SetBorderMode(DCOMPOSITION_BORDER_MODE_HARD);}}
  return true;}
static bool vGrab(){
  RECT c;GetClientRect(H,&c);if(c.right<VR.right||c.bottom<VR.bottom)return false;
  if(vcw!=VW||vch!=VH){if(!vdc)vdc=CreateCompatibleDC(0);BITMAPINFO bi={{40,VW,-VH,1,32}};void*px=0;HBITMAP nb=CreateDIBSection(0,&bi,0,&px,0,0);if(!nb)return false;SelectObject(vdc,nb);if(vbm)DeleteObject(vbm);vbm=nb;vbits=(BYTE*)px;
    vcw=VW;vch=VH;for(BYTE**q:{&vg0,&vg1}){_aligned_free(*q);*q=(BYTE*)_aligned_malloc((size_t)VW*VH+64,16);}if(!vg0||!vg1){vcw=0;return false;}}
  HDC d=GetDC(H);BOOL r=BitBlt(vdc,0,0,VW,VH,d,VR.left,VR.top,SRCCOPY);ReleaseDC(H,d);GdiFlush();if(!r)return false;
  BYTE*x=vg0;vg0=vg1;vg1=x;for(int i=0,n=VW*VH;i<n;i++)vg1[i]=(BYTE)((vbits[i*4]+2*vbits[i*4+1]+vbits[i*4+2])>>2);return true;}
static bool vPush(){int i=(vNew+1)%N;VFrame&f=vf[i];if(f.on)vOut(f);
  if(!put(f.s,(DWORD*)vbits,VW,VW,VH))return false;f.B=vT;f.Bx=TB;f.on=true;bool up=vNew>=0&&vf[vNew].on;vRoot->AddVisual(f.v,TRUE,up?vf[vNew].v:0);if(VX)vHead->AddVisual(f.v2,TRUE,up?vf[vNew].v2:0);vNew=i;return true;}
static double vsad(int d,double cap=1e9,bool all=false){int a=max(0,d),b=min(VH,VH+d);if(b-a<VH/4)return 1e9;__m128i z=_mm_setzero_si128();int n=(VX&&!all?VX:VW)/16*16;double full=(double)n*(b-a),top=cap*full;
  auto sum=[&]{return (double)(_mm_cvtsi128_si64(z)+_mm_cvtsi128_si64(_mm_srli_si128(z,8)));};   // stops as soon as it cannot win any more
  for(int y=a;y<b;y++){const BYTE*p=vg0+(size_t)(y-d)*VW,*q=vg1+(size_t)y*VW;for(int i=0;i<n;i+=16)z=_mm_add_epi64(z,_mm_sad_epu8(_mm_loadu_si128((__m128i*)(p+i)),_mm_loadu_si128((__m128i*)(q+i))));if(sum()>top)return 1e9;}
  return sum()/full;}
/* how far the tracks moved: g is the direction asked for (+1 down). The true shift matches almost exactly, labels included */
static bool vFull(int g,double e0,int&dy,double&best){int lim=VH*7/10;double score=1e9;best=1e9;
  for(int i=0;i<=lim;i++)for(int k=0;k<(i?2:1);k++){int v=k?-g*i:g*i;double e=vsad(v,score),q=(k?e*1.5+.02:e)+i*.0002;if(q<score){score=q;best=e;dy=v;}}
  L->dx=dy;L->err0=(LONG)(e0*1000);L->errBest=(LONG)(best*1000);return best<e0*.6&&(best<1.5||best<e0*.25);}
static void vSnap(){lgv(14);for(auto&f:vf)if(f.on)vOut(f);vNew=-1;if(vPan)vpan0-=vT;vT=vRes=vVr=0;}
static void vAdvance(int dy,bool good){ // lock held: the newest picture is dy lower than the one before
  if(!good){vSnap();if(!vPush())vHide(13);else{vPlace();dc->Commit();}return;}
  vT+=dy;vRes-=dy;if(fabs(vRes)>VH*2.2)vSnap();if(!vPush())vHide(13);else{vPlace();dc->Commit();L->frames++;lgv(11);}}
/* further than the view: let the new picture follow right behind the last one */
static int vFit(int dy,bool far_){if(!far_&&abs(dy)<VH&&fabs(vRes-dy)<=VH*1.7)return dy;double g=dy<0?-1:1;if(dy*vRes>0)return (int)(g*(fabs(vRes)+VH));double room=VH*1.7+(dy<0?-vRes:vRes);return (int)(g*max(0.0,min(min((double)abs(dy),(double)VH),room)));}
bool vsPoll(HWND h,int g){ // a wheel step that showed nothing yet: has it arrived? the host may apply it later. True only for a real step that way
  if(!smReady(h)||!vOn||VX||!vGrab())return false;double e0=vsad(0);if(e0<.05)return false;
  double score=1e9,best=1e9;int dy=0,lim=VH*7/10;for(int i=1;i<=lim;i++){double e=vsad(i*g,score),q=e+i*.0002;if(q<score){score=q;best=e;dy=i*g;}}
  if(!(best<e0*.4&&(best<1.5||best<e0*.2))){BYTE*x=vg0;vg0=vg1;vg1=x;return false;}   // still drawing, or something else changed: keep the last good picture and look again
  AcquireSRWLockExclusive(&lk);if(vOn&&!VX){vAdvance(vFit(dy,false),true);lastT=now();}ReleaseSRWLockExclusive(&lk);SetEvent(wake);return true;}
bool vsBegin(HWND h,const RECT&r){
  if(!smReady(h)||!ready||!IsWindow(h)||pan)return false;if(r.right-r.left<100||r.bottom-r.top<24)return false;
  AcquireSRWLockExclusive(&lk);bool done=false;
  if(ready){inStep=true;if(active)hide(3);if(vOn&&!EqualRect(&r,&VR))vHide(12);
    if(vScene(r)){if(vOn)done=true;else if(vGrab()){vT=vRes=vVr=0;if(vPush()){vPlace();tgt->SetRoot(topV);if(ok(dc->Commit())){vOn=true;L->shows++;lastT=now();lgv(11);done=true;}}}}}
  ReleaseSRWLockExclusive(&lk);return done;}
void vsEnd(HWND h,int g,double est){
  if(!smReady(h)||!vOn)return;int dy=0;double best=0;bool far_=false,good=vGrab();   // compared before taking the lock; inStep keeps the scene alive
  if(good){double e0=vsad(0);if(e0>=.05&&!vFull(g,e0,dy,best)){if(est==0)dy=0;else if(fabs(est)>VH*.6){dy=est<0?-VH:VH;far_=true;}else good=false;}}   // est 0: something else was repainted
  AcquireSRWLockExclusive(&lk);if(vOn){bool idle=vRes==0&&vVr==0;if(!good)L->rejects++;else dy=vFit(dy,far_);vAdvance(dy,good);if(idle)lastT=now();}ReleaseSRWLockExclusive(&lk);SetEvent(wake);}
// the thumb of a vertical scrollbar, drawn under the pointer itself
static void vbPlace(){double a=vb.h0,d=vb.wall?0:pointerY()-vb.py;d=max(min(0.0,vb.k0+6-a),min(max(0.0,vb.k1-5-(a+vb.len)),d));vv.v[1]->SetOffsetY((float)(a+d-VBC));}
static void vbOff(){for(int i=0;i<2;i++)if(vv.v[i])topV->RemoveVisual(vv.v[i]);vbDrop();rootOff();dc->Commit();vStiff=26;}
bool vsBarStart(HWND h,int x,int k0,int k1,int r0,int r1,int pointer,volatile LONG*e,volatile LONG*ey){
  if(!smReady(h)||!ready||pan)return false;RECT c;GetClientRect(h,&c);int n=k1-k0+1,len=r1-r0,m=len+2*VBC;if(n<40||n>6000||len<10||x<VBW/2||x+VBW/2>c.right)return false;
  int bare=r0-VBC>=k0?r0-VBC:r1+VBC<=k1?r1+VBC:-1;if(bare<0)return false;   // nothing to scroll
  AcquireSRWLockExclusive(&lk);bool r=false;
  if(ready&&scene()){BITMAPINFO bi={{40,VBW,-n,1,32}};void*p=0;HBITMAP b=CreateDIBSection(0,&bi,0,&p,0,0);HDC md=b?CreateCompatibleDC(0):0;
    if(md){HGDIOBJ o=SelectObject(md,b);HDC d=GetDC(h);BitBlt(md,0,0,VBW,n,d,x-VBW/2,k0,SRCCOPY);ReleaseDC(h,d);GdiFlush();DWORD*px=(DWORD*)p,tk[VBW];memcpy(tk,px+(size_t)(bare-k0)*VBW,sizeof tk);
      DWORD*th=(DWORD*)malloc((size_t)VBW*m*4);
      if(th){for(int j=0;j<m;j++){int y=r0-VBC+j-k0,v=j<VBC?j-VBC:j>=len+VBC?j-len-VBC:0;for(int i=0;i<VBW;i++){int u=i-VBW/2;th[j*VBW+i]=y<0||y>=n||((j<VBC||j>=len+VBC)&&(2*u+1)*(2*u+1)+(2*v+1)*(2*v+1)>196)?tk[i]:px[(size_t)y*VBW+i];}}
        for(int j=max(0,r0-VBC-k0);j<=min(n-1,r1+VBC-k0);j++)memcpy(px+(size_t)j*VBW,tk,sizeof tk);
        vbDrop();r=true;for(int i=0;i<2&&r;i++){int hh=i?m:n;r=ok(dc->CreateVisual(&vv.v[i]))&&ok(dc->CreateSurface(VBW,hh,DXGI_FORMAT_B8G8R8A8_UNORM,DXGI_ALPHA_MODE_IGNORE,&vv.s[i]))&&put(vv.s[i],i?th:px,VBW,VBW,hh);
          if(r){vv.v[i]->SetContent(vv.s[i]);vv.v[i]->SetBorderMode(DCOMPOSITION_BORDER_MODE_HARD);vv.v[i]->SetOffsetX((float)(x-VBW/2));}}
        if(r){vv.v[0]->SetOffsetY((float)k0);topV->AddVisual(vv.v[0],TRUE,root);topV->AddVisual(vv.v[1],TRUE,vv.v[0]);}else vbDrop();free(th);}
      SelectObject(md,o);DeleteDC(md);}
    if(b)DeleteObject(b);
    if(r){pEmu=e;pEmuY=ey;vb={x,k0,k1,len,(double)r0,pointer,false,0,0,0,0};vStiff=42;vbOn=true;vbPlace();tgt->SetRoot(topV);ok(dc->Commit());lastT=now();}}
  ReleaseSRWLockExclusive(&lk);if(r)SetEvent(wake);return r;}
void vsBarStep(HWND h,int pointer,int r0){ // after the host painted: its thumb starts at r0
  if(!smReady(h)||!vbOn)return;double m=r0-vb.h0;int dy=0;bool far_=false,good=vOn&&vGrab();
  if(good){double e0=vsad(0),best=1e9,pred=-vb.ratio*m;int lim=VH*7/10;
    if(e0>=.05){
      if(vb.ratio>0&&fabs(pred)>lim){dy=(int)floor(pred+.5);far_=true;}
      else{bool hit=false;if(vb.ratio>0){int c=(int)floor(pred+.5),q=4+(int)(vb.ratio*.6);for(int i=0;i<=q;i++)for(int v:{c-i,c+i})if(abs(v)<=lim){double x=vsad(v);if(x<best){best=x;dy=v;}}hit=best<e0*.4;}
        if(!hit&&!vFull(m>0?-1:1,e0,dy,best)){if(m==0)dy=0;else{dy=vb.ratio>0?(int)floor(pred+.5):m>0?-VH:VH;far_=true;}}
        if(!far_&&good&&m!=0&&dy&&++vb.steps>1){vb.sumD+=-dy;vb.sumX+=m;if(fabs(vb.sumX)>=1&&vb.sumD/vb.sumX>.2)vb.ratio=vb.sumD/vb.sumX;}}}}
  AcquireSRWLockExclusive(&lk);
  if(vbOn){vb.wall=fabs((pointer-vb.py)-m)>1.5;vb.h0=r0;vb.py=pointer;}
  if(vOn){if(!good)L->rejects++;
    else dy=vFit(dy,far_);
    vAdvance(dy,good);}
  ReleaseSRWLockExclusive(&lk);SetEvent(wake);}
void vsBarEnd(){AcquireSRWLockExclusive(&lk);if(vbOn)vbOff();vStiff=26;ReleaseSRWLockExclusive(&lk);}
/* the hand (middle button) moves the tracks of one half both ways: names only up and down, clips also sideways with the pictures of smooth.cpp */
bool vpStart(HWND h,const RECT&r,int split,int y0,volatile LONG*e,volatile LONG*ey){ // y0: pointer row, in screen pixels, where the hand took hold
  if(!smReady(h)||!ready||!pan||split<40||r.right-r.left-split<100||r.bottom-r.top<24)return false;AcquireSRWLockExclusive(&lk);bool done=false;
  if(ready&&active&&!vbOn){inStep=true;if(vOn)vHide(12);
    if(vScene(r,split)&&vGrab()){vT=vRes=vVr=0;if(vPush()){vPlace();if(ok(dc->Commit())){vOn=vPan=true;pEmu=e;pEmuY=ey;vpY=y0;vpan0=0;vFree=true;vRate=abs(pointerY()-y0)>5?40:140;vMiss=false;vOdd=0;L->shows++;lgv(11);done=true;}}}
    inStep=false;}
  ReleaseSRWLockExclusive(&lk);return done;}
bool vpOn(){return vOn&&vPan;}
bool vpLive(){return vOn&&VX;}
void vpHold(bool x){if(x)vOdd=0;vHold=x;}            // a requested step is still to come: do not take the pictures away yet
int vpMax(){return VH*6/10;}             // the furthest step that can still be recognised
bool vpIn(int y){return y>=VR.top&&y<VR.bottom;}   // client pixels
void vpMoved(double d){AcquireSRWLockExclusive(&lk);if(vPan)vpan0-=d;ReleaseSRWLockExclusive(&lk);}   // the host went d further than the pictures know
bool vpFlat(int d){return abs(d)<VH*3/4&&vcw==VW&&vg0&&vg1&&(memcpy(vg0,vg1,(size_t)VW*VH),vsad(d)<.05);}   // would a move by d be invisible?
void vpBlind(int d){AcquireSRWLockExclusive(&lk);if(vOn&&VX){vT+=d;vRes-=d;if(!vPush())vHide(13);else{vPlace();dc->Commit();}}ReleaseSRWLockExclusive(&lk);}   // moved by d without any visible difference
bool vpMiss(){bool r=vMiss;vMiss=false;return r;}   // the tracks moved, but not by a distance that could be recognised
static double vWant(int y){return vpan0+(vFree?y-vpY:0);}
double vpLag(int y){AcquireSRWLockShared(&lk);double r=vWant(y)-vT;ReleaseSRWLockShared(&lk);return r;}
void vpWall(int y){AcquireSRWLockExclusive(&lk);vpan0=floor(vT+vRes+.5)-(vFree?y-vpY:0);ReleaseSRWLockExclusive(&lk);}   // the hand holds on to what is shown now; nothing moves
void vpFree(bool on,int y){AcquireSRWLockExclusive(&lk);if(on&&!vFree){vpan0=floor(vT+vRes+.5);vpY=y;vFree=true;vRate=abs(pointerY()-y)>5?40:140;}else if(!on){vpan0=vT;vFree=false;}ReleaseSRWLockExclusive(&lk);}
void vpFreeze(int y){AcquireSRWLockExclusive(&lk);if(vFree){vpan0+=y-vpY;vFree=false;}ReleaseSRWLockExclusive(&lk);}   // the hand stopped or let go here: finish the way to this place
/* Look whether the tracks moved, also long after the request: the host may apply it later. Returns how far.
   n: steps asked for (0 = none open), st: height of a step. Only a move that way and of a believable size counts; a picture that
   fits nothing was taken while the host was still drawing: drop it, keep the last good one to compare with, and look again. */
int vpStep(HWND h,int n,double st,bool sideways){
  if(!smReady(h)||!vpLive())return 0;static double refTB=0;bool same=false;if(!vGrab())return 0;
  int dy=0;bool good=true;double e0=vsad(0);
  if(e0>=.05){double score=1e9,best=1e9;int lim=VH*7/10,top=n&&st>0?min(lim,(int)(abs(n)*max(st*1.4,46.0))+2):lim;
    for(int i=1;i<=top;i++)for(int k=0;k<(n?1:2);k++){int d=(k?-i:i)*(n<0?-1:1);double e=vsad(d,score),q=e+i*.0002;if(q<score){score=q;best=e;dy=d;}}
    good=best<e0*.4&&(best<1.5||best<e0*.2);
    if(good&&refTB==TB&&!sideways){double f0=vsad(0,1e9,true),f=vsad(dy,1e9,true);good=f<f0*.6||f0<.3;}      // the clips must have moved along with the names
    L->dx=dy;L->err0=(LONG)(e0*1000);L->errBest=(LONG)(best*1000);}
  if(!good){LONG64 t=now();if(!vOdd)vOdd=t;BYTE*x=vg0;vg0=vg1;vg1=x;if(t-vOdd<freq/8)return 0;x=vg0;vg0=vg1;vg1=x;
    /* it stays odd: a longer step, or a late one from before the hand turned around? */
    double sc=1e9,be=1e9;int lim=VH*7/10;dy=0;for(int i=1;i<=lim;i++)for(int s:{1,-1}){if(n&&s<0&&i>48)continue;int d=i*s*(n<0?-1:1);double e=vsad(d,sc),q=e+i*.0002;if(q<sc){sc=q;be=e;dy=d;}}
    good=be<e0*.4&&(be<1.5||be<e0*.2);if(good&&refTB==TB&&!sideways){double f0=vsad(0,1e9,true),f=vsad(dy,1e9,true);good=f<f0*.6||f0<.3;}
    if(!good){dy=0;if(n)vMiss=true;else good=same=true;}}   // 0.12 s of that: it moved further than can be compared
  vOdd=0;if(good&&!dy&&!sideways&&!same)return 0;refTB=TB;
  AcquireSRWLockExclusive(&lk);if(vOn&&VX){if(!good){L->rejects++;if(vcw==VW){vSnap();if(!vPush())vHide(13);else{vPlace();dc->Commit();}}else vHide(13);}
    else{vT+=dy;vRes-=dy;if(!vPush())vHide(13);else{vPlace();dc->Commit();L->frames++;lgv(11);}}}
  ReleaseSRWLockExclusive(&lk);SetEvent(wake);return n&&dy*n<0?0:dy;}   // a step of the old direction does not answer this request
void vpEnd(){AcquireSRWLockExclusive(&lk);if(vPan){vPan=false;vVr=0;}ReleaseSRWLockExclusive(&lk);if(wake)SetEvent(wake);}
static void vTick(double dt){if(!vOn)return;
  if(vPan){double w=vWant(pointerY()),lo=vT,hi=vT;for(auto&f:vf)if(f.on){lo=min(lo,f.B);hi=max(hi,f.B);}w=max(lo,min(hi,w));   // never past what has been drawn
    vRes+=(w-vT-vRes)*(1-exp(-(vFree?vRate:30)*dt));vVr=0;vRate=min(140.0,vRate+dt*900);vPlace();lgv(10);return;}
  if(VX&&vHold){vVr=0;vPlace();lgv(10);return;}   // a requested step is still to come: stay where the hand left it
  double w=vStiff,e=exp(-w*dt),k=vVr+w*vRes;vRes=(vRes+k*dt)*e;vVr=(vVr-w*k*dt)*e;
  if(!inStep&&fabs(vRes)<.35&&fabs(vVr)<25&&!vHold&&(!VX||!active)){vHide(12);return;}vPlace();lgv(10);}
static void vRebase(double x){for(auto&f:vf)f.Bx-=x;}   // the sideways motion starts counting from here again
