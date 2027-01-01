// PadDesk D3D11 dynamic texture lifetime test. No window, files or registry changes.
// Run the mapstress.exe built for the guest architecture under test.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <stdint.h>
#include <stdio.h>

#if defined(__aarch64__)
#define CPU "arm64"
#elif defined(__x86_64__)
#define CPU "x64"
#else
#define CPU "x86"
#endif

static const char *phase = "device";
static unsigned verified, maps;
static bool fail(int line, HRESULT hr) {
    printf("mapstress %s FAIL %s line=%d hr=%08lx\n", CPU, phase, line, (unsigned long)hr);
    return false;
}
#define HR(call) do { HRESULT h_=(call); if (FAILED(h_)) return fail(__LINE__, h_); } while(0)
#define CHECK(call) do { if (!(call)) return false; } while(0)

struct Device {
    ID3D11Device *d = nullptr;
    ID3D11DeviceContext *c = nullptr;
    bool init() {
        const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1,
                                           D3D_FEATURE_LEVEL_10_0};
        HR(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels, 3,
                             D3D11_SDK_VERSION, &d, nullptr, &c));
        return true;
    }
    ~Device() { if(c) { c->Flush(); c->Release(); } if(d) d->Release(); }
};

struct Tex {
    ID3D11Texture2D *p = nullptr;
    bool init(Device &g, UINT w, UINT h, D3D11_USAGE usage = D3D11_USAGE_DYNAMIC,
              UINT levels = 1, UINT layers = 1) {
        D3D11_TEXTURE2D_DESC t{};
        t.Width = w; t.Height = h; t.MipLevels = levels; t.ArraySize = layers;
        t.SampleDesc.Count = 1;
        t.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        t.Usage = usage;
        if(usage != D3D11_USAGE_STAGING) t.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        if(usage == D3D11_USAGE_DYNAMIC) t.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
        if(usage == D3D11_USAGE_STAGING) t.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        HR(g.d->CreateTexture2D(&t, nullptr, &p));
        return true;
    }
    void drop() { if(p) p->Release(); p = nullptr; }
    ~Tex() { drop(); }
};

static uint32_t pixel(UINT seed, UINT x, UINT y) {
    return 0xff000000u | ((seed * 0x13d57u + x * 0x123u + y * 0x5879u) & 0xffffffu);
}

struct Mapping {
    ID3D11DeviceContext *ctx = nullptr;
    ID3D11Texture2D *tex = nullptr;
    D3D11_MAPPED_SUBRESOURCE view{};
    UINT sub = 0;
    bool open(Device &g, Tex &t, UINT width, UINT subresource = 0, bool read = false) {
        sub = subresource;
        HR(g.c->Map(t.p, sub, read ? D3D11_MAP_READ : D3D11_MAP_WRITE_DISCARD, 0, &view));
        ctx = g.c; tex = t.p; ++maps;
        if(!view.pData || view.RowPitch < width*4) return fail(__LINE__, E_FAIL);
        return true;
    }
    void close() { if(ctx) ctx->Unmap(tex, sub); ctx = nullptr; }
    ~Mapping() { close(); }
    uint32_t *row(UINT y) const {
        return (uint32_t*)((uint8_t*)view.pData + (size_t)y * view.RowPitch);
    }
    void fill(UINT w, UINT h, UINT seed) {
        for(UINT y=0; y<h; ++y) {
            uint32_t *dst = row(y);
            for(UINT x=0; x<w; ++x) dst[x] = pixel(seed,x,y);
        }
    }
};

static bool verify(Device &g, Tex &stage, UINT w, UINT h, UINT seed, UINT sub=0) {
    Mapping m;
    CHECK(m.open(g,stage,w,sub,true));
    for(UINT y=0; y<h; ++y) {
        const uint32_t *row = m.row(y);
        for(UINT x=0; x<w; ++x) {
            if(row[x] != pixel(seed,x,y)) {
                printf("mapstress %s FAIL %s sub=%u xy=%u,%u got=%08x want=%08x\n",
                       CPU,phase,sub,x,y,(unsigned)row[x],(unsigned)pixel(seed,x,y));
                return false;
            }
        }
    }
    ++verified;
    return true;
}

// Release the source after queuing its copy, before any readback wait.
static bool consume(Device &g, Tex &t, UINT w, UINT h, UINT seed) {
    Tex stage;
    CHECK(stage.init(g,w,h,D3D11_USAGE_STAGING));
    g.c->CopyResource(stage.p,t.p);
    t.drop();
    return verify(g,stage,w,h,seed);
}

static bool nested(Device &g, Device &other, bool reverse) {
    Tex a,b;
    Mapping ma,mb;
    CHECK(a.init(g,251,129));
    CHECK(b.init(other,641,363));
    CHECK(ma.open(g,a,251));
    ma.fill(251,129,11);
    CHECK(mb.open(other,b,641));
    if(ma.view.pData == mb.view.pData) return fail(__LINE__,E_FAIL);
    mb.fill(641,363,22);
    if(reverse) {
        mb.close();
        ma.row(128)[250] = pixel(11,250,128);
        ma.close();
    } else {
        ma.close();
        mb.row(362)[640] = pixel(22,640,362);
        mb.close();
    }
    CHECK(consume(g,a,251,129,11));
    return consume(other,b,641,363,22);
}

static bool resize(Device &g, UINT w, UINT h, UINT seed) {
    Tex t;
    Mapping m;
    CHECK(t.init(g,w,h));
    CHECK(m.open(g,t,w));
    m.fill(w,h,seed);
    m.close();
    return consume(g,t,w,h,seed);
}

// Use legal single-subresource dynamic sources. Preserve each earlier discard in
// a distinct mip/array layer of a DEFAULT texture until one final staging copy.
static bool arrayTest(Device &g) {
    constexpr UINT w=517, h=267, levels=3, layers=3;
    Tex target,stage;
    CHECK(target.init(g,w,h,D3D11_USAGE_DEFAULT,levels,layers));
    CHECK(stage.init(g,w,h,D3D11_USAGE_STAGING,levels,layers));
    for(UINT mip=0; mip<levels; ++mip) {
        Tex src;
        CHECK(src.init(g,w>>mip,h>>mip));
        for(UINT layer=0; layer<layers; ++layer) {
            UINT sub = D3D11CalcSubresource(mip,layer,levels);
            Mapping m;
            CHECK(m.open(g,src,w>>mip));
            m.fill(w>>mip,h>>mip,50+sub);
            m.close();
            g.c->CopySubresourceRegion(target.p,sub,0,0,0,src.p,0,nullptr);
        }
    }
    g.c->CopyResource(stage.p,target.p);
    target.drop();
    for(UINT sub=levels*layers; sub-- > 0;)
        CHECK(verify(g,stage,w>>(sub%levels),h>>(sub%levels),50+sub,sub));
    return true;
}

static bool run() {
    Device g;
    CHECK(g.init());
    phase="nested-reverse"; CHECK(nested(g,g,true));
    phase="nested-forward"; CHECK(nested(g,g,false));
    phase="device-overlap";
    {
        Device other;
        CHECK(other.init());
        CHECK(nested(g,other,true));
        Tex a;
        Mapping ma;
        CHECK(a.init(g,191,113));
        CHECK(ma.open(g,a,191));
        ma.fill(191,113,33);
        // The lifetime of another device must not end this Map.
        {
            Device temporary;
            CHECK(temporary.init());
            CHECK(resize(temporary,95,79,34));
        }
        ma.close();
        CHECK(consume(g,a,191,113,33));
    }
    phase="resize";
    CHECK(resize(g,73,37,41));
    CHECK(resize(g,1934,1165,42));
    CHECK(resize(g,101,59,43));
    phase="array"; CHECK(arrayTest(g));
    phase="release";
    for(UINT i=0; i<24; ++i) {
        Tex t;
        Mapping m;
        CHECK(t.init(g,127+i,65));
        CHECK(m.open(g,t,127+i));
        m.fill(127+i,65,70+i);
        m.close();
        t.drop();
    }
    CHECK(resize(g,257,121,99));
    HR(g.d->GetDeviceRemovedReason());
    return true;
}

int main() {
    if(!run()) return 1;
    printf("mapstress %s PASS maps=%u verified=%u paired=3 resize=3 array=9 release=24\n",
           CPU,maps,verified);
    return 0;
}
