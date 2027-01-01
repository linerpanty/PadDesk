// OpenGL's edges: clearing some of the parts of the pixels or some of the window, reading a few pixels back,
// indices that are all restarts, and arrays in memory whose first vertex is not the one that is drawn.
#include <windows.h>

#include <GL/gl.h>
#include <GL/glext.h>
#include <stdio.h>
#include <string.h>

#define NEEDS(X) X(GENBUFFERS, GenBuffers) X(BINDBUFFER, BindBuffer) X(BUFFERDATA, BufferData) X(PRIMITIVERESTARTINDEX, PrimitiveRestartIndex) \
    X(DRAWELEMENTSBASEVERTEX, DrawElementsBaseVertex) \
    X(GENQUERIES, GenQueries) X(BEGINQUERY, BeginQuery) X(ENDQUERY, EndQuery) X(GETQUERYOBJECTUIV, GetQueryObjectuiv) X(DELETEQUERIES, DeleteQueries) \
    X(CREATESHADER, CreateShader) X(SHADERSOURCE, ShaderSource) X(COMPILESHADER, CompileShader) X(CREATEPROGRAM, CreateProgram) \
    X(ATTACHSHADER, AttachShader) X(LINKPROGRAM, LinkProgram) X(USEPROGRAM, UseProgram) X(VERTEXATTRIBPOINTER, VertexAttribPointer) \
    X(ENABLEVERTEXATTRIBARRAY, EnableVertexAttribArray) X(DISABLEVERTEXATTRIBARRAY, DisableVertexAttribArray) \
    X(DELETEPROGRAM, DeleteProgram) X(DELETESHADER, DeleteShader)
#define X(a, b) PFNGL##a##PROC gl##b;
NEEDS(X)
#undef X

static void look(const char* what, int x, int y) {
    BYTE p[4] = {1, 2, 3, 4};
    glReadPixels(x, y, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, p);
    printf("%s: %02x%02x%02x%02x\n", what, p[0], p[1], p[2], p[3]);
}
// Pixels as they were read, a row after the other from the lowest; 11111111 is what was never written.
static void rows(const char* what, const BYTE* p, int w, int h) {
    printf("%s:", what);
    for (int y = 0; y < h; ++y) {
        for (int x = 0; x < w; ++x, p += 4) printf(" %02x%02x%02x%02x", p[0], p[1], p[2], p[3]);
        if (y + 1 < h) printf(" |");
    }
    printf("\n");
}
static void part(float r, float g, float b, int x, int y, int w, int h) {
    glScissor(x, y, w, h), glClearColor(r, g, b, 1), glClear(GL_COLOR_BUFFER_BIT);
}
static void black() { glClearColor(0, 0, 0, 1), glClear(GL_COLOR_BUFFER_BIT); }

// Warm up a 1 MiB stream, then bind two arrays whose last vertex ends exactly there.
static void streaming() {
    const char* vs = "#version 330\nlayout(location=0) in vec4 p; layout(location=1) in vec4 c; out vec4 v; void main(){gl_Position=p;v=c;}";
    const char* fs = "#version 330\nin vec4 v; out vec4 result; void main(){result=v;}";
    GLuint a = glCreateShader(GL_VERTEX_SHADER), b = glCreateShader(GL_FRAGMENT_SHADER), program = glCreateProgram();
    glShaderSource(a, 1, &vs, nullptr), glCompileShader(a);
    glShaderSource(b, 1, &fs, nullptr), glCompileShader(b);
    glAttachShader(program, a), glAttachShader(program, b), glLinkProgram(program), glUseProgram(program);
    static float pos[65536][4], color[65536][4];
    const float tri[3][4] = {{-1, -1, 0, 1}, {3, -1, 0, 1}, {-1, 3, 0, 1}};
    memcpy(pos, tri, sizeof tri), memcpy(pos + 65533, tri, sizeof tri);
    for (auto& c : color) c[1] = c[3] = 1;
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 0, pos), glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 0, color), glEnableVertexAttribArray(1);
    black(), glDrawArrays(GL_TRIANGLES, 0, 3), look("warm stream", 50, 40);
    black(), glDrawArrays(GL_TRIANGLES, 65533, 3), look("two arrays at boundary", 50, 40);

    GLuint q;
    glGenQueries(1, &q);
    for (int i = 0; i < 3; ++i) {
        glBeginQuery(GL_ANY_SAMPLES_PASSED, q);
        if (i == 1) glDrawArrays(GL_TRIANGLES, 0, 3);
        glColorMask(GL_TRUE, GL_FALSE, GL_FALSE, GL_FALSE);
        glClear(GL_COLOR_BUFFER_BIT);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        if (i == 2) glDrawArrays(GL_TRIANGLES, 0, 3);
        glEndQuery(GL_ANY_SAMPLES_PASSED);
        GLuint result = 42;
        glGetQueryObjectuiv(q, GL_QUERY_RESULT, &result);
        printf("masked clear, %s: %u\n", i == 0 ? "no draw" : i == 1 ? "draw before" : "draw after", result);
    }
    glDeleteQueries(1, &q);
    glDisableVertexAttribArray(0), glDisableVertexAttribArray(1);
    glUseProgram(0), glDeleteProgram(program), glDeleteShader(a), glDeleteShader(b);
    printf("streaming: %x\n", glGetError());
}

// The window has 100 x 80 pixels.
static void clears() {
    glClearColor(1, 1, 0, 1), glClear(GL_COLOR_BUFFER_BIT);
    look("yellow", 50, 40);
    glColorMask(GL_TRUE, GL_FALSE, GL_TRUE, GL_TRUE);
    glClearColor(0, 0, 1, 1), glClear(GL_COLOR_BUFFER_BIT);
    look("without green, which stays", 50, 40);
    glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
    glClearColor(1, 0, 0, 1), glClear(GL_COLOR_BUFFER_BIT);
    look("nothing of it", 50, 40);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    black();
    glEnable(GL_SCISSOR_TEST);
    part(1, 0, 0, 10, 10, 20, 10);
    look("inside, the first pixel", 10, 10), look("inside, the last", 29, 19);
    look("left of it", 9, 15), look("right of it", 30, 15), look("below", 15, 9), look("above", 15, 20);
    glColorMask(GL_FALSE, GL_TRUE, GL_FALSE, GL_FALSE);
    part(1, 1, 1, 20, 15, 30, 10);
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    look("green only, on red", 25, 17), look("green only, on black", 45, 20), look("beside both", 50, 20), look("red as it was", 15, 12);
    part(0, 0, 1, 90, 70, 50, 50);
    look("over the corner", 99, 79), look("before it", 89, 79);
    part(1, 1, 1, 200, 200, 10, 10);
    glDisable(GL_SCISSOR_TEST);
    look("outside of all", 99, 79);
    printf("clears: %x\n", glGetError());
}

static void reads() {
    black();
    glEnable(GL_SCISSOR_TEST);
    part(1, 0, 0, 0, 0, 2, 1), part(0, 1, 0, 2, 0, 1, 1), part(0, 0, 1, 0, 1, 3, 1), part(1, 1, 1, 99, 79, 1, 1), part(1, 0, 1, 40, 30, 1, 1);
    glDisable(GL_SCISSOR_TEST);
    BYTE p[4 * 16];
    memset(p, 0x11, sizeof p), glReadPixels(2, 0, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, p), rows("one pixel", p, 2, 1);
    memset(p, 0x11, sizeof p), glReadPixels(40, 30, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, p), rows("one in the middle", p, 1, 1);
    memset(p, 0x11, sizeof p), glReadPixels(0, 0, 3, 2, GL_RGBA, GL_UNSIGNED_BYTE, p), rows("three by two", p, 3, 2);
    memset(p, 0x11, sizeof p), glReadPixels(1, 0, 3, 2, GL_RGBA, GL_UNSIGNED_BYTE, p), rows("one to the right", p, 3, 2);
    memset(p, 0x11, sizeof p), glReadPixels(-1, -1, 3, 2, GL_RGBA, GL_UNSIGNED_BYTE, p), rows("from before the corner", p, 3, 2);
    memset(p, 0x11, sizeof p), glReadPixels(98, 79, 3, 2, GL_RGBA, GL_UNSIGNED_BYTE, p), rows("over the last corner", p, 3, 2);
    memset(p, 0x11, sizeof p), glReadPixels(100, 0, 2, 2, GL_RGBA, GL_UNSIGNED_BYTE, p), rows("beside the window", p, 2, 2);
    memset(p, 0x11, sizeof p), glReadPixels(39, 29, 3, 3, GL_BGRA, GL_UNSIGNED_BYTE, p), rows("around the middle, blue first", p, 3, 3);
    static BYTE all[100 * 80 * 4];
    glReadPixels(0, 0, 100, 80, GL_RGBA, GL_UNSIGNED_BYTE, all);
    int lit = 0;
    for (int i = 0; i < 100 * 80; ++i) lit += all[i * 4] || all[i * 4 + 1] || all[i * 4 + 2];
    printf("all of it: %d not black, the last %02x%02x%02x\n", lit, all[(79 * 100 + 99) * 4], all[(79 * 100 + 99) * 4 + 1], all[(79 * 100 + 99) * 4 + 2]);
    printf("reads: %x\n", glGetError());
}

static void draws() {
    // A triangle over all of the window: its vertices are the numbers 0 to 2 here, and 3 to 5 are nowhere.
    static const float corners[] = {-1, -1, 3, -1, -1, 3, 5, 5, 5, 5, 5, 5};
    GLuint b;
    glGenBuffers(1, &b), glBindBuffer(GL_ARRAY_BUFFER, b), glBufferData(GL_ARRAY_BUFFER, sizeof corners, corners, GL_STATIC_DRAW);
    glEnableClientState(GL_VERTEX_ARRAY), glVertexPointer(2, GL_FLOAT, 0, nullptr);
    glEnable(GL_PRIMITIVE_RESTART), glPrimitiveRestartIndex(0xFFFF);
    const WORD none[] = {0xFFFF, 0xFFFF, 0xFFFF}, some[] = {0xFFFF, 0, 1, 2, 0xFFFF, 0xFFFF}, end[] = {0, 1, 0xFFFF, 0, 1, 2};
    black(), glColor3f(1, 0, 0), glDrawElements(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, none);
    look("restarts only", 50, 40);
    glDrawElements(GL_POINTS, 3, GL_UNSIGNED_SHORT, none), glDrawElements(GL_TRIANGLE_STRIP, 3, GL_UNSIGNED_SHORT, none), glDrawElements(GL_TRIANGLE_FAN, 3, GL_UNSIGNED_SHORT, none);
    look("as points, a strip and a fan", 50, 40);
    GLuint e;
    glGenBuffers(1, &e), glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, e), glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof none, none, GL_STATIC_DRAW);
    glDrawElements(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, nullptr);
    look("from a buffer", 50, 40);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    glColor3f(0, 1, 0), glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, some);
    look("a triangle between restarts", 50, 40);
    black(), glColor3f(0, 0, 1), glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, end);
    look("two indices, a restart, a triangle", 50, 40);
    glDisable(GL_PRIMITIVE_RESTART);
    printf("restarts: %x\n", glGetError());

    // Arrays in memory. The vertices before the first that is drawn are nowhere.
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    static float close_by[(4 + 3) * 2], far_off[(200000 + 3) * 2], wide[(7 + 3) * 5];
    for (float& v : close_by) v = 5;
    for (float& v : far_off) v = 5;
    for (float& v : wide) v = 5;
    memcpy(close_by + 4 * 2, corners, 6 * sizeof(float)), memcpy(far_off + 200000 * 2, corners, 6 * sizeof(float));
    for (int i = 0; i < 3; ++i) memcpy(wide + (7 + i) * 5, corners + i * 2, 2 * sizeof(float));
    glVertexPointer(2, GL_FLOAT, 0, close_by);
    black(), glColor3f(1, 0, 0), glDrawArrays(GL_TRIANGLES, 4, 3);
    look("from the fifth vertex", 50, 40);
    black(), glColor3f(1, 1, 0), glDrawArrays(GL_TRIANGLES, 0, 3);
    look("the first ones are nowhere", 50, 40);
    glVertexPointer(2, GL_FLOAT, 0, far_off);
    black(), glColor3f(0, 1, 0), glDrawArrays(GL_TRIANGLES, 200000, 3);
    look("from far in the array", 50, 40);
    glVertexPointer(2, GL_FLOAT, 5 * sizeof(float), wide);
    black(), glColor3f(0, 0, 1), glDrawArrays(GL_TRIANGLES, 7, 3);
    look("with room between the vertices", 50, 40);
    black(), glColor3f(1, 0, 1), glDrawArrays(GL_TRIANGLE_FAN, 7, 3);
    look("as a fan", 50, 40);
    const BYTE high[] = {7, 8, 9};
    black(), glColor3f(0, 1, 1), glDrawElements(GL_TRIANGLES, 3, GL_UNSIGNED_BYTE, high);
    look("by indices from 7", 50, 40);
    const WORD higher[] = {17, 18, 19};
    black(), glColor3f(1, 1, 1), glDrawElementsBaseVertex(GL_TRIANGLES, 3, GL_UNSIGNED_SHORT, higher, -10);
    look("by indices from 17 and 10 less", 50, 40);
    // Doubles are turned into floats, which is another way through the driver.
    static double exact[(6 + 3) * 2];
    for (double& v : exact) v = 5;
    for (int i = 0; i < 6; ++i) exact[6 * 2 + i] = corners[i];
    glVertexPointer(2, GL_DOUBLE, 0, exact);
    black(), glColor3f(1, 0, 0), glDrawArrays(GL_TRIANGLES, 6, 3);
    look("doubles from the seventh", 50, 40);
    glDisableClientState(GL_VERTEX_ARRAY);
    printf("arrays: %x\n", glGetError());
}

int main() {
    setvbuf(stdout, nullptr, _IONBF, 0);
    WNDCLASSA c = {};
    c.lpfnWndProc = DefWindowProcA, c.hInstance = GetModuleHandleA(nullptr), c.lpszClassName = "edges", c.style = CS_OWNDC;
    RegisterClassA(&c);
    HWND w = CreateWindowA("edges", "edges", WS_POPUP | WS_VISIBLE, 0, 0, 100, 80, nullptr, nullptr, c.hInstance, nullptr);
    HDC dc = GetDC(w);
    PIXELFORMATDESCRIPTOR p = {sizeof p, 1, PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER, PFD_TYPE_RGBA, 32};
    p.cDepthBits = 24, p.cStencilBits = 8;
    SetPixelFormat(dc, ChoosePixelFormat(dc, &p), &p);
    HGLRC r = wglCreateContext(dc);
    if (!wglMakeCurrent(dc, r)) return printf("no OpenGL: %lu\n", GetLastError()), 1;
#define X(a, b) if (!(gl##b = (PFNGL##a##PROC)wglGetProcAddress("gl" #b))) return printf("no gl%s\n", #b), 1;
    NEEDS(X)
#undef X
    int size[4];
    glGetIntegerv(GL_VIEWPORT, size);
    printf("viewport: %d %d %d %d\n", size[0], size[1], size[2], size[3]);
    streaming(), clears(), reads(), draws();
    printf("end: %x\n", glGetError());
    wglMakeCurrent(nullptr, nullptr), wglDeleteContext(r);
}
