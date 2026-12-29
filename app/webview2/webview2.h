#pragma once
// The few WebView2 interfaces this program uses, in the order of the official WebView2.h. A skipped method is only a placeholder (_n).
#include <windows.h>
#include <unknwn.h>
#define SKIP(n) virtual HRESULT STDMETHODCALLTYPE _##n()=0;
#define M(name,...) virtual HRESULT STDMETHODCALLTYPE name(__VA_ARGS__)=0;
struct __declspec(uuid("0f99a40c-e962-4207-9e92-e3d542eff849")) IWebMessageArgs:IUnknown{M(Source,LPWSTR*)M(AsJson,LPWSTR*)M(AsString,LPWSTR*)};
struct __declspec(uuid("5b495469-e119-438a-9b18-7604f25f2e49")) INavigationArgs:IUnknown{SKIP(1)SKIP(2)SKIP(3)SKIP(4)SKIP(5)M(PutCancel,BOOL)};
struct __declspec(uuid("e562e4f0-d7fa-43ac-8d71-c05150499f00")) IWebSettings:IUnknown{SKIP(1)SKIP(2)SKIP(3)SKIP(4)SKIP(5)M(PutScriptDialogs,BOOL)SKIP(7)M(PutStatusBar,BOOL)SKIP(9)M(PutDevTools,BOOL)SKIP(11)M(PutContextMenus,BOOL)SKIP(13)M(PutHostObjects,BOOL)SKIP(15)M(PutZoomControl,BOOL)};
struct __declspec(uuid("76eceacb-0462-4d94-ac83-423a6793775e")) IWebView:IUnknown{
  M(GetSettings,IWebSettings**)SKIP(2)M(Navigate,LPCWSTR)M(NavigateToString,LPCWSTR)M(AddNavigationStarting,IUnknown*,LONG64*)SKIP(6)
  SKIP(7)SKIP(8)SKIP(9)SKIP(10)SKIP(11)SKIP(12)SKIP(13)SKIP(14)SKIP(15)SKIP(16)SKIP(17)SKIP(18)SKIP(19)SKIP(20)SKIP(21)SKIP(22)   // ContentLoading ... PermissionRequested
  M(AddProcessFailed,IUnknown*,LONG64*)SKIP(24)
  SKIP(25)SKIP(26)M(ExecuteScript,LPCWSTR,IUnknown*)M(CapturePreview,int,IUnknown*,IUnknown*)SKIP(29)
  M(PostJson,LPCWSTR)SKIP(31)M(AddMessage,IUnknown*,LONG64*)};
struct __declspec(uuid("4d00c0d1-9434-4eb6-8078-8697a560334f")) IWebController:IUnknown{
  SKIP(1)M(PutVisible,BOOL)SKIP(3)M(PutBounds,RECT)SKIP(5)M(PutZoom,double)SKIP(7)SKIP(8)M(PutBoundsAndZoom,RECT,double)M(MoveFocus,int)
  SKIP(11)SKIP(12)SKIP(13)SKIP(14)SKIP(15)SKIP(16)SKIP(17)SKIP(18)SKIP(19)SKIP(20)M(ParentMoved)M(Close)M(GetWebView,IWebView**)};
struct WebColor{BYTE a,r,g,b;};
struct __declspec(uuid("c979903e-d4ca-4228-92eb-47ee3fa96eab")) IWebController2:IWebController{M(Background,WebColor*)M(PutBackground,WebColor)};
struct __declspec(uuid("b96d755e-0319-4e92-a296-23436f46a1fc")) IWebEnvironment:IUnknown{M(CreateController,HWND,IUnknown*)};
struct __declspec(uuid("4e8a3389-c9d8-4bd2-b6b5-124fee6cc14d")) IEnvironmentDone:IUnknown{M(Invoke,HRESULT,IWebEnvironment*)};
struct __declspec(uuid("6c4819f3-c9b7-4260-8127-c9f5bde7f68c")) IControllerDone:IUnknown{M(Invoke,HRESULT,IWebController*)};
struct __declspec(uuid("57213f19-00e6-49fa-8e07-898ea01ecbd2")) IMessageHandler:IUnknown{M(Invoke,IWebView*,IWebMessageArgs*)};
struct __declspec(uuid("9adbe429-f36d-432b-9ddc-f8881fbd76e3")) INavigationHandler:IUnknown{M(Invoke,IWebView*,INavigationArgs*)};
struct __declspec(uuid("8155a9a4-1474-4a86-8cae-151b0fa6b8ca")) IFailedArgs:IUnknown{M(Kind,int*)};
struct __declspec(uuid("79e0aea4-990b-42d9-aa1d-0fcc2e5bc7f1")) IFailedHandler:IUnknown{M(Invoke,IWebView*,IFailedArgs*)};
#undef M
#undef SKIP
/* a callback object around one plain function */
template<class I,class A,class B>struct Callback:I{
  LONG n=1;HRESULT(*f)(A,B);Callback(HRESULT(*g)(A,B)):f(g){}
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void**o)override{if(id==__uuidof(I)||id==__uuidof(IUnknown)){*o=this;AddRef();return S_OK;}*o=0;return E_NOINTERFACE;}
  ULONG STDMETHODCALLTYPE AddRef()override{return InterlockedIncrement(&n);}
  ULONG STDMETHODCALLTYPE Release()override{ULONG r=InterlockedDecrement(&n);if(!r)delete this;return r;}
  HRESULT STDMETHODCALLTYPE Invoke(A a,B b)override{return f(a,b);}};
typedef HRESULT(STDAPICALLTYPE*CreateEnvironment)(LPCWSTR browser,LPCWSTR data,IUnknown*options,IEnvironmentDone*);
