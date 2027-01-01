// present_pause.cpp - same-process DXGI flip-sequential history after an idle window loses ownership.
// Built from the present_twin and present_scroll guest probes. No files, settings or other windows are read.
// Run with -warp for software, -short for a pause below one second or -control to omit B's presents.
// -other changes B's width. -dual uses a second D3D11 device. -bgra, -left and -three vary A.
// Do not cover either window or capture the screen. No GetPixel calls until the last frame has settled.
#include <windows.h>
#include <d3d11_1.h>
#include <dxgi1_3.h>
#include <cstdio>
#include <cstring>

namespace {
template<class T> struct Ptr {
    T* p = nullptr;
    ~Ptr() { if (p) p->Release(); }
    T* operator->() const { return p; }
};
constexpr int width=320, height=240;
constexpr DWORD style=WS_OVERLAPPEDWINDOW | WS_VISIBLE;
struct Window {
    HWND h = nullptr;
    ~Window() { if(h && IsWindow(h))DestroyWindow(h); }
    bool make(int x,int y,int w,const wchar_t* title) {
        RECT box{0,0,w,height};
        AdjustWindowRect(&box,style,FALSE);
        h=CreateWindowW(L"PdPauseProbe",title,style,x,y,box.right-box.left,box.bottom-box.top,
                        nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
        return h!=nullptr;
    }
    bool size(int w) const {
        RECT client{};
        return GetClientRect(h,&client) && client.right==w && client.bottom==height;
    }
    COLORREF color() const {
        HDC dc=GetDC(h);
        COLORREF c=dc?GetPixel(dc,width/2,height/2):CLR_INVALID;
        if(dc)ReleaseDC(h,dc);
        return c;
    }
};
LARGE_INTEGER frequency;
LONGLONG counter() { LARGE_INTEGER t{};QueryPerformanceCounter(&t);return t.QuadPart; }
double ms(LONGLONG start,LONGLONG end){return 1000.0*(end-start)/frequency.QuadPart;}
bool pump(DWORD delay) {
    if(!delay)return true;
    LONGLONG start=counter();
    do {
        MSG m;
        while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){
            if(m.message==WM_QUIT||(m.message==WM_KEYDOWN&&m.wParam==VK_ESCAPE))return false;
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        Sleep(5);
    } while(ms(start,counter())<delay);
    return true;
}
#define DX(expr) do { HRESULT hr=(expr); if(FAILED(hr)){printf("D3D error line %d %08lx\n",__LINE__,hr);return false;} }while(0)
struct Device {
    Ptr<ID3D11Device> d;
    Ptr<ID3D11DeviceContext> ctx;
    Ptr<ID3D11DeviceContext1> ctx1;
    Ptr<IDXGIFactory2> factory;
    bool init(bool warp) {
        Ptr<IDXGIDevice> dx;
        Ptr<IDXGIAdapter> adapter;
        DX(D3D11CreateDevice(nullptr,warp?D3D_DRIVER_TYPE_WARP:D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,
                             D3D11_SDK_VERSION,&d.p,nullptr,&ctx.p));
        DX(ctx->QueryInterface(IID_PPV_ARGS(&ctx1.p)));
        DX(d->QueryInterface(IID_PPV_ARGS(&dx.p)));
        DX(dx->GetAdapter(&adapter.p));
        DX(adapter->GetParent(IID_PPV_ARGS(&factory.p)));
        return true;
    }
};
struct Chain {
    Device* dev=nullptr;
    Ptr<IDXGISwapChain1> chain;
    Ptr<ID3D11Texture2D> back;
    Ptr<ID3D11RenderTargetView> target;
    bool init(Device& source,HWND window,int w,DXGI_FORMAT fmt,int buffers) {
        dev=&source;
        DXGI_SWAP_CHAIN_DESC1 desc{};
        desc.Width=w;desc.Height=height;desc.Format=fmt;
        desc.BufferCount=buffers;desc.SampleDesc.Count=1;desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        desc.Scaling=DXGI_SCALING_STRETCH;desc.AlphaMode=DXGI_ALPHA_MODE_IGNORE;
        DX(dev->factory->CreateSwapChainForHwnd(dev->d.p,window,&desc,nullptr,nullptr,&chain.p));
        DX(chain->GetBuffer(0,IID_PPV_ARGS(&back.p)));
        DX(dev->d->CreateRenderTargetView(back.p,nullptr,&target.p));
        return true;
    }
    void paint(COLORREF c,const RECT& area) {
        float rgba[4]={GetRValue(c)/255.f,GetGValue(c)/255.f,GetBValue(c)/255.f,1};
        dev->ctx1->ClearView(target.p,rgba,&area,1);
    }
    bool show(COLORREF c) {
        float rgb[4]={GetRValue(c)/255.f,GetGValue(c)/255.f,GetBValue(c)/255.f,1};
        dev->ctx->ClearRenderTargetView(target.p,rgb);
        DX(chain->Present(0,0));
        return true;
    }
};
unsigned rgb(COLORREF c){
    if(c==CLR_INVALID)return 0xFFFFFFFFu;
    return (unsigned(GetRValue(c))<<16)|(unsigned(GetGValue(c))<<8)|GetBValue(c);
}
constexpr COLORREF red=RGB(255,0,0), blue=RGB(0,0,255), green=RGB(0,255,0), yellow=RGB(255,255,0),
                   cyan=RGB(0,255,255), white=RGB(255,255,255), magenta=RGB(255,0,255);
RECT mirror(RECT b,bool left){ return left? RECT{320-b.right,b.top,320-b.left,b.bottom}:b; }
bool at(RECT b,int x,int y){ return b.left<=x && x<b.right && b.top<=y && y<b.bottom; }
constexpr RECT bars[]={{16,56,30,184},{94,56,116,184},{201,56,228,184}};
constexpr COLORREF ink[]={yellow,green,cyan};
constexpr RECT exposed={0,40,40,200}, overlay={132,88,149,116};
COLORREF expected(int x,int y,bool scroll) {
    if(at(exposed,x,y))return blue;
    if(at(overlay,x,y))return white;
    if(scroll && y>=40 && y<200)x-=40;
    for(int i=0;i<3;++i)if(at(bars[i],x,y))return ink[i];
    return red;
}
bool pattern(Chain& a,bool left){
    const float rgb[4]={1,0,0,1};
    a.dev->ctx->ClearRenderTargetView(a.target.p,rgb);
    for(int i=0;i<3;++i)a.paint(ink[i],mirror(bars[i],left));
    DX(a.chain->Present(0,0));
    return true;
}
bool scroll(Chain& a,bool left){
    RECT dirty[]={mirror(exposed,left),mirror(overlay,left)};
    RECT move=mirror({40,40,320,200},left);
    POINT offset={left?-40:40,0};
    DXGI_PRESENT_PARAMETERS pp{2,dirty,&move,&offset};
    a.paint(blue,dirty[0]);
    a.paint(white,dirty[1]);
    DX(a.chain->Present1(0,0,&pp));
    return true;
}
struct Options {
    bool warp=false,other=false,dual=false,bgra=false,left=false,three=false,control=false,brief=false;
};
int run(const Options& p) {
    const bool warp=p.warp, other=p.other, dual=p.dual;
    const DXGI_FORMAT format=p.bgra?DXGI_FORMAT_B8G8R8A8_UNORM:DXGI_FORMAT_R8G8B8A8_UNORM;
    const int buffers=p.three?3:2;
    int widthB=other?width+32:width;
    Window a,b;
    RECT work{},outer{0,0,widthB,height};
    if(!SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0))work={0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN)};
    AdjustWindowRect(&outer,style,FALSE);
    const int spanX=outer.right-outer.left,spanY=outer.bottom-outer.top;
    const bool horizontal=work.right-work.left>=spanX*2+48;
    const int px=work.left+12,py=work.top+12;
    if(!a.make(px,py,width,L"A - Pause and scroll") || !b.make(px+(horizontal?spanX+20:0),py+(horizontal?0:spanY+20),widthB,L"B - Owner switch") ||
       !pump(90))return 2;
    RECT ra{},rb{},overlap{};
    if(!GetWindowRect(a.h,&ra)||!GetWindowRect(b.h,&rb)||!a.size(width)||!b.size(widthB)||
       IntersectRect(&overlap,&ra,&rb)||ra.left<work.left||rb.left<work.left||ra.right>work.right||
       rb.right>work.right||ra.top<work.top||rb.top<work.top||ra.bottom>work.bottom||rb.bottom>work.bottom){
        puts("Need two unobscured windows inside the work area");return 2;
    }
    Device primary,secondary;
    Chain ca,cb;
    if(!primary.init(warp) || (dual && !secondary.init(warp)) || !ca.init(primary,a.h,width,format,buffers) ||
       !cb.init(dual?secondary:primary,b.h,widthB,format,buffers))return 2;
    printf("present_pause %s %s %s buffers=%d dx=%d A=%dx%d B=%dx%d %s\n",warp?"WARP":"HARDWARE",
           dual?"dual":"shared",p.bgra?"BGRA":"RGBA",buffers,p.left?-40:40,width,height,widthB,height,
           p.control?"no-B":p.brief?"short":"owner-switch");
    // Let any previous application's owner timeout and external screen-read guard expire.
    if(!pump(2150))return 3;
    if(!ca.show(blue)||!pump(60)||!ca.show(green)||!pump(60)||!pattern(ca,p.left))return 2;
    const auto pause=counter();
    if(!pump(p.brief?175:1300))return 3;
    const auto startB=counter();
    // B's first ordinary present requests the Android swap. The second uses it, if available.
    if(!p.control && !cb.show(cyan))return 2;
    if(!pump(55))return 3;
    if(!p.control && !cb.show(magenta))return 2;
    if(!pump(245))return 3;
    const auto resume=counter();
    printf("delay %.1f ms, B interval %.1f ms\n",ms(pause,startB),ms(startB,resume));
    if(!IsWindow(a.h)||!IsWindow(b.h)||!a.size(width)||!b.size(widthB))return 3;
    if(!scroll(ca,p.left))return 2;
    if(!pump(300)||!IsWindow(a.h)||!IsWindow(b.h))return 3;
    // A deliberately has pixels which change only because of the scroll. Dirty and static
    // pixels alone would still pass if the restore had been silently dropped.
    const POINT probes[]={{20,70},{60,70},{100,70},{140,70},{140,100},{180,70},{180,100},
                          {210,70},{250,70},{290,70},{290,212},{4,38},{318,202}};
    const int count=int(sizeof probes / sizeof probes[0]);
    int good=0,moved=0,retained=0;
    HDC dc=GetDC(a.h);
    if(!dc)return 2;
    for(const POINT& q:probes) {
        const int x=p.left?width-1-q.x:q.x;
        const COLORREF want=expected(q.x,q.y,true),unchanged=expected(q.x,q.y,false);
        const COLORREF got=GetPixel(dc,x,q.y);
        if(want!=unchanged){
            ++moved;
            if(got==unchanged)++retained;
        }
        if(want==got) ++good;
        else printf(" A (%d,%ld) got=%06x expected=%06x unscrolled=%06x\n",x,q.y,rgb(got),rgb(want),rgb(unchanged));
    }
    ReleaseDC(a.h,dc);
    const COLORREF actual=p.control?magenta:b.color();
    const bool pass=good==count && actual==magenta;
    printf("A %d/%d stale=%d/%d B ",good,count,retained,moved);
    if(p.control)printf("omitted");
    else printf("%06x/%06x",rgb(actual),rgb(magenta));
    printf(" present_pause %s\n",pass?"PASS":"FAIL");
    return pass?0:1;
}
}
int main(int argc,char** argv) {
    SetProcessDPIAware();
    setbuf(stdout,nullptr);
    QueryPerformanceFrequency(&frequency);
    WNDCLASSW wc{};wc.lpfnWndProc=DefWindowProcW;wc.lpszClassName=L"PdPauseProbe";wc.hInstance=GetModuleHandleW(nullptr);
    if(!RegisterClassW(&wc))return 2;
    Options p;
    for(int i=1;i<argc;++i) {
        const char* a=argv[i];
        if(!strcmp(a,"-warp"))p.warp=true;
        else if(!strcmp(a,"-dual"))p.dual=true;
        else if(!strcmp(a,"-other"))p.other=true;
        else if(!strcmp(a,"-bgra"))p.bgra=true;
        else if(!strcmp(a,"-left"))p.left=true;
        else if(!strcmp(a,"-three"))p.three=true;
        else if(!strcmp(a,"-control"))p.control=true;
        else if(!strcmp(a,"-short"))p.brief=true;
        else if(strcmp(a,"-cli"))return 2;
    }
    return run(p);
}
