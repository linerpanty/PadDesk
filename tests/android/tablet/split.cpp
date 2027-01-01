// PadDesk guest microbenchmark for the embedded D3D9 -> CPU -> D3D11 chain.
// A simple triangle batch and fullscreen texture pass replace the app's models and UI.
// No files or system settings are accessed by this test. All timings are CPU-side QPC.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d9.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if defined(__aarch64__)
#define CPU "arm64"
#elif defined(__x86_64__)
#define CPU "x64"
#else
#define CPU "x86"
#endif

#define OK(x) do { HRESULT e_=(x); if(FAILED(e_)){printf("FAIL line=%d hr=%08lx %s\n",__LINE__,(unsigned long)e_,#x);return 1;} } while(0)

static HWND host, hidden;
static IDirect3D9 *api9;
static IDirect3DDevice9 *d9;
static IDirect3DSurface9 *rt9, *depth9, *sys9;
static ID3D11Device *d11;
static ID3D11DeviceContext *ctx;
static IDXGISwapChain *swap;
static ID3D11Texture2D *back, *upload, *check;
static ID3D11RenderTargetView *rtv;
static ID3D11ShaderResourceView *srv;
static ID3D11VertexShader *vs;
static ID3D11PixelShader *ps;
static ID3DBlob *vsCode, *psCode;
static unsigned char *pixels, *heap;
static unsigned width=838, height=492, frames=3, vsync=0;
static double msTick;
static LARGE_INTEGER counter;
static int64_t stamp() { QueryPerformanceCounter(&counter); return counter.QuadPart; }
template<class T> static void drop(T *o) { if(o) o->Release(); }

static void finish() {
    if(ctx) ctx->ClearState();
    drop(sys9); drop(depth9); drop(rt9); drop(d9); drop(api9);
    drop(vsCode); drop(psCode); drop(vs); drop(ps); drop(srv); drop(upload);
    drop(check); drop(rtv); drop(back); drop(swap); drop(ctx); drop(d11);
    if(hidden) DestroyWindow(hidden);
    if(host) DestroyWindow(host);
    free(pixels); free(heap);
}

struct Vertex { float x, y, z, rhw; DWORD color; };
static Vertex tris[36];
static int setup() {
    SetProcessDPIAware();
    WNDCLASSA wc{};
    wc.lpfnWndProc=DefWindowProcA;
    wc.hInstance=GetModuleHandleW(nullptr);
    wc.lpszClassName="PdSplitProbe";
    if(!RegisterClassA(&wc)) return puts("FAIL RegisterClass"),1;
    RECT r{0,0,LONG(width),LONG(height)};
    AdjustWindowRect(&r,WS_OVERLAPPEDWINDOW,FALSE);
    host=CreateWindowA(wc.lpszClassName,"PadDesk transfer timing",WS_OVERLAPPEDWINDOW|WS_VISIBLE,
                       8,8,r.right-r.left,r.bottom-r.top,nullptr,nullptr,wc.hInstance,nullptr);
    hidden=CreateWindowA(wc.lpszClassName,"",WS_POPUP,0,0,width,height,nullptr,nullptr,wc.hInstance,nullptr);
    if(!host||!hidden) return puts("FAIL CreateWindow"),1;
    pixels=(unsigned char*)malloc(size_t(width)*height*4);
    heap=(unsigned char*)malloc(size_t(width)*height*4);
    if(!pixels||!heap) return puts("FAIL heap"),1;

    DXGI_SWAP_CHAIN_DESC sc{};
    sc.OutputWindow=host; sc.Windowed=TRUE; sc.BufferCount=2;
    sc.BufferDesc.Width=width; sc.BufferDesc.Height=height;
    sc.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
    sc.SampleDesc.Count=1; sc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sc.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
    D3D_FEATURE_LEVEL got, levels[]={D3D_FEATURE_LEVEL_11_0,D3D_FEATURE_LEVEL_10_1,D3D_FEATURE_LEVEL_10_0};
    OK(D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,levels,3,
                                     D3D11_SDK_VERSION,&sc,&swap,&d11,&got,&ctx));
    OK(swap->GetBuffer(0,IID_PPV_ARGS(&back)));
    OK(d11->CreateRenderTargetView(back,nullptr,&rtv));
    D3D11_TEXTURE2D_DESC t{};
    t.Width=width; t.Height=height; t.MipLevels=1; t.ArraySize=1;
    t.Format=DXGI_FORMAT_R8G8B8A8_UNORM; t.SampleDesc.Count=1;
    t.Usage=D3D11_USAGE_DYNAMIC; t.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
    t.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    OK(d11->CreateTexture2D(&t,nullptr,&upload));
    OK(d11->CreateShaderResourceView(upload,nullptr,&srv));
    t.Width=t.Height=1; t.Usage=D3D11_USAGE_STAGING;
    t.CPUAccessFlags=D3D11_CPU_ACCESS_READ; t.BindFlags=0;
    OK(d11->CreateTexture2D(&t,nullptr,&check));
    const char shader[]=
        "Texture2D<float4> pic:register(t0);"
        "float4 vs(uint n:SV_VertexID):SV_Position{"
        "return float4(n==2?3.0:-1.0,n==1?3.0:-1.0,0,1);}"
        "float4 ps(float4 p:SV_Position):SV_Target{return pic.Load(int3(int2(p.xy),0));}";
    OK(D3DCompile(shader,sizeof(shader)-1,nullptr,nullptr,nullptr,"vs","vs_4_0",0,0,&vsCode,nullptr));
    OK(D3DCompile(shader,sizeof(shader)-1,nullptr,nullptr,nullptr,"ps","ps_4_0",0,0,&psCode,nullptr));
    OK(d11->CreateVertexShader(vsCode->GetBufferPointer(),vsCode->GetBufferSize(),nullptr,&vs));
    OK(d11->CreatePixelShader(psCode->GetBufferPointer(),psCode->GetBufferSize(),nullptr,&ps));
    const D3D11_VIEWPORT viewport={0,0,float(width),float(height),0,1};
    ctx->RSSetViewports(1,&viewport);
    ctx->VSSetShader(vs,nullptr,0); ctx->PSSetShader(ps,nullptr,0);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);

    api9=Direct3DCreate9(D3D_SDK_VERSION);
    if(!api9) return puts("FAIL Direct3DCreate9"),1;
    D3DPRESENT_PARAMETERS pp{};
    pp.BackBufferWidth=width; pp.BackBufferHeight=height; pp.BackBufferFormat=D3DFMT_X8R8G8B8;
    pp.Windowed=TRUE; pp.SwapEffect=D3DSWAPEFFECT_DISCARD; pp.hDeviceWindow=hidden;
    pp.EnableAutoDepthStencil=TRUE; pp.AutoDepthStencilFormat=D3DFMT_D24S8;
    pp.PresentationInterval=D3DPRESENT_INTERVAL_IMMEDIATE;
    DWORD vp=D3DCREATE_HARDWARE_VERTEXPROCESSING;
    if(FAILED(api9->CreateDevice(0,D3DDEVTYPE_HAL,hidden,vp,&pp,&d9))) {
        vp=D3DCREATE_SOFTWARE_VERTEXPROCESSING;
        OK(api9->CreateDevice(0,D3DDEVTYPE_HAL,hidden,vp,&pp,&d9));
    }
    OK(d9->CreateRenderTarget(width,height,D3DFMT_X8R8G8B8,D3DMULTISAMPLE_NONE,0,FALSE,&rt9,nullptr));
    OK(d9->CreateDepthStencilSurface(width,height,D3DFMT_D24S8,D3DMULTISAMPLE_NONE,0,TRUE,&depth9,nullptr));
    OK(d9->SetRenderTarget(0,rt9)); OK(d9->SetDepthStencilSurface(depth9));
    OK(d9->CreateOffscreenPlainSurface(width,height,D3DFMT_X8R8G8B8,D3DPOOL_SYSTEMMEM,&sys9,nullptr));
    OK(d9->SetRenderState(D3DRS_ZENABLE,D3DZB_TRUE));
    OK(d9->SetRenderState(D3DRS_LIGHTING,FALSE)); OK(d9->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE));
    for(unsigned i=0;i<12;i++){
        float x=width*(0.15f+0.18f*(i%4)), y=height*(0.15f+0.24f*(i/4));
        tris[3*i]={x,y,0.5f,1,0xffd66816};
        tris[3*i+1]={x+width*.16f,y,0.5f,1,0xff1ba36c};
        tris[3*i+2]={x,y+height*.21f,0.5f,1,0xff7351da};
    }
    printf("split,%s,%ux%u,n=%u,vsync=%u,fl=%x,vp=%s,pnt=%d,warp=%d\n",CPU,width,height,frames,
           vsync,(unsigned)got,vp==D3DCREATE_HARDWARE_VERTEXPROCESSING?"hw":"sw",
           !!GetModuleHandleA("pntd3d.dll"),!!GetModuleHandleA("d3d10warp.dll"));
    return 0;
}

enum Mode { Copy, Auto, Bytes, Words, HeapBytes, HeapWords, Count };
static const char *const names[]={"copy","auto","byte","word","heap","heap32"};

// Volatile destinations force the requested store sizes. The auto variant lets
// the compiler vectorize or coalesce the same per-channel conversion.
__declspec(noinline) static void swizzle8(unsigned char *dst,const unsigned char *src,unsigned n) {
    volatile unsigned char *d=dst;
    for(unsigned x=0;x<n;x++,src+=4,d+=4) {
        d[0]=src[2]; d[1]=src[1]; d[2]=src[0]; d[3]=src[3];
    }
}
__declspec(noinline) static void swizzle32(unsigned char *dst,const unsigned char *src,unsigned n) {
    volatile uint32_t *d=(volatile uint32_t*)dst;
    const uint32_t *s=(const uint32_t*)src;
    for(unsigned x=0;x<n;x++){
        uint32_t p=s[x];
        d[x]=(p&0xff00ff00u)|((p&255)<<16)|((p>>16)&255);
    }
}
__declspec(noinline) static void swizzleAuto(unsigned char *d,const unsigned char *s,unsigned n) {
    for(unsigned x=0;x<n;x++,s+=4,d+=4) {
        d[0]=s[2]; d[1]=s[1]; d[2]=s[0]; d[3]=s[3];
    }
}

static int runMode(Mode mode) {
    const unsigned stride=width*4;
    const bool firstHeap=mode==HeapBytes||mode==HeapWords;
    const auto convert=mode==Auto?swizzleAuto:(mode==Words||mode==HeapWords)?swizzle32:swizzle8;
    int64_t sums[10]={};
    unsigned pitch=0;
    bool valid=true;
    for(unsigned i=0;i<=frames;i++) {
        MSG msg;
        while(PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
            if(msg.message==WM_QUIT || (msg.message==WM_KEYDOWN&&msg.wParam==VK_ESCAPE)) return 3;
            TranslateMessage(&msg); DispatchMessageW(&msg);
        }
        if(!IsWindow(host)) return 3;
        int64_t t[11];
        const DWORD bg=D3DCOLOR_XRGB(23+i,57,129);
        D3DVIEWPORT9 vp={0,0,width,height,0,1};
        t[0]=stamp();
        OK(d9->SetViewport(&vp));
        OK(d9->Clear(0,nullptr,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER,bg,1,0));
        OK(d9->BeginScene());
        OK(d9->SetFVF(D3DFVF_XYZRHW|D3DFVF_DIFFUSE));
        OK(d9->DrawPrimitiveUP(D3DPT_TRIANGLELIST,12,tris,sizeof(Vertex)));
        OK(d9->EndScene());
        t[1]=stamp();
        OK(d9->GetRenderTargetData(rt9,sys9));
        t[2]=stamp();
        D3DLOCKED_RECT lr{};
        OK(sys9->LockRect(&lr,nullptr,D3DLOCK_READONLY));
        t[3]=stamp();
        for(unsigned y=0;y<height;y++)
            memcpy(pixels+y*stride,(unsigned char*)lr.pBits+size_t(y)*lr.Pitch,stride);
        OK(sys9->UnlockRect());
        t[4]=stamp();
        if(firstHeap) for(unsigned y=0;y<height;y++) convert(heap+y*stride,pixels+y*stride,width);
        t[5]=stamp();
        D3D11_MAPPED_SUBRESOURCE ms{};
        OK(ctx->Map(upload,0,D3D11_MAP_WRITE_DISCARD,0,&ms));
        t[6]=stamp();
        pitch=ms.RowPitch;
        for(unsigned y=0;y<height;y++) {
            auto *out=(unsigned char*)ms.pData+size_t(y)*pitch;
            if(firstHeap||mode==Copy) memcpy(out,(firstHeap?heap:pixels)+y*stride,stride);
            else convert(out,pixels+y*stride,width);
        }
        t[7]=stamp();
        ctx->Unmap(upload,0);
        t[8]=stamp();
        ctx->OMSetRenderTargets(1,&rtv,nullptr);
        const float clear[4]={.02f,.04f,.06f,1};
        ctx->ClearRenderTargetView(rtv,clear);
        ctx->PSSetShaderResources(0,1,&srv);
        ctx->Draw(3,0);
        ID3D11ShaderResourceView *none=nullptr;
        ctx->PSSetShaderResources(0,1,&none);
        t[9]=stamp();
        if(!i) {
            // Verify a background pixel in the warmup only. The raw copy control
            // deliberately keeps B and R exchanged in the RGBA upload texture.
            D3D11_BOX corner={0,0,0,1,1,1};
            ctx->CopySubresourceRegion(check,0,0,0,0,back,0,&corner);
            D3D11_MAPPED_SUBRESOURCE result{};
            OK(ctx->Map(check,0,D3D11_MAP_READ,0,&result));
            const auto *v=(unsigned char*)result.pData;
            valid = (v[0]==(mode==Copy?129:23) && v[1]==57 && v[2]==(mode==Copy?23:129));
            ctx->Unmap(check,0);
        }
        OK(swap->Present(vsync,0));
        t[10]=stamp();
        if(i) for(int j=0;j<10;j++) sums[j]+=t[j+1]-t[j];
        valid &= pixels[0]==129 && pixels[1]==57 && pixels[2]==23+i;
    }
    const double scale=msTick/frames;
    double total=0,d9ms=0;
    printf("%s,%s,%u,%u,%u,%u",CPU,names[mode],width,height,frames,pitch);
    for(int i=0;i<10;i++) {
        printf(",%.3f",sums[i]*scale);
        total+=sums[i]*scale;
        if(i<4) d9ms=total;
    }
    printf(",%.3f,%.3f,%.2f,%s\n",d9ms,total,sums[6]*scale*1e6/(double(width)*height),valid?"OK":"BAD");
    return valid?0:2;
}

int main(int argc,char **argv) {
    setbuf(stdout,nullptr);
    if(argc>=3) { width=unsigned(atoi(argv[1])); height=unsigned(atoi(argv[2])); }
    if(argc>=4) frames=unsigned(atoi(argv[3]));
    const char *which=argc>=5?argv[4]:"all";
    if(argc>=6) vsync=unsigned(atoi(argv[5]));
    bool known=!strcmp(which,"all");
    for(auto name:names) known|=!strcmp(name,which);
    if(argc==2||argc>6||!known||width<64||height<64||width>2560||height>1600||frames<1||frames>30||vsync>1)
        return puts("usage: split [width height [n [all|copy|auto|byte|word|heap|heap32 [vsync]]]]"),2;
    LARGE_INTEGER freq;
    if(!QueryPerformanceFrequency(&freq)) return 1;
    msTick=1000.0/freq.QuadPart;
    int status=setup();
    if(!status) {
        puts("arch,mode,w,h,n,row9to11,draw9_ms,get_ms,lock_ms,cpu9_ms,heap_ms,map_ms,write_ms,unmap_ms,draw11_ms,present_ms,d9_ms,total_ms,write_ns_px,pixel");
        for(int i=0;i<Count;i++) if(!strcmp(which,"all")||!strcmp(which,names[i])){
            int e=runMode(Mode(i));
            if(e) status=e;
            if(e==1 || e==3) break;
        }
    }
    finish();
    return status;
}
