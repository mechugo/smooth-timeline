// The pointer over the upper half of the ruler: two brackets around a fine line, white with a dark edge. Hot spot in the middle.
static HCURSOR makeInOut(){
  const int S0=32;static BYTE m[S0][S0];memset(m,0,sizeof m);auto box=[&](int x0,int y0,int x1,int y1){for(int y=y0;y<=y1;y++)for(int x=x0;x<=x1;x++)m[y][x]=1;};
  box(6,7,7,24);box(6,7,10,8);box(6,23,10,24);          // [
  box(24,7,25,24);box(21,7,25,8);box(21,23,25,24);      // ]
  box(15,10,16,21);                                     // the point being marked
  BITMAPV5HEADER h={};h.bV5Size=sizeof h;h.bV5Width=S0;h.bV5Height=-S0;h.bV5Planes=1;h.bV5BitCount=32;h.bV5Compression=BI_BITFIELDS;h.bV5RedMask=0xff0000;h.bV5GreenMask=0xff00;h.bV5BlueMask=0xff;h.bV5AlphaMask=0xff000000;
  void*p=0;HDC d=GetDC(0);HBITMAP c=CreateDIBSection(d,(BITMAPINFO*)&h,DIB_RGB_COLORS,&p,0,0);ReleaseDC(0,d);if(!c)return 0;DWORD*px=(DWORD*)p;
  for(int y=0;y<S0;y++)for(int x=0;x<S0;x++){bool near_=false;for(int j=-1;j<=1;j++)for(int i=-1;i<=1;i++){int a=x+i,b=y+j;if(a>=0&&b>=0&&a<S0&&b<S0&&m[b][a])near_=true;}px[y*S0+x]=m[y][x]?0xffffffff:near_?0xff101010:0;}
  HBITMAP k=CreateBitmap(S0,S0,1,1,0);ICONINFO i={FALSE,15,15,k,c};HCURSOR r=CreateIconIndirect(&i);DeleteObject(k);DeleteObject(c);return r;}
