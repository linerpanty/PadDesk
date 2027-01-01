// Two independent, unobscured windows in one process. No screen reads until the delayed copy has settled.
// Windows guest. Run present_twin.exe [-warp] [-other] [-dual] [-cli].
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_3.h>
#include <cstdio>
#include <cstring>

namespace {
template<class T> struct Ptr {
    T* p = nullptr;
    ~Ptr() { if (p) p->Release(); }
    T* operator->() const { return p; }
};
constexpr int width=256, height=160;
constexpr DWORD style=WS_OVERLAPPEDWINDOW | WS_VISIBLE;
struct Window {
    HWND h = nullptr;
    ~Window() { if(h && IsWindow(h))DestroyWindow(h); }
    bool make(int x,int y,int w,const wchar_t* title) {
        RECT box{0,0,w,height};
        AdjustWindowRect(&box,style,FALSE);
        h=CreateWindowW(L"PdTwinProbe",title,style,x,y,box.right-box.left,box.bottom-box.top,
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
    Ptr<IDXGIFactory2> factory;
    bool init(bool warp) {
        Ptr<IDXGIDevice> dx;
        Ptr<IDXGIAdapter> adapter;
        DX(D3D11CreateDevice(nullptr,warp?D3D_DRIVER_TYPE_WARP:D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,
                             D3D11_SDK_VERSION,&d.p,nullptr,&ctx.p));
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
    bool init(Device& source,HWND window,int w) {
        dev=&source;
        DXGI_SWAP_CHAIN_DESC1 desc{};
        desc.Width=w;desc.Height=height;desc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        desc.BufferCount=2;desc.SampleDesc.Count=1;desc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
        desc.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL;
        desc.Scaling=DXGI_SCALING_STRETCH;desc.AlphaMode=DXGI_ALPHA_MODE_IGNORE;
        DX(dev->factory->CreateSwapChainForHwnd(dev->d.p,window,&desc,nullptr,nullptr,&chain.p));
        DX(chain->GetBuffer(0,IID_PPV_ARGS(&back.p)));
        DX(dev->d->CreateRenderTargetView(back.p,nullptr,&target.p));
        return true;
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
int run(bool warp,bool other,bool dual) {
    constexpr COLORREF baseline=RGB(0,0,255), initial=RGB(0,255,0);
    int widthB=other?width+32:width;
    Window a,b;
    RECT work{},outer{0,0,widthB,height};
    if(!SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0))work={0,0,GetSystemMetrics(SM_CXSCREEN),GetSystemMetrics(SM_CYSCREEN)};
    AdjustWindowRect(&outer,style,FALSE);
    const int spanX=outer.right-outer.left,spanY=outer.bottom-outer.top;
    const bool horizontal=work.right-work.left>=spanX*2+48;
    const int px=work.left+12,py=work.top+12;
    if(!a.make(px,py,width,L"A - first") || !b.make(px+(horizontal?spanX+20:0),py+(horizontal?0:spanY+20),widthB,L"B - second") ||
       !pump(90))return 2;
    RECT ra{},rb{},overlap{};
    if(!GetWindowRect(a.h,&ra)||!GetWindowRect(b.h,&rb)||!a.size(width)||!b.size(widthB)||
       IntersectRect(&overlap,&ra,&rb)||ra.left<work.left||rb.left<work.left||ra.right>work.right||
       rb.right>work.right||ra.top<work.top||rb.top<work.top||ra.bottom>work.bottom||rb.bottom>work.bottom){
        puts("Need two unobscured windows inside the work area");return 2;
    }
    Device primary,secondary;
    Chain ca,cb;
    if(!primary.init(warp) || (dual && !secondary.init(warp)) || !ca.init(primary,a.h,width) ||
       !cb.init(dual?secondary:primary,b.h,widthB))return 2;
    printf("%s %s device A=%dx%d B=%dx%d. RGB actual/expected, base=0000ff\n",
           warp?"WARP":"HARDWARE",dual?"separate":"shared",width,height,widthB,height);
    // A claims the direct stream. Warm B as well before the timed trials.
    if(!ca.show(baseline)||!pump(160)||!cb.show(initial)||!pump(160))return 2;
    int pass=0,total=0;
    const DWORD delays[]={0,25,70,160,240,0,160};
    for(DWORD delay:delays) {
        // Use the same baseline in every run. It also re-enables the direct stream after B's ordinary fallback.
        if(!ca.show(baseline)||!pump(170))return 2;
        COLORREF pre=a.color();
        const COLORREF wantA=(total&1)?RGB(255,255,0):RGB(255,0,0);
        const COLORREF wantB=(total&1)?RGB(255,0,255):RGB(0,255,255);
        const auto start=counter();
        if(!ca.show(wantA))return 2;
        const auto returned=counter();
        if(!pump(delay))return 3;
        const auto submitted=counter();
        if(!cb.show(wantB))return 2;
        const auto end=counter();
        if(!pump(240) || !IsWindow(a.h) || !IsWindow(b.h))return 3;
        const COLORREF gotA=a.color(),gotB=b.color();
        bool ok=pre==baseline && gotA==wantA && gotB==wantB;
        ++total;if(ok)++pass;
        printf("%3lu gap=%5.1f pair=%5.1f A=%06x/%06x B=%06x/%06x %s\n",
               delay,ms(returned,submitted),ms(start,end),rgb(gotA),rgb(wantA),rgb(gotB),rgb(wantB),
               pre!=baseline?"BASE-FAIL":ok?"PASS":gotA==baseline?"A-STALE":"FAIL");
    }
    printf("Twin present %d/%d\n",pass,total);
    return pass==total?0:1;
}
}
int main(int argc,char** argv){
    SetProcessDPIAware();
    setbuf(stdout,nullptr);
    QueryPerformanceFrequency(&frequency);
    WNDCLASSW wc{};wc.lpfnWndProc=DefWindowProcW;wc.lpszClassName=L"PdTwinProbe";wc.hInstance=GetModuleHandleW(nullptr);
    if(!RegisterClassW(&wc))return 2;
    bool warp=false,other=false,dual=false;
    for(int i=1;i<argc;++i) {
        if(!strcmp(argv[i],"-warp"))warp=true;
        else if(!strcmp(argv[i],"-dual"))dual=true;
        else if(!strcmp(argv[i],"-other"))other=true;
        else if(strcmp(argv[i],"-cli"))return 2;
    }
    return run(warp,other,dual);
}
