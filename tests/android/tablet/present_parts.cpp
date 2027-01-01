// Windowed D3D11 Present1 check. Only the two marked rectangles change after a full frame.
// Build with Zig c++ for {aarch64,x86_64,x86}-windows-gnu -ld3d11 -ldxgi -ldxguid -luser32 -lgdi32.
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
bool present(ID3D11Device* dev, ID3D11DeviceContext1* ctx, IDXGIFactory2* factory, int warm, int changes, DXGI_FORMAT fmt, int buffers, char* report) {
    RECT rect{0,0,320,240};
    AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
    Window w{CreateWindowW(L"PdPartsProbe", L"Present1", WS_OVERLAPPEDWINDOW|WS_VISIBLE, 32, 32, rect.right-rect.left,rect.bottom-rect.top, nullptr,nullptr,GetModuleHandleW(nullptr),nullptr)};
    if (!w.h || !pump(w.h, 55)) return false;
    RECT client{};
    if(!GetClientRect(w.h, &client) || client.right!=320 || client.bottom!=240) return false;
    DXGI_SWAP_CHAIN_DESC1 sd{};
    sd.Width=320; sd.Height=240; sd.Format=fmt; sd.SampleDesc.Count=1;
    sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT; sd.BufferCount=buffers;
    sd.SwapEffect=DXGI_SWAP_EFFECT_FLIP_SEQUENTIAL; sd.Scaling=DXGI_SCALING_STRETCH; sd.AlphaMode=DXGI_ALPHA_MODE_IGNORE;
    Ptr<IDXGISwapChain1> swap;
    CHECK(factory->CreateSwapChainForHwnd(dev,w.h,&sd,nullptr,nullptr,&swap.p));
    Ptr<ID3D11Texture2D> back;
    Ptr<ID3D11RenderTargetView> target;
    CHECK(swap->GetBuffer(0,IID_PPV_ARGS(&back.p)));
    CHECK(dev->CreateRenderTargetView(back.p,nullptr,&target.p));
    const float red[]={1,0,0,1}, blue[]={0,0,1,1}, green[]={0,1,0,1};
    const float colors[4][4]={{1,1,0,1},{1,0,1,1},{0,1,1,1},{0,1,0,1}};
    const COLORREF refs[]={RGB(255,255,0),RGB(255,0,255),RGB(0,255,255),RGB(0,255,0)};
    RECT parts[]={{80,50,100,70},{300,0,320,20},{0,210,28,240},{160,128,206,176}};
    for (int i=0; i<warm; ++i) {
        ctx->ClearRenderTargetView(target.p,i==warm-1?red:(i&1?green:blue));
        CHECK(swap->Present(0,0));
    }
    for (int i=0; i<changes; ++i) {
        DXGI_PRESENT_PARAMETERS pp{1, &parts[i], nullptr,nullptr};
        ctx->ClearView(target.p,colors[i],&parts[i],1);
        CHECK(swap->Present1(0,0,&pp));
    }
    if(!pump(w.h,230)) return false;
    HDC dc=GetDC(w.h);
    if(!dc) return false;
    int errors=0;
    for(int i=0;i<5;++i) {
        int x=i==4?140:parts[i].left+2, y=i==4?100:parts[i].top+2;
        COLORREF actual=GetPixel(dc,x,y), expected=i<changes?refs[i]:RGB(255,0,0);
        if(actual!=expected) errors++;
        report[i]=actual==expected ? '.' : (actual==RGB(255,0,0)?'R':actual==RGB(0,0,255)?'B':actual==RGB(0,255,0)?'G':actual==0?'0':'?');
    }
    report[5]=0;
    ReleaseDC(w.h,dc);
    ctx->ClearState();
    ctx->Flush();
    return errors==0;
}
int run(D3D_DRIVER_TYPE type, bool title) {
    Ptr<ID3D11Device> dev;
    Ptr<ID3D11DeviceContext> ctx;
    Ptr<ID3D11DeviceContext1> ctx1;
    Ptr<IDXGIDevice> dx;
    Ptr<IDXGIAdapter> adapter;
    Ptr<IDXGIFactory2> factory;
    if(FAILED(D3D11CreateDevice(nullptr,type,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&dev.p,nullptr,&ctx.p)) ||
       FAILED(ctx->QueryInterface(IID_PPV_ARGS(&ctx1.p))) || FAILED(dev->QueryInterface(IID_PPV_ARGS(&dx.p))) ||
       FAILED(dx->GetAdapter(&adapter.p)) || FAILED(adapter->GetParent(IID_PPV_ARGS(&factory.p)))) return 2;
    DXGI_ADAPTER_DESC ad{};
    if(FAILED(adapter->GetDesc(&ad))) return 2;
    char line[174];
    snprintf(line,sizeof line, "%s LUID %08lx:%08lx\n     full : parts : buffers : regions A B C D + background\n",type==D3D_DRIVER_TYPE_WARP?"WARP":"HARDWARE",(unsigned long)ad.AdapterLuid.HighPart,ad.AdapterLuid.LowPart);
    std::string log(line);
    int ok=0,total=0;
    for(DXGI_FORMAT f : {DXGI_FORMAT_R8G8B8A8_UNORM,DXGI_FORMAT_B8G8R8A8_UNORM}){
        for(int i=0;i<6;++i){
            const int warm[]={1,1,3,3,5,6}, n[]={1,2,1,2,4,4};
            int b=i==5?3:2;
            char r[12]="error";
            bool passed=present(dev.p,ctx1.p,factory.p,warm[i],n[i],f,b,r);
            ++total; if(passed) ++ok;
            snprintf(line,sizeof line,"%s   %d       %d       %d        %s   %s\n",f==DXGI_FORMAT_R8G8B8A8_UNORM?"RGBA":"BGRA",warm[i],n[i],b,r,passed?"OK":"FAIL");
            log+=line;
        }
    }
    snprintf(line,sizeof line,"%d/%d correct. Dot = match, letters = stale color.\n",ok,total);
    log+=line; printf("%s",log.c_str());
    if(title) MessageBoxA(nullptr,log.c_str(),"PadDesk Present1 test",MB_OK);
    return ok==total ? 0 : 1;
}
}
int main(int argc,char** argv){
    SetProcessDPIAware();
    WNDCLASSW wc{};
    wc.lpfnWndProc=DefWindowProcW;wc.lpszClassName=L"PdPartsProbe"; wc.hInstance=GetModuleHandleW(nullptr);
    if (!RegisterClassW(&wc)) return 2;
    bool warp=false,cli=false;
    for(int i=1;i<argc;++i) {if(!strcmp(argv[i],"-warp"))warp=true; if(!strcmp(argv[i],"-cli"))cli=true;}
    return run(warp?D3D_DRIVER_TYPE_WARP:D3D_DRIVER_TYPE_HARDWARE,!cli);
}
