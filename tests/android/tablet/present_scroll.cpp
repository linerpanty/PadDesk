// Independent flip-sequential scrolling check. The source is offset relative to the destination.
// pScrollRect denotes the destination; explicit dirty rectangles take priority.
// https://learn.microsoft.com/en-us/windows/win32/api/dxgi1_2/ns-dxgi1_2-dxgi_present_parameters
#include <windows.h>
#include <d3d11_1.h>
#include <dxgi1_3.h>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <string>

namespace {
template<typename T> struct Ptr {
    T* p = nullptr;
    ~Ptr(){ if (p) p->Release(); }
    T* operator->() const { return p; }
};
struct Window {
    HWND h;
    ~Window(){ if (h) DestroyWindow(h); }
};
bool pump(HWND w, DWORD ms) {
    DWORD t = GetTickCount();
    do {
        MSG m{};
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
            if (m.message == WM_QUIT || (m.message == WM_KEYDOWN && m.wParam == VK_ESCAPE)) return false;
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        if (!IsWindow(w)) return false;
        Sleep(5);
    } while (GetTickCount() - t < ms);
    return true;
}
#define CHECK(f) do { HRESULT r = (f); if (FAILED(r)) { printf("line %d error %08lx\n", __LINE__,r); return false; } } while(0)

constexpr COLORREF red=RGB(255,0,0), blue=RGB(0,0,255), green=RGB(0,255,0), yellow=RGB(255,255,0),
                   cyan=RGB(0,255,255), white=RGB(255,255,255), magenta=RGB(255,0,255);
RECT mirror(RECT b,bool left){ return left? RECT{320-b.right,b.top,320-b.left,b.bottom}:b; }
bool at(RECT b,int x,int y){ return b.left<=x && x<b.right && b.top<=y && y<b.bottom; }
constexpr RECT bars[]={{16,56,30,184},{94,56,116,184},{201,56,228,184}};
constexpr COLORREF ink[]={yellow,green,cyan};
constexpr RECT exposed={0,40,40,200}, overlay={132,88,149,116};
COLORREF expected(int x,int y,int n){
    for (int i=n; i>0 && y>=40 && y<200; --i) {
        if(at(exposed,x,y)) return i==1?blue:cyan;
        if(at(overlay,x,y)) return i==1?white:magenta;
        x -= 40;
    }
    for(int i=0;i<3;++i) if(at(bars[i],x,y)) return ink[i];
    return red;
}
bool present(ID3D11Device* dev, ID3D11DeviceContext1* ctx, IDXGIFactory2* factory,
             HWND w, DXGI_FORMAT fmt, int n,int buffers,bool left) {
    DXGI_SWAP_CHAIN_DESC1 sd{};
    sd.Width=320; sd.Height=240; sd.Format=fmt; sd.SampleDesc.Count=1;
    sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT; sd.BufferCount=buffers;
    sd.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL; sd.Scaling=DXGI_SCALING_STRETCH; sd.AlphaMode=DXGI_ALPHA_MODE_IGNORE;
    Ptr<IDXGISwapChain1> swap;
    CHECK(factory->CreateSwapChainForHwnd(dev,w,&sd,nullptr,nullptr,&swap.p));
    Ptr<ID3D11Texture2D> back;
    Ptr<ID3D11RenderTargetView> target;
    CHECK(swap->GetBuffer(0,IID_PPV_ARGS(&back.p)));
    CHECK(dev->CreateRenderTargetView(back.p,nullptr,&target.p));
    auto paint=[&](COLORREF c, RECT* b) {
        float v[4]={GetRValue(c)/255.f,GetGValue(c)/255.f,GetBValue(c)/255.f,1};
        if(b)ctx->ClearView(target.p,v,b,1); else ctx->ClearRenderTargetView(target.p,v);
    };
    paint(blue,nullptr); CHECK(swap->Present(0,0));
    paint(green,nullptr); CHECK(swap->Present(0,0));
    paint(red,nullptr);
    for(int i=0;i<3;++i) { RECT b=mirror(bars[i],left); paint(ink[i],&b); }
    CHECK(swap->Present(0,0));
    for(int i=1;i<=n;i++){
        RECT dirty[]={mirror(exposed,left),mirror(overlay,left)};
        RECT move=mirror({40,40,320,200},left);
        POINT offset={left?-40:40,0};
        DXGI_PRESENT_PARAMETERS pp{2,dirty,&move,&offset};
        paint(i==1?blue:cyan,&dirty[0]);
        paint(i==1?white:magenta,&dirty[1]);
        CHECK(swap->Present1(0,0,&pp));
    }
    if(!pump(w,240))return false;
    HDC dc=GetDC(w);
    if(!dc)return false;
    POINT checks[]={{20,70},{60,70},{100,70},{140,70},{140,100},{180,70},{180,100},{210,70},{250,70},{290,70},{290,212}};
    int errors=0;
    char result[sizeof(checks)/sizeof(*checks)+1]={};
    for(size_t i=0;i<sizeof(checks)/sizeof(*checks);++i){
        int x=checks[i].x, y=checks[i].y;
        COLORREF got=GetPixel(dc,left?319-x:x,y), want=expected(x,y,n);
        result[i]=got==want?'.':got==red?'R':got==blue?'B':got==green?'G':got==white?'W':got==cyan?'C':got==yellow?'Y':got==magenta?'M':'?';
        if(got!=want)++errors;
    }
    ReleaseDC(w,dc);
    printf("%s %c40 x%d buffers=%d %s %s\n",fmt==DXGI_FORMAT_R8G8B8A8_UNORM?"RGBA":"BGRA",left?'-':'+',n,buffers,result,errors?"FAIL":"PASS");
    ctx->ClearState();
    return errors==0;
}
int run(D3D_DRIVER_TYPE type) {
    Ptr<ID3D11Device> dev;
    Ptr<ID3D11DeviceContext> ctx;
    Ptr<ID3D11DeviceContext1> ctx1;
    Ptr<IDXGIDevice> dx;
    Ptr<IDXGIAdapter> adapter;
    Ptr<IDXGIFactory2> factory;
    if(FAILED(D3D11CreateDevice(nullptr,type,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&dev.p,nullptr,&ctx.p)) ||
       FAILED(ctx->QueryInterface(IID_PPV_ARGS(&ctx1.p))) || FAILED(dev->QueryInterface(IID_PPV_ARGS(&dx.p))) ||
       FAILED(dx->GetAdapter(&adapter.p)) || FAILED(adapter->GetParent(IID_PPV_ARGS(&factory.p)))) return 2;
    RECT rect{0,0,320,240};
    AdjustWindowRect(&rect,WS_OVERLAPPEDWINDOW,FALSE);
    Window w{CreateWindowW(L"PdScrollProbe",L"Present1 scrolling",WS_OVERLAPPEDWINDOW|WS_VISIBLE,
                           32,32,rect.right-rect.left,rect.bottom-rect.top,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr)};
    RECT client{};
    if (!w.h || !pump(w.h,55) || !GetClientRect(w.h,&client) || client.right!=320 || client.bottom!=240) return 2;
    printf("%s Present1 scroll. Dot = match, letters = actual colors.\n",type==D3D_DRIVER_TYPE_WARP?"WARP":"HARDWARE");
    int total=0,ok=0;
    for(DXGI_FORMAT f : {DXGI_FORMAT_R8G8B8A8_UNORM,DXGI_FORMAT_B8G8R8A8_UNORM})
        for(int n=1;n<=2;++n)
            for(bool left : {false,true}) {
                if(!IsWindow(w.h))return 3;
                if(present(dev.p,ctx1.p,factory.p,w.h,f,n,n+1,left))++ok;
                ++total;
                ctx->ClearState();
                ctx->Flush();
            }
    printf("Present1 scroll %d/%d\n",ok,total);
    return ok==total?0:1;
}
}
int main(int argc,char** argv) {
    SetProcessDPIAware(); setbuf(stdout,nullptr);
    WNDCLASSW wc{}; wc.lpfnWndProc=DefWindowProcW; wc.lpszClassName=L"PdScrollProbe"; wc.hInstance=GetModuleHandleW(nullptr);
    if(!RegisterClassW(&wc))return 2;
    bool warp=false;
    for(int i=1;i<argc;++i){ if(!strcmp(argv[i],"-warp"))warp=true; else if(strcmp(argv[i],"-cli"))return 2; }
    return run(warp?D3D_DRIVER_TYPE_WARP:D3D_DRIVER_TYPE_HARDWARE);
}
