// Direct3D 9: two levels of one texture locked at a time, and a vertex shader that gives a pixel shader more values of the
// seldom used kinds (normals, tangents, further colors) than the driver once had registers for.
#include <windows.h>
#include <d3d9.h>
#include <d3dcompiler.h>
#include <cstdio>
#include <cstring>
#include <cstdlib>
static IDirect3DDevice9* d;
static const int S = 64;
#define T(x)                                             \
    do {                                                 \
        HRESULT h_ = (x);                                \
        if (FAILED(h_)) printf("  %s: %08lx\n", #x, h_); \
    } while (0)

// The pixel in the middle of what was drawn, as 0xRRGGBB.
static DWORD middle() {
    IDirect3DSurface9 *b = 0, *m = 0;
    DWORD c = 0xDEAD00;
    T(d->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &b));
    T(d->CreateOffscreenPlainSurface(S, S, D3DFMT_X8R8G8B8, D3DPOOL_SYSTEMMEM, &m, 0));
    if (b && m) {
        T(d->GetRenderTargetData(b, m));
        D3DLOCKED_RECT r{};
        T(m->LockRect(&r, 0, D3DLOCK_READONLY));
        if (r.pBits) c = *(DWORD*)((BYTE*)r.pBits + S / 2 * r.Pitch + S / 2 * 4) & 0xFFFFFF;
        m->UnlockRect();
    }
    if (m) m->Release();
    if (b) b->Release();
    return c;
}
static bool near_to(DWORD a, DWORD b) {
    for (int i = 0; i < 24; i += 8)
        if (abs(int(a >> i & 255) - int(b >> i & 255)) > 3) return false;
    return true;
}
static void fill(IDirect3DTexture9* t, int level, int n, DWORD c, DWORD flags) {
    D3DLOCKED_RECT r{};
    T(t->LockRect(level, &r, 0, flags));
    for (int y = 0; r.pBits && y < n; ++y)
        for (int x = 0; x < n; ++x) ((DWORD*)((BYTE*)r.pBits + y * r.Pitch))[x] = c;
    T(t->UnlockRect(level));
}

static void locks() {
    const DWORD first = 0xFF2040C0, second = 0xFF806020, written = 0xFFC08040;
    IDirect3DTexture9* t = 0;
    // Only a dynamic texture's levels are locked in the driver: a managed one's are in the runtime's memory.
    T(d->CreateTexture(8, 8, 2, D3DUSAGE_DYNAMIC, D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &t, 0));
    if (!t) return (void)puts("locks: no texture");
    fill(t, 0, 8, first, 0);
    fill(t, 1, 4, second, 0);
    // Both levels at a time: the first to write to, the second only to read.
    D3DLOCKED_RECT a{}, b{};
    T(t->LockRect(0, &a, 0, 0));
    T(t->LockRect(1, &b, 0, D3DLOCK_READONLY));
    DWORD was = b.pBits ? *(DWORD*)b.pBits : 0;
    for (int y = 0; a.pBits && y < 8; ++y)
        for (int x = 0; x < 8; ++x) ((DWORD*)((BYTE*)a.pBits + y * a.Pitch))[x] = written;
    T(t->UnlockRect(0));
    T(t->UnlockRect(1));
    // What the GPU has of the first level: what the program's memory has would not tell.
    T(d->Clear(0, 0, D3DCLEAR_TARGET, 0xFF000000, 1, 0));
    T(d->BeginScene());
    d->SetVertexShader(0);
    d->SetPixelShader(0);
    d->SetTexture(0, t);
    d->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
    d->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
    d->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
    d->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
    d->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_POINT);
    d->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_POINT);
    d->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_NONE);
    struct V { float x, y, z, w, u, v; };
    const float e = float(S);
    const V v[] = {{0, 0, .5f, 1, 0, 0}, {e, 0, .5f, 1, 1, 0}, {0, e, .5f, 1, 0, 1}, {e, e, .5f, 1, 1, 1}};
    d->SetFVF(D3DFVF_XYZRHW | D3DFVF_TEX1);
    T(d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof *v));
    T(d->EndScene());
    const DWORD got = middle();
    d->SetTexture(0, 0);
    t->Release();
    if (near_to(got, written & 0xFFFFFF) && was == second) puts("locks ok");
    else printf("locks: level 0 is %06lx, not %06lx (before: %06lx); level 1 read %08lx, not %08lx\n", got, written & 0xFFFFFF, first & 0xFFFFFF, was, second);
}

static ID3DBlob* compile(const char* s, const char* model) {
    ID3DBlob *b = 0, *e = 0;
    if (FAILED(D3DCompile(s, strlen(s), 0, 0, 0, "m", model, 0, 0, &b, &e))) printf("  %s: %s\n", model, e ? (char*)e->GetBufferPointer() : "?");
    return b;
}
static void links() {
    static const char* const kNames[10] = {"NORMAL0", "NORMAL1", "TANGENT0", "TANGENT1", "BINORMAL0", "BINORMAL1", "COLOR2", "COLOR3", "BLENDWEIGHT0", "BLENDINDICES0"};
    static const char kBetween[] =
        "struct B{float4 a:NORMAL0;float4 b:NORMAL1;float4 c:TANGENT0;float4 e:TANGENT1;float4 f:BINORMAL0;float4 g:BINORMAL1;"
        "float4 h:COLOR2;float4 i:COLOR3;float4 j:BLENDWEIGHT0;float4 l:BLENDINDICES0;};float4 k[10]:register(c0);";
    char vs[1024], ps[1024];
    snprintf(vs, sizeof vs, "%sB m(float4 p:POSITION,out float4 q:POSITION){B o;q=p;o.a=k[0];o.b=k[1];o.c=k[2];o.e=k[3];o.f=k[4];o.g=k[5];"
                            "o.h=k[6];o.i=k[7];o.j=k[8];o.l=k[9];return o;}", kBetween);
    snprintf(ps, sizeof ps, "%sfloat4 m(B i):COLOR{return i.a*k[0]+i.b*k[1]+i.c*k[2]+i.e*k[3]+i.f*k[4]+i.g*k[5]+i.h*k[6]+i.i*k[7]+i.j*k[8]+i.l*k[9];}", kBetween);
    ID3DBlob *vb = compile(vs, "vs_3_0"), *pb = compile(ps, "ps_3_0");
    IDirect3DVertexShader9* v = 0;
    IDirect3DPixelShader9* p = 0;
    if (vb) T(d->CreateVertexShader((DWORD*)vb->GetBufferPointer(), &v));
    if (pb) T(d->CreatePixelShader((DWORD*)pb->GetBufferPointer(), &p));
    if (!v || !p) return (void)puts("links: no shaders");
    // Each value has a color of its own, none of whose parts is 0.
    float values[10][4], only[10][4];
    DWORD want[10];
    for (int i = 0; i < 10; ++i) {
        const int r = 40 + i * 20, g = 230 - i * 20, b = 100 + (i % 3) * 50;
        values[i][0] = r / 255.f, values[i][1] = g / 255.f, values[i][2] = b / 255.f, values[i][3] = 1;
        want[i] = DWORD(r << 16 | g << 8 | b);
    }
    d->SetVertexShader(v);
    d->SetPixelShader(p);
    T(d->SetVertexShaderConstantF(0, values[0], 10));
    d->SetFVF(D3DFVF_XYZ);
    const float corners[] = {-1, 1, .5f, 1, 1, .5f, -1, -1, .5f, 1, -1, .5f};
    int good = 0;
    for (int i = 0; i < 10; ++i) {
        // The pixel shader shows one of the ten at a time.
        memset(only, 0, sizeof only);
        for (int k = 0; k < 4; ++k) only[i][k] = 1;
        T(d->SetPixelShaderConstantF(0, only[0], 10));
        T(d->Clear(0, 0, D3DCLEAR_TARGET, 0xFF000000, 1, 0));
        T(d->BeginScene());
        T(d->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, corners, 12));
        T(d->EndScene());
        const DWORD got = middle();
        if (near_to(got, want[i])) ++good;
        else printf("links: %s arrives as %06lx, not %06lx\n", kNames[i], got, want[i]);
    }
    d->SetVertexShader(0);
    d->SetPixelShader(0);
    v->Release();
    p->Release();
    if (good == 10) puts("links ok");
}

int main() {
    setbuf(stdout, 0);
    HWND w = CreateWindowA("static", "dx9 locks", WS_OVERLAPPEDWINDOW | WS_VISIBLE, 40, 40, 200, 200, 0, 0, 0, 0);
    IDirect3D9* d3d = Direct3DCreate9(D3D_SDK_VERSION);
    if (!d3d) return puts("no Direct3D 9"), 1;
    D3DPRESENT_PARAMETERS pp{};
    pp.Windowed = 1;
    pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    pp.BackBufferFormat = D3DFMT_X8R8G8B8;
    pp.BackBufferWidth = pp.BackBufferHeight = S;
    pp.hDeviceWindow = w;
    HRESULT h = d3d->CreateDevice(0, D3DDEVTYPE_HAL, w, D3DCREATE_HARDWARE_VERTEXPROCESSING, &pp, &d);
    if (FAILED(h)) h = d3d->CreateDevice(0, D3DDEVTYPE_HAL, w, D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp, &d);
    if (FAILED(h)) return printf("no device: %08lx\n", h), 1;
    d->SetRenderState(D3DRS_LIGHTING, 0);
    d->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
    d->SetRenderState(D3DRS_ZENABLE, 0);
    locks();
    links();
    return 0;
}
