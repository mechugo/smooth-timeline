#pragma once
// The round corners of the window. Windows 11 makes them by itself, with its shadow. In Windows 10 the page draws them over a window
// that is transparent there, and the shadow is a second window right behind, which never takes a click.
#include <windows.h>
#include <dwmapi.h>
#include <math.h>
#include <vector>
static bool rounded,through;static HWND dusk;static int duskW,duskH;static UINT duskDpi;
/* only Windows 11 knows this attribute (33: corners, 2: round) */
static bool askRound(HWND h){int v=2;return SUCCEEDED(DwmSetWindowAttribute(h,33,&v,sizeof v));}
/* the shadow of a round rectangle: soft, and a little lower than the window. Nothing is drawn under the window itself */
static void paintShade(int w,int h,UINT dpi){
  double s=dpi/96.0;int m=(int)(48*s+.5),W=w+2*m,H=h+2*m;double r=14*s,blur=44*s,drop=12*s;
  BITMAPINFO b={};b.bmiHeader.biSize=sizeof b.bmiHeader;b.bmiHeader.biWidth=W;b.bmiHeader.biHeight=-H;b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;void*bits=0;
  HDC d=CreateCompatibleDC(0);HBITMAP p=CreateDIBSection(d,&b,DIB_RGB_COLORS,&bits,0,0);if(!p||!bits){if(p)DeleteObject(p);DeleteDC(d);return;}
  auto away=[&](double x,double y,double oy){double qx=fabs(x-W/2.0)-(w/2.0-r),qy=fabs(y-H/2.0-oy)-(h/2.0-r),ax=qx>0?qx:0,ay=qy>0?qy:0;return sqrt(ax*ax+ay*ay)+(qx>qy?(qx<0?qx:0):(qy<0?qy:0))-r;};   // distance to the edge, below 0 inside
  DWORD*o=(DWORD*)bits;for(int y=0;y<H;y++)for(int x=0;x<W;x++){double in=away(x+.5,y+.5,0);if(in<-1.5){if(y>m+r&&y<H-m-r&&x<W/2)x=W-x-1;continue;}
    double k=1-(away(x+.5,y+.5,drop)+8*s)/blur;k=k<0?0:k>1?1:k;double a=.42*k*k*k,cover=in+.5;cover=cover<0?0:cover>1?1:cover;o[y*W+x]=(DWORD)(a*cover*255+.5)<<24;}
  HGDIOBJ was=SelectObject(d,p);SIZE z={W,H};POINT at={0,0};BLENDFUNCTION f={AC_SRC_OVER,0,255,AC_SRC_ALPHA};UpdateLayeredWindow(dusk,0,0,&z,d,&at,0,&f,ULW_ALPHA);SelectObject(d,was);DeleteObject(p);DeleteDC(d);}
/* keeps the shadow with the window: called every time that it moves, shows, hides or changes its place among the others */
static void shade(HWND h){
  if(!through||!dusk)return;DWORD away=0;DwmGetWindowAttribute(h,DWMWA_CLOAKED,&away,sizeof away);if(away||!IsWindowVisible(h)||IsIconic(h)){ShowWindow(dusk,SW_HIDE);return;}
  RECT r;GetWindowRect(h,&r);UINT dpi=GetDpiForWindow(h);int w=r.right-r.left,t=r.bottom-r.top,m=(int)(48*dpi/96.0+.5);if(w!=duskW||t!=duskH||dpi!=duskDpi){duskW=w;duskH=t;duskDpi=dpi;paintShade(w,t,dpi);}
  SetWindowPos(dusk,h,r.left-m,r.top-m,0,0,SWP_NOSIZE|SWP_NOACTIVATE|SWP_SHOWWINDOW);}
/* another virtual desktop: Windows hides the window without telling it */
static HWINEVENTHOOK cloak;static HWND lit;static void CALLBACK cloaked(HWINEVENTHOOK,DWORD,HWND h,LONG o,LONG,DWORD,DWORD){if(h==lit&&o==OBJID_WINDOW)shade(h);}
static void shadeOff(){if(cloak)UnhookWinEvent(cloak);cloak=0;if(dusk)DestroyWindow(dusk);dusk=0;}
/* from here on, what the page leaves empty is transparent. Black without alpha is what Windows takes for "nothing there" */
static void seeThrough(HWND h){
  if(through)return;through=true;MARGINS g={0,0,0,0};DwmExtendFrameIntoClientArea(h,&g);
  HRGN none=CreateRectRgn(0,0,-1,-1);DWM_BLURBEHIND b={DWM_BB_ENABLE|DWM_BB_BLURREGION,TRUE,none,FALSE};DwmEnableBlurBehindWindow(h,&b);DeleteObject(none);
  HBRUSH old=(HBRUSH)SetClassLongPtrW(h,GCLP_HBRBACKGROUND,(LONG_PTR)GetStockObject(BLACK_BRUSH));if(old)DeleteObject(old);InvalidateRect(h,0,TRUE);
  WNDCLASSW c={};c.lpfnWndProc=DefWindowProcW;c.hInstance=GetModuleHandleW(0);c.lpszClassName=L"TimelineTweaksShadow";RegisterClassW(&c);
  dusk=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,c.lpszClassName,L"",WS_POPUP,0,0,0,0,0,0,c.hInstance,0);
  lit=h;cloak=SetWinEventHook(EVENT_OBJECT_CLOAKED,EVENT_OBJECT_UNCLOAKED,0,cloaked,GetCurrentProcessId(),0,WINEVENT_OUTOFCONTEXT);shade(h);}
