#include "smooth.h"
#include <d3d11.h>
#include <dxgi1_2.h>
#include <dcomp.h>
#include <dwmapi.h>
#include <emmintrin.h>
#include <math.h>
#include <stdlib.h>
#include <initializer_list>
#pragma comment(lib,"d3d11.lib")
#pragma comment(lib,"dxgi.lib")
#pragma comment(lib,"dcomp.lib")
#pragma comment(lib,"dwmapi.lib")
#pragma comment(lib,"gdi32.lib")
static SmoothLog*L;static SRWLOCK lk=SRWLOCK_INIT;static HANDLE wake=0;static bool dead=false;
static HWND H=0;static RECT G;static bool headOn=false;static double hShown=0;static int hOrg=0;static void scrubHead();static void hDrop();static void hOff();static void hGone();static void hPlace(double);
static bool barOn=false,vOn=false,vbOn=false,vPan=false;static double stiff=26;static int W=0,Ht=0;
static ID3D11Device*dev=0;static ID3D11DeviceContext*ctx=0;static IDCompositionDevice*dc=0;static IDCompositionTarget*tgt=0;static HWND tgtH=0;static IDCompositionVisual*root=0,*topV=0;
const int N=16;struct Frame{IDCompositionVisual*v;IDCompositionSurface*s;double A,B;bool on;}; /* picture maps timeline u to x=A*u+B */ static Frame fr[N];static int newest=-1;
static double TA=1,TB=0;                 // where the host is (target view)
static double la=0,va=0;                 // ln(shown zoom / target zoom) and its speed
static double res=0,vr=0,Xf=0;           // remaining distance of the anchor point Xf and its speed
static double vA(){return TA*exp(la);}
static double vB(){double u=(Xf-TB)/TA;return Xf+res-vA()*u;}static bool active=false;static LONG64 lastT=0,freq=1;
static void barPlace();static HDC mdc=0;static HBITMAP bmp=0;static BYTE*bits=0;static BYTE*cur=0,*prv=0,*gc=0,*gp=0;static int cw=0,chh=0;static bool havePrev=false;static LONG64 prevAt=0;
static LONG64 now(){LARGE_INTEGER q;QueryPerformanceCounter(&q);return q.QuadPart;}
static int hand();
static void lg(int k){if(L->n<20000){Tick&t=L->t[L->n];t.t=now();t.s=(float)(res+la*W/2);t.target=(float)TB;t.kind=k;t.p=k?0:hand();L->n++;}}
static bool ok(HRESULT h){if(FAILED(h)){L->errors++;L->err0=h;dead=true;return false;}return true;}
#define REL(x) if(x){x->Release();x=0;}
static RECT VR={};static int VX=0;static bool push(bool);   // vert.inl: the half drawn on its own, and the width of its names column
static volatile bool inStep=false,pan=false,panFree=false;static double pan0=0,panRate=140,vRate=140;static int panX=0;   /* panFree: the hand moves this way too; otherwise the pictures rest at pan0 */
static volatile LONG*pEmu=0,*pEmuX=0;
static int pointerX(){if(pEmu&&*pEmu)return *pEmuX;POINT p;GetCursorPos(&p);return p.x;}
static int hand(){return pan?pointerX():0;}
static DWORD WINAPI anim(void*);
/* pace: one picture per refresh of the monitor that shows the panel, whatever its rate (60, 144, 240...) */
volatile LONG smHz=0,smTestHz=0;
static IDXGIFactory1*fac=0;static IDXGIOutput*out=0;static HMONITOR outM=0;
static void findOutput(HMONITOR m){if(out){out->Release();out=0;}if(fac){fac->Release();fac=0;}outM=m;if(FAILED(CreateDXGIFactory1(__uuidof(IDXGIFactory1),(void**)&fac))){fac=0;return;}
  IDXGIAdapter1*a=0;for(UINT i=0;!out&&fac->EnumAdapters1(i,&a)==S_OK;i++){IDXGIOutput*o=0;for(UINT j=0;!out&&a->EnumOutputs(j,&o)==S_OK;j++){DXGI_OUTPUT_DESC d;if(SUCCEEDED(o->GetDesc(&d))&&d.Monitor==m)out=o;else o->Release();}a->Release();}
  MONITORINFOEXW i;i.cbSize=sizeof i;DEVMODEW v={};v.dmSize=sizeof v;if(GetMonitorInfoW(m,&i)&&EnumDisplaySettingsW(i.szDevice,ENUM_CURRENT_SETTINGS,&v)&&v.dmDisplayFrequency>1)smHz=v.dmDisplayFrequency;else smHz=60;}
static void pickMonitor(HWND h){HMONITOR m=MonitorFromWindow(h,MONITOR_DEFAULTTONEAREST);if(m!=outM||!fac||!fac->IsCurrent())findOutput(m);}
static void nextRefresh(){static LONG64 last=0;
  int n=smTestHz>0?max(1,(int)((smHz+smTestHz/2)/smTestHz)):1;           /* test only: behave like a slower monitor */
  while(n-->0){LONG64 a=now();if(out&&SUCCEEDED(out->WaitForVBlank())){LONG64 b=now();if((b-a)*10000>freq*2||(b-last)*2*smHz>freq){last=b;continue;}}   /* a sleeping display returns at once */
    if(FAILED(DwmFlush()))Sleep(1000/max(30,(int)smHz));last=now();}}
bool smOldLook=false;
void smInit(SmoothLog*l){L=l;LARGE_INTEGER q;QueryPerformanceFrequency(&q);freq=q.QuadPart;}
static volatile LONG ready=0,starting=0;
static bool device(){
  if(!ok(D3D11CreateDevice(0,D3D_DRIVER_TYPE_HARDWARE,0,D3D11_CREATE_DEVICE_BGRA_SUPPORT,0,0,D3D11_SDK_VERSION,&dev,0,&ctx)))return false;
  IDXGIDevice*x=0;dev->QueryInterface(&x);HRESULT h=DCompositionCreateDevice(x,__uuidof(IDCompositionDevice),(void**)&dc);REL(x);if(!ok(h))return false;
  if(!wake){wake=CreateEventW(0,FALSE,FALSE,0);HANDLE t=CreateThread(0,0,anim,0,0,0);SetThreadPriority(t,THREAD_PRIORITY_ABOVE_NORMAL);CloseHandle(t);}InterlockedExchange(&ready,1);return true;}
static void vRebase(double);static void barDrop();static void vDrop();static void vHide(int);
static volatile LONG failed=0;static void revive();
static DWORD WINAPI warm(void*){if(!device())InterlockedExchange(&failed,1);return 0;}   // the graphics device takes ~0.25 s to start: do it off the UI thread
static void drop(){hDrop();barDrop();vDrop();for(auto&f:fr){REL(f.v);REL(f.s);f.on=false;}REL(root);REL(topV);REL(tgt);tgtH=0;newest=-1;}
static bool scene(){ // lock held
  if(tgt&&tgtH==H)return true;drop();
  HRESULT q=dc->CreateTargetForHwnd(H,TRUE,&tgt);if(FAILED(q)){L->errors++;L->err0=q;drop();return false;}   // this window only; another one may work
  if(!ok(dc->CreateVisual(&topV))||!ok(dc->CreateVisual(&root)))return false;topV->AddVisual(root,FALSE,0);tgtH=H;
  root->SetOffsetX((float)G.left);root->SetOffsetY((float)G.top);D2D_RECT_F c={0,0,(float)W,(float)Ht};root->SetClip(c);
  for(auto&f:fr){if(!ok(dc->CreateVisual(&f.v))||!ok(dc->CreateSurface(W,Ht,DXGI_FORMAT_B8G8R8A8_UNORM,DXGI_ALPHA_MODE_IGNORE,&f.s)))return false;f.v->SetContent(f.s);f.v->SetBitmapInterpolationMode(DCOMPOSITION_BITMAP_INTERPOLATION_MODE_LINEAR);f.v->SetBorderMode(DCOMPOSITION_BORDER_MODE_HARD);}
  return true;}
static void place(){double A=vA(),B=vB();for(auto&f:fr)if(f.on){double k=A/f.A;D2D_MATRIX_3X2_F m={(float)k,0,0,1,(float)(B-k*f.B),0};f.v->SetTransform(m);}}
static void hide(int kind){if(!active)return;active=false;L->active=0;if(headOn)hGone();for(auto&f:fr)if(f.on){root->RemoveVisual(f.v);f.on=false;}newest=-1;if(!barOn&&!vOn&&!vbOn&&!headOn)tgt->SetRoot(0);dc->Commit();la=va=res=vr=0;lg(kind);if(dead)drop();}
static bool push(bool over=false){ // newest picture goes on top; over: same place sideways, only its content changed
  int i=over&&newest>=0&&fr[newest].on?newest:(newest+1)%N;bool same=i==newest&&fr[i].on;Frame&f=fr[i];if(!same&&f.on){root->RemoveVisual(f.v);f.on=false;}
  IDXGISurface*sf=0;POINT o;if(!ok(f.s->BeginDraw(0,__uuidof(IDXGISurface),(void**)&sf,&o)))return false;
  ID3D11Texture2D*t=0;sf->QueryInterface(&t);D3D11_BOX b={(UINT)o.x,(UINT)o.y,0,(UINT)(o.x+W),(UINT)(o.y+Ht),1};ctx->UpdateSubresource(t,0,&b,cur,W*4,0);REL(t);REL(sf);
  if(!ok(f.s->EndDraw()))return false;f.A=TA;f.B=TB;f.on=true;if(!same){root->AddVisual(f.v,TRUE,newest>=0&&fr[newest].on?fr[newest].v:0);newest=i;}return true;}
static bool grab(){
  RECT c;GetClientRect(H,&c);if(c.right<G.right||c.bottom<G.bottom)return false;
  if(cw!=W||chh!=Ht){if(!mdc)mdc=CreateCompatibleDC(0);BITMAPINFO bi={{40,W,-Ht,1,32}};void*px=0;HBITMAP nb=CreateDIBSection(0,&bi,0,&px,0,0);if(!nb)return false;SelectObject(mdc,nb);if(bmp)DeleteObject(bmp);bmp=nb;bits=(BYTE*)px;
    cw=W;chh=Ht;for(BYTE**q:{&cur,&prv,&gc,&gp}){_aligned_free(*q);*q=(BYTE*)_aligned_malloc((size_t)(W+64)*Ht*4,16);}havePrev=false;if(!cur||!prv||!gc||!gp){cw=0;return false;}}
  HDC d=GetDC(H);BOOL r=BitBlt(mdc,0,0,W,Ht,d,G.left,G.top,SRCCOPY);ReleaseDC(H,d);GdiFlush();if(!r)return false;
  BYTE*x=prv;prv=cur;cur=x;x=gp;gp=gc;gc=x;memcpy(cur,bits,(size_t)W*Ht*4);if(headOn)scrubHead();
  for(int y=0;y<Ht;y+=3){BYTE*a=cur+(size_t)y*W*4,*o=gc+(size_t)y*W;for(int i=0;i<W;i++)o[i]=(BYTE)((a[i*4]+2*a[i*4+1]+a[i*4+2])>>2);}
  return true;}
// how many pixels the picture moved between prv and cur; mean difference per pixel, best shift
static int sk0=0,sk1=0;   // rows left out of the comparison
static double sad(int d){int a=d>0?0:-d,b=d>0?d:0,n=W-abs(d);unsigned long long t=0;int rows=0;
  for(int y=0;y<Ht;y+=3){if(y>=sk0&&y<sk1)continue;BYTE*p=gp+(size_t)y*W+a,*q=gc+(size_t)y*W+b;__m128i z=_mm_setzero_si128();int i=0;for(;i+16<=n;i+=16)z=_mm_add_epi64(z,_mm_sad_epu8(_mm_loadu_si128((__m128i*)(p+i)),_mm_loadu_si128((__m128i*)(q+i))));t+=_mm_cvtsi128_si64(z)+_mm_cvtsi128_si64(_mm_srli_si128(z,8));rows++;}
  int m=n/16*16;return m&&rows?(double)t/((double)m*rows):1e9;}
/* The wheel amount tells how far the host can have moved: 5% of the view per notch, less at the ends.
   Without that limit a repeating ruler makes a move of -30 look like one of +270. */
static bool moved(int&dx,int delta,const int*cand,int nc){
  if(!delta){dx=0;if(vPan)return true; /* the half that moved is drawn above these */ for(int i=0;i<N;i++)if(i!=newest&&fr[i].on){root->RemoveVisual(fr[i].v);fr[i].on=false;}return true;} /* vertical move: older pictures no longer match */
  if(abs(delta)<120)delta=delta<0?-120:120;                                             /* the host never scrolls less than one step */
double e0=sad(0),best=e0,score=e0;dx=0;int mx=min(W*7/10,(int)(abs(delta)/120.0*W*.05+3));
  for(int d=1;d<=mx;d++)for(int g=0;g<2;g++){int v=(g==0)==(delta>0)?d:-d;double e=sad(v),q=e*(g?1.3:1)+(g?.3:0);if(q<score){score=q;best=e;dx=v;}}
  /* Shift can move further than one ordinary step: accept larger moves only if the clips themselves were reported moving that far */
  for(int i=0;i<nc;i++)for(int v=cand[i]-1;v<=cand[i]+1;v++)if(abs(v)>mx&&abs(v)<W*7/10){double e=sad(v),q=e*1.15+.2;if(q<score){score=q;best=e;dx=v;}}
  L->dx=dx;L->err0=(LONG)(e0*1000);L->errBest=(LONG)(best*1000);return dx==0||best<e0*.85||e0<1.5;}
void smGeometry(HWND h,const RECT&r){
  if(h==H&&EqualRect(&r,&G))return;AcquireSRWLockExclusive(&lk);if(active)hide(3);if(ready)drop();if(!InterlockedExchange(&starting,1))CloseHandle(CreateThread(0,0,warm,0,0,0));H=h;G=r;W=r.right-r.left;Ht=r.bottom-r.top;havePrev=false;ReleaseSRWLockExclusive(&lk);}
bool smReady(HWND h){if(dead&&(ready||failed))revive();return !dead&&h==H&&W>100&&Ht>40;}
/* after a graphics driver reset: start over, a few times at most */
static void revive(){static DWORD at=0;static int tries=0;if(tries>=5||GetTickCount()-at<2000)return;at=GetTickCount();tries++;failed=0;
  AcquireSRWLockExclusive(&lk);if(active)hide(3);drop();REL(dc);REL(ctx);REL(dev);ready=0;dead=false;ReleaseSRWLockExclusive(&lk);CloseHandle(CreateThread(0,0,warm,0,0,0));}
void smBegin(HWND h){
  if(!smReady(h)||!ready||!IsWindow(h))return;
  AcquireSRWLockExclusive(&lk);if(!ready){ReleaseSRWLockExclusive(&lk);return;}inStep=true;if(headOn)hide(3);if(vOn&&!vPan){
    if(active&&VX){bool g=grab();if(g){for(auto&f:fr)if(f.on){root->RemoveVisual(f.v);f.on=false;}newest=-1;}if(g&&push(false))place();else hide(3);}   // these were taken at other heights: start from the real pixels, same place sideways
    vHide(12);}
  if(scene()&&!active){ // freeze the current picture on top before the host repaints underneath
    if(grab()){if(vPan)vRebase(TB);TA=1;TB=0;la=va=res=vr=0;Xf=W/2;if(pan)pan0=panFree?-(pointerX()-panX):0;if(push()){place();tgt->SetRoot(topV);if(ok(dc->Commit())){active=true;L->active=1;L->shows++;lastT=now();lg(1);}}havePrev=true;}}
  ReleaseSRWLockExclusive(&lk);}
// zoom step: find a,b with x_new = a*x_old + b. Coarse search on a reduced picture, then refine.
static BYTE*ra=0,*rc=0;static int rw=0,rh=0;
static double sadRow(const BYTE*p,const BYTE*q,int pw,int n0,int rows,int off,int minN){ // q(x) vs p(x-off)
  int x0=off>0?off:0,x1=min(n0,off+pw),n=(x1-x0)/16*16;if(n<minN)return 1e9;unsigned long long t=0;
  for(int y=0;y<rows;y++){const BYTE*a=p+(size_t)y*rw+(x0-off),*b=q+(size_t)y*n0+x0;__m128i z=_mm_setzero_si128();for(int i=0;i<n;i+=16)z=_mm_add_epi64(z,_mm_sad_epu8(_mm_loadu_si128((__m128i*)(a+i)),_mm_loadu_si128((__m128i*)(b+i))));t+=_mm_cvtsi128_si64(z)+_mm_cvtsi128_si64(_mm_srli_si128(z,8));}
  return (double)t/((double)n*rows);}
static bool search(int f,int rs,double a0,double a1,int na,double bc,int br,double&A,double&B,double&best,double ae=0,int ext=2){ // f: column step, rs: row step
  int n0=W/f,rows=0;static BYTE*cq=0,*pq=0;static int cap=0;int need=(W*3+64)*(Ht/rs+1);if(cap<need){_aligned_free(cq);_aligned_free(pq);cq=(BYTE*)_aligned_malloc(need,16);pq=(BYTE*)_aligned_malloc(need,16);cap=need;}
  static int ys[2000];for(int y=0;y<Ht;y+=rs){ys[rows]=y;for(int x=0;x<n0;x++)cq[(size_t)rows*n0+x]=gc[(size_t)y*W+x*f];rows++;}
  best=1e9;double score=1e9;for(int i=0;i<na;i++){double a=na>1?a0*pow(a1/a0,(double)i/(na-1)):a0;int pw=(int)(n0*a);rw=pw;static int mp[8000];if(pw>7990)continue;for(int x=0;x<pw;x++){int o=(int)((x+.5)/a*f);mp[x]=o<W?o:W-1;}
    for(int y=0;y<rows;y++){BYTE*d=pq+(size_t)y*pw,*o=gp+(size_t)ys[y]*W;for(int x=0;x<pw;x++)d[x]=o[mp[x]];}
    int lo,hi;if(br>=0){lo=(int)floor(bc/f)-br;hi=lo+2*br+1;}else{double q=(1-a)*n0;lo=(int)floor(min(0.0,q))-ext;hi=(int)ceil(max(0.0,q))+ext;} // anchor lies inside the view
    for(int b=lo;b<=hi;b++){double e=sadRow(pq,cq,pw,n0,rows,b,n0*2/5),q=e;if(ae>0)q*=1+.35*fabs(log(a/ae)/log(ae));if(q<score){score=q;best=e;A=a;B=b*f;}}}
  return best<1e8;}
static bool zoomed(double&a,double&b,int delta,int cx){double e0=sad(0);L->err0=(LONG)(e0*1000);if(e0<.05){a=1;b=0;return true;}
  double best;LONG64 t=now();double ae=pow(1.1111,delta/120.0);ae=min(2.3,max(.43,ae));if(fabs(ae-1)<.001)ae=1.001;
  /* the host zooms by exactly this factor around the pointer; the picture only has to confirm it */
  double pa=ae,pb=(1-ae)*cx,pe=1e9;bool known=cx>=0&&cx<W&&search(1,6,ae*.999,ae*1.001,3,pb,3,pa,pb,pe);
  if(known&&pe<e0*.6){a=pa;b=pb;best=pe;}
  else{ /* otherwise it may have met a limit (start of the timeline, smallest or largest zoom) */
    bool ok2=search(2,12,1,ae,(int)(fabs(log(ae))/.007)+2,0,-1,a,b,best,ae);double A=a,B=b;
    if(ok2&&search(1,6,A*.993,A*1.007,15,B,7,a,b,best)){A=a;B=b;search(1,3,A*.9988,A*1.0012,9,B,2,a,b,best);}
    if(known&&(!ok2||pe<=best*1.15+.3)){a=pa;b=pb;best=pe;if(e0<4)best=min(best,e0*.5);}}
  L->errBest=(LONG)(best*1000);L->za=(LONG)(a*10000);L->zb=(LONG)(b*10);L->us=(LONG)((now()-t)*1000000/freq);return best<e0*.9;}
void smEnd(HWND h,bool zoom,int delta,const int*cand,int nc,int cursorX){
  if(!smReady(h)||!active)return;
  AcquireSRWLockExclusive(&lk);
  if(active){int dx=0;double a=1,b=0;if(!zoom&&vOn&&VX){sk0=max(0,(int)(VR.top-G.top));sk1=min(Ht-24,(int)(VR.bottom-G.top));}   // that half may also have moved up or down
    bool good=grab()&&(zoom?zoomed(a,b,delta,cursorX-G.left):moved(dx,delta,cand,nc));sk0=sk1=0;if(!zoom)b=dx;
    if(!good){L->rejects++;hide(3);}
    else{double A=vA(),B=vB();TB=a*TB+b;TA*=a;la=log(A/TA);if(fabs(a-1)>.003){double x=b/(1-a);Xf=x<0?0:x>W?W:x;}
      res=A*((Xf-TB)/TA)+B-Xf;                       // same picture as before, now measured against the new target
      if(!push(!zoom&&!delta&&vPan))hide(3);else{place();dc->Commit();L->frames++;lg(1);SetEvent(wake);}}}
  ReleaseSRWLockExclusive(&lk);}

// ---- dragging the horizontal scrollbar ----
/* The host redraws in steps; the thumb is drawn here, under the pointer itself, and the pictures glide after it.
   The host's own thumb, read back after each step, tells how far it really went. */
static struct{IDCompositionVisual*v[4];IDCompositionSurface*s[4];}bv={};   // track, left handle, middle, right handle
static struct{int part,y,k0,k1;double h0,h1;int px;bool wall;double ratio,sumD,sumX,k,anch;int steps;}ba;   // part 0 thumb, 1 left handle, 2 right handle
const int BH=13,CAP=16;   // exactly the height of the scrollbar
static void barDrop(){for(int i=0;i<4;i++){REL(bv.v[i]);REL(bv.s[i]);}barOn=false;}
static bool put(IDCompositionSurface*sf,const DWORD*px,int stride,int w,int h){IDXGISurface*q=0;POINT o;if(!ok(sf->BeginDraw(0,__uuidof(IDXGISurface),(void**)&q,&o)))return false;
  ID3D11Texture2D*t=0;q->QueryInterface(&t);D3D11_BOX b={(UINT)o.x,(UINT)o.y,0,(UINT)(o.x+w),(UINT)(o.y+h),1};ctx->UpdateSubresource(t,0,&b,px,stride*4,0);REL(t);REL(q);return ok(sf->EndDraw());}
static void barPlace(){
  double d=ba.wall?0:pointerX()-ba.px,a=ba.h0,b=ba.h1;
  if(ba.part==0){d=max(min(0.0,ba.k0+5.5-a),min(max(0.0,ba.k1-5-b),d));a+=d;b+=d;}else if(ba.part==1)a=max(ba.k0+5.5,min(b-20,a+d));else b=min(ba.k1-5.0,max(a+20,b+d));
  bv.v[1]->SetOffsetX((float)(a-CAP/2));bv.v[3]->SetOffsetX((float)(b-CAP/2));
  D2D_MATRIX_3X2_F m={(float)max(0.0,(b-a-CAP)/CAP),0,0,1,(float)(a+CAP/2),(float)(ba.y-BH/2)};bv.v[2]->SetTransform(m);}
bool smBarStart(HWND h,int part,int y,int x0,int x1,int k0,int k1,int pointer,volatile LONG*e,volatile LONG*ex){
  if(!smReady(h)||!ready)return false;RECT c;GetClientRect(h,&c);int w=c.right;if(w<60||w>8000||y<BH/2||y+BH/2>c.bottom)return false;
  AcquireSRWLockExclusive(&lk);bool r=false;
  if(ready&&scene()){
    BITMAPINFO bi={{40,w,-BH,1,32}};void*p=0;HBITMAP b=CreateDIBSection(0,&bi,0,&p,0,0);HDC md=b?CreateCompatibleDC(0):0;
    if(md){HGDIOBJ o=SelectObject(md,b);HDC d=GetDC(h);BitBlt(md,0,0,w,BH,d,0,y-BH/2,SRCCOPY);ReleaseDC(h,d);GdiFlush();DWORD*px=(DWORD*)p;
      static DWORD cl[CAP*BH],cm[CAP*BH],cr[CAP*BH];auto cap=[&](DWORD*q,int x,bool one){for(int j=0;j<BH;j++)for(int i=0;i<CAP;i++){int z=one?x:x-CAP/2+i;q[j*CAP+i]=px[j*w+max(0,min(w-1,z))];}};
      cap(cl,x0,false);cap(cm,(x0+x1)/2,true);cap(cr,x1,false);
      int tc=x0-CAP/2-3>k0+4?x0-CAP/2-3:x1+CAP/2+3<k1-4?x1+CAP/2+3:-1;                // a column of the bare track
      DWORD tk[BH];for(int j=0;j<BH;j++){DWORD v=cm[j*CAP];tk[j]=tc>=0?px[j*w+tc]:smOldLook?((v>>16&255)>=44?0xFF1D1D1D:v):(v>>16&255)>=60?0xFF303030:v;}   // thumb over the whole track: no bare column to copy
      {int l=max(k0,x0-CAP/2),t=min(min(k1,w-1),x1+CAP/2);
        for(int j=0;j<BH;j++)for(int i=0;i<CAP;i++){int u=i-CAP/2,v=j-BH/2;if(u*u+v*v>45){if(u<0)cl[j*CAP+i]=tk[j];else cr[j*CAP+i]=tk[j];}}   // around the handle: bare track
        for(int j=0;j<BH;j++){for(int i=l;i<=t;i++)px[j*w+i]=tk[j];}
        struct{const DWORD*q;int st,w;}src[4]={{px,w,w},{cl,CAP,CAP},{cm,CAP,CAP},{cr,CAP,CAP}};r=true;barDrop();
        for(int i=0;i<4&&r;i++){r=ok(dc->CreateVisual(&bv.v[i]))&&ok(dc->CreateSurface(src[i].w,BH,DXGI_FORMAT_B8G8R8A8_UNORM,DXGI_ALPHA_MODE_IGNORE,&bv.s[i]))&&put(bv.s[i],src[i].q,src[i].st,src[i].w,BH);
          if(r){bv.v[i]->SetContent(bv.s[i]);bv.v[i]->SetBorderMode(DCOMPOSITION_BORDER_MODE_HARD);bv.v[i]->SetBitmapInterpolationMode(DCOMPOSITION_BITMAP_INTERPOLATION_MODE_LINEAR);if(i!=2)bv.v[i]->SetOffsetY((float)(y-BH/2));}}
        if(r){IDCompositionVisual*z=root;for(int i:{0,2,1,3}){topV->AddVisual(bv.v[i],TRUE,z);z=bv.v[i];}}else barDrop();}
      SelectObject(md,o);DeleteDC(md);}
    if(b)DeleteObject(b);
    pEmu=e;pEmuX=ex;ba={part,y,k0,k1,(double)x0,(double)x1,pointer,false,0,0,0,0,-1e9,0};
    if(r){barOn=true;stiff=42;barPlace();tgt->SetRoot(topV);ok(dc->Commit());lastT=now();}}
  ReleaseSRWLockExclusive(&lk);if(r)SetEvent(wake);return r;}
static void barOff(){for(int i=0;i<4;i++)if(bv.v[i])topV->RemoveVisual(bv.v[i]);barDrop();if(!active&&!vOn&&!vbOn&&!headOn)tgt->SetRoot(0);dc->Commit();stiff=26;}
void smBarEnd(){AcquireSRWLockExclusive(&lk);if(barOn)barOff();stiff=26;ReleaseSRWLockExclusive(&lk);}
static bool barShift(double hx,int&dx,bool&far_){ // how far the timeline moved while the host's thumb moved hx pixels
  double e0=sad(0);dx=0;far_=false;if(hx==0&&e0<1.5)return true;
  double pred=-ba.ratio*hx;int lim=W*7/10;
  if(ba.ratio>0&&fabs(pred)>lim){dx=(int)floor(pred+.5);far_=true;return true;}        // too far to compare: trust the measured proportion
  double best=1e9;auto t=[&](int v){double e=abs(v)<=lim?sad(v):1e9;if(e<best){best=e;dx=v;}};
  if(ba.ratio>0){int c=(int)floor(pred+.5),r=4+(int)(ba.ratio*.6);for(int i=0;i<=r;i++){t(c-i);t(c+i);}   /* nearest to the expected place first: empty areas match everywhere */
    if(best<e0*.55||best<.8)goto good;}
  if(!(ba.ratio>0)&&e0<1.5&&fabs(hx)*100>lim){dx=hx>0?-W:W;far_=true;return true;}   /* little to compare and maybe too far: learn from a smaller step */
  {double score=1e9;best=1e9;for(int i=0;i<=lim;i++)for(int g=0;g<2;g++){int v=(g==0)==(hx>0)?-i:i;double e=sad(v),q=e*(g?1.25:1);if(q<score){score=q;best=e;dx=v;}}
  if(!(best<e0*.6||e0<1.5)){if(hx==0)return false;dx=ba.ratio>0?(int)floor(pred+.5):hx>0?-W:W;far_=true;return true;}   /* no match: further than can be compared */}
good:
  L->dx=dx;L->err0=(LONG)(e0*1000);L->errBest=(LONG)(best*1000);
  if(++ba.steps>1&&hx!=0&&dx){ba.sumD+=-dx;ba.sumX+=hx;if(fabs(ba.sumX)>=1&&ba.sumD/ba.sumX>.2)ba.ratio=ba.sumD/ba.sumX;}   // the first step also carries a rounding jump
  return true;}
static bool barZoom(double dD,double&a,double&b){ // the host zooms exponentially with the length of the thumb, around a fixed point
  double e0=sad(0);a=1;b=0;if(e0<.05||(dD==0&&e0<1.5))return true;double best=1e9;
  if(ba.k>0&&ba.anch>-1e8&&dD!=0){double ae=exp(-ba.k*dD);if(ae<.4||ae>2.4)return false;if(search(1,6,ae*.985,ae*1.015,13,(1-ae)*ba.anch,(int)(4+fabs(1-ae)*20),a,b,best)&&best<e0*.6)goto good;}
  {double r=min(.85,.004+fabs(dD)*.022);double g=dD<0?1:-1;if(dD==0)return false;double A,B;
  if(!search(2,12,exp(g*.002),exp(g*r),(int)(r/.007)+2,0,-1,A,B,best,0,20))return false;
  if(!search(1,6,A*.993,A*1.007,15,B,7,a,b,best))return false;A=a;B=b;search(1,3,A*.9988,A*1.0012,9,B,2,a,b,best);if(best>=e0*.8)return false;}
good:
  L->err0=(LONG)(e0*1000);L->errBest=(LONG)(best*1000);L->za=(LONG)(a*10000);L->zb=(LONG)(b*10);
  if(++ba.steps>1&&fabs(dD)>=1&&fabs(a-1)>.004){double k=-log(a)/dD;if(k>0){ba.k=ba.k>0?ba.k+(k-ba.k)*min(1.0,fabs(dD)/10):k;double q=b/(1-a);if(fabs(a-1)>.012)ba.anch=q;}}
  return true;}
static void snap(){lg(4);for(auto&f:fr)if(f.on){root->RemoveVisual(f.v);f.on=false;}newest=-1;TA=1;TB=0;la=va=res=vr=0;Xf=W/2;} // nothing in common with the last picture: show the new one as it is
void smBarStep(HWND h,int pointer,int x0,int x1){ // after the host painted: its thumb is at x0..x1
  if(!smReady(h))return;
  /* compare the pictures before taking the lock, so the motion on screen never waits for it (inStep keeps the scene alive) */
  int dx=0;double a=1,b=0;bool far_=false,good=active&&grab();double m0=x0-ba.h0,m1=x1-ba.h1;
  if(good&&ba.part&&!barZoom(m1-m0,a,b)){double k=ba.k;good=fabs(m1-m0)<=3&&(ba.ratio=0,barShift(-(m1-m0),dx,far_))&&!far_;ba.k=k;ba.ratio=0;a=1;if(good&&(abs(dx)>W/10||sad(dx)>=sad(0)*.6)){dx=0;good=sad(0)<1.5;}b=dx;}
  else if(good&&!ba.part){good=barShift(m0,dx,far_);b=dx;}
  AcquireSRWLockExclusive(&lk);
  double want=pointer-ba.px,got=ba.part==2?m1:m0;ba.wall=fabs(want-got)>1.5;ba.h0=x0;ba.h1=x1;ba.px=pointer;
  if(active){
    if(!good){L->rejects++;if(cw==W){snap();if(!push())hide(3);else{place();dc->Commit();}}else hide(3);}
    else{
      /* further than one view: the pictures in between were never drawn, so let the new one follow right behind the last
         instead of jumping. While one is still entirely outside the view, the next may take its place. */
      if(!ba.part&&(far_||abs(dx)>=W||fabs(res-dx)>W*1.7)){if(b*res>0)b=(b<0?-1:1)*(fabs(res)+W);   /* turned around: come in from the other side */
        else{double cap=W*1.7,room=b<0?cap-res:cap+res;b=(b<0?-1:1)*max(0.0,min(min(fabs(b),(double)W),room));}}
      double A=vA(),B=vB();TB=a*TB+b;TA*=a;la=log(A/TA);if(fabs(a-1)>.003){double x=b/(1-a);Xf=x<0?0:x>W?W:x;}res=A*((Xf-TB)/TA)+B-Xf;
      if(fabs(res)>W*2.2||fabs(la)>1.2)snap();                                      // hopelessly behind: catch up
      if(!push())hide(3);else{place();dc->Commit();L->frames++;lg(1);}}}
  ReleaseSRWLockExclusive(&lk);SetEvent(wake);}
#include "vert.inl"
#include "head.inl"
void smStepDone(){if(!inStep)return;AcquireSRWLockExclusive(&lk);inStep=false;ReleaseSRWLockExclusive(&lk);if(wake)SetEvent(wake);}
void smCancel(){if((!active&&!vOn)||pan)return;AcquireSRWLockExclusive(&lk);if(active){L->cancels++;hide(3);}if(vOn){L->cancels++;vHide(12);}ReleaseSRWLockExclusive(&lk);}
void smRelease(){smHeadEnd(true);smBarEnd();vsBarEnd();AcquireSRWLockExclusive(&lk);if(active)hide(3);if(vOn)vHide(12);if(ready){drop();dc->Commit();}H=0;ReleaseSRWLockExclusive(&lk);}
bool smPanStart(HWND h,int x,volatile LONG*e,volatile LONG*ex){
  if(!smReady(h)||!ready)return false;smBegin(h);smStepDone();AcquireSRWLockExclusive(&lk);bool r=active;if(r){pEmu=e;pEmuX=ex;panX=x;panFree=false;pan0=TB;la=va=0;pan=true;SetEvent(wake);}ReleaseSRWLockExclusive(&lk);return r;}
double smPanLag(int x){AcquireSRWLockShared(&lk);double r=pan0+(panFree?x-panX:0)-TB;ReleaseSRWLockShared(&lk);return r;}
void smPanWall(int x){AcquireSRWLockExclusive(&lk);pan0=floor(vB()+.5)-(panFree?x-panX:0);ReleaseSRWLockExclusive(&lk);}
void smPanFree(bool on,int x){AcquireSRWLockExclusive(&lk);if(on&&!panFree){pan0=floor(vB()+.5);panX=x;panFree=true;panRate=abs(pointerX()-x)>5?40:140;}   /* whole pixels keep text sharp under a resting hand */else if(!on&&panFree){pan0=TB;panFree=false;}ReleaseSRWLockExclusive(&lk);}   // open: follow the pointer from x on; closed: settle on the host's own place
void smPanEnd(){AcquireSRWLockExclusive(&lk);if(pan){pan=false;vr=0;}ReleaseSRWLockExclusive(&lk);SetEvent(wake);}
static DWORD WINAPI anim(void*){

  for(;;){WaitForSingleObject(wake,INFINITE);{HWND h=H;if(h)pickMonitor(h);}
    for(;;){nextRefresh();AcquireSRWLockExclusive(&lk);if(!active&&!barOn&&!vOn&&!vbOn){ReleaseSRWLockExclusive(&lk);break;}
      LONG64 t=now();double dt=(double)(t-lastT)/freq;lastT=t;if(dt>.05)dt=.05;
      if(barOn){static LONG64 up=0;   /* released where the host never hears of it (alt-tab): freeze, then remove */
        if((pEmu&&*pEmu)||GetAsyncKeyState(GetSystemMetrics(SM_SWAPBUTTON)?VK_RBUTTON:VK_LBUTTON)<0){up=0;barPlace();}else if(!up)up=t;else if(t-up>freq/2&&!inStep){up=0;barOff();}}
      if(vbOn){static LONG64 up=0;if((pEmu&&*pEmu)||GetAsyncKeyState(GetSystemMetrics(SM_SWAPBUTTON)?VK_RBUTTON:VK_LBUTTON)<0){up=0;vbPlace();}else if(!up)up=t;else if(t-up>freq/2&&!inStep){up=0;vbOff();}}
      vTick(dt);
      if(!active&&!barOn&&!vOn&&!vbOn){ReleaseSRWLockExclusive(&lk);break;}
      if(!active){if(!ok(dc->Commit()))drop();lg(0);ReleaseSRWLockExclusive(&lk);continue;}
      const double w=stiff;         /* stiffness of the critically damped motion */
      double e=exp(-w*dt),k=vr+w*res,q=va+w*la;if(pan){double w=pan0+(panFree?pointerX()-panX:0),lo=TB,hi=TB;for(auto&f:fr)if(f.on){lo=min(lo,f.B);hi=max(hi,f.B);}w=max(lo,min(hi,w));   // never past what has been drawn: the timeline simply stops at its start
      res+=(w-TB-res)*(1-exp(-(panFree?panRate:30)*dt));vr=0;panRate=min(140.0,panRate+dt*900);}else if(headOn&&!hd.end){double q=hd.v*dt*(fabs(res)>W*1.1?2:min(1.0,max(.12,fabs(res)/max(24.0,hd.v*.12))));res=fabs(res)<=q?0:res-(res>0?q:-q);vr=0;}   /* a steady scroll with the playhead at the edge */
      else{res=(res+k*dt)*e;vr=(vr-w*k*dt)*e;}la=(la+q*dt)*e;va=(va-w*q*dt)*e;
      if(headOn){static LONG64 up=0;   /* released where the host never hears of it: take it all away */
        if(hd.end||(pEmu&&*pEmu)||GetAsyncKeyState(GetSystemMetrics(SM_SWAPBUTTON)?VK_RBUTTON:VK_LBUTTON)<0)up=0;else if(!up)up=t;else if(t-up>freq/2&&!inStep){up=0;hOff();ReleaseSRWLockExclusive(&lk);continue;}
        hPlace(dt);if(hd.end&&!inStep&&fabs(res)<.35&&fabs(vr)<25&&fabs(la)*W<.35&&fabs(va)*W<25&&fabs(hd.off)<.4){hOff();ReleaseSRWLockExclusive(&lk);continue;}}
      if(!headOn&&!pan&&!inStep&&fabs(res)<.35&&fabs(vr)<25&&fabs(la)*W<.35&&fabs(va)*W<25){hide(2);ReleaseSRWLockExclusive(&lk);continue;}
      place();if(vOn&&VX)vPlace();if(!ok(dc->Commit()))hide(3);lg(0);ReleaseSRWLockExclusive(&lk);}}}
