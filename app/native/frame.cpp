// Windows shares little-endian BGRX pixels. Android's opaque RGBA_8888 bitmap
// can receive them directly, without allocating an array as large as the desktop.
#include <android/bitmap.h>
#include <android/hardware_buffer.h>
#include <android/native_window_jni.h>
#include <android/surface_control.h>
#include <jni.h>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <utility>
#include <unistd.h>
#if defined(__aarch64__)
#include <arm_neon.h>
#endif

namespace {
void convert(const uint8_t* src, uint8_t* dst, int width) {
#if defined(__aarch64__)
    // ARM64 Advanced SIMD is available on all supported tablet SoCs.
    const uint8x16_t swap = {2,1,0,3, 6,5,4,7, 10,9,8,11, 14,13,12,15};
    // BGRX is the fully composited desktop, not a transparent layer.
    // Filtered GPU draws may still sample the alpha byte of an opaque bitmap.
    // Leaving X=0 would add the patch's RGB to the background on those paths.
    const uint8x16_t opaque = vreinterpretq_u8_u32(vdupq_n_u32(0xff000000u));
    for (; width >= 4; width -= 4, src += 16, dst += 16)
        vst1q_u8(dst, vorrq_u8(vqtbl1q_u8(vld1q_u8(src), swap), opaque));
#endif
    for (; width; --width, src += 4, dst += 4) {
        dst[0] = src[2];
        dst[1] = src[1];
        dst[2] = src[0];
        dst[3] = 0xff;
    }
}
}

extern "C" JNIEXPORT jboolean JNICALL Java_com_pocketnt_app_FramePixels_transfer(
        JNIEnv* env, jclass, jobject bitmap, jobject buffer, jint stride,
        jint x, jint y, jint width, jint height) {
    if (!bitmap || !buffer || x < 0 || y < 0 || width <= 0 || height <= 0 || stride <= 0) return JNI_FALSE;
    const int64_t right = int64_t(x) + width, bottom = int64_t(y) + height;
    AndroidBitmapInfo info{};
    if (AndroidBitmap_getInfo(env, bitmap, &info) != ANDROID_BITMAP_RESULT_SUCCESS ||
        info.format != ANDROID_BITMAP_FORMAT_RGBA_8888 || right > info.width || bottom > info.height ||
        right > stride || right * 4 > info.stride) return JNI_FALSE;
    const jlong bytes = env->GetDirectBufferCapacity(buffer);  // ByteBuffer, starting after the shared header
    if (bytes < 0 || (bottom - 1) * stride + right > bytes / 4) return JNI_FALSE;
    const auto* src = static_cast<const uint8_t*>(env->GetDirectBufferAddress(buffer));
    void* pixels = nullptr;
    if (!src || AndroidBitmap_lockPixels(env, bitmap, &pixels) != ANDROID_BITMAP_RESULT_SUCCESS) return JNI_FALSE;
    for (int row = 0; row < height; ++row) {
        size_t line = size_t(y) + row;
        convert(src + 4 * (line * stride + x),
                static_cast<uint8_t*>(pixels) + line * info.stride + 4 * size_t(x), width);
    }
    return AndroidBitmap_unlockPixels(env, bitmap) == ANDROID_BITMAP_RESULT_SUCCESS;
}

// The same pixels, written straight into buffers that Android shows as they are: the view is not drawn again,
// and no bitmap is uploaded as a texture. The buffers are our own, a few that take turns, so that each is brought up to
// date from the shared frame with just what changed since it was shown last. (A Surface's own lock copies what it
// lacks from the buffer shown before, which took longer than all the rest here.)
namespace {
struct Box {
    int l = 0, t = 0, r = 0, b = 0;
    bool empty() const { return l >= r || t >= b; }
    long area() const { return empty() ? 0 : long(r - l) * (b - t); }
    void add(const Box& o) {
        if (o.empty()) return;
        if (empty()) { *this = o; return; }
        if (o.l < l) l = o.l;
        if (o.t < t) t = o.t;
        if (o.r > r) r = o.r;
        if (o.b > b) b = o.b;
    }
};

struct Slot {
    AHardwareBuffer* buffer = nullptr;
    Box stale;          // what the shared frame has newer than this buffer
    bool out = false;   // given to Android, which shows it or will
    uint64_t sent = 0;  // the number of that time
    int idle = -1;      // a fence: until it signals, the display still reads this buffer
};

struct Target {
    ANativeWindow* window = nullptr;
    ASurfaceControl* layer = nullptr;
    std::mutex mu;
    std::condition_variable back;
    Slot slots[4];
    int width = 0, height = 0;
    uint64_t sends = 0;
    uint64_t submitted = 0;  // last submitted buffer in this size, not a failed attempt
    int waited = 0;  // answers of Android that are still to come
    bool closed = false;
    // Where the frame is in the view's Surface, and the part of that Surface it may cover: as the view zooms and moves it.
    bool placed = false, any = false;
    float left = 0, top = 0, right = 0, bottom = 0;
    int clip_l = 0, clip_t = 0, clip_r = 0, clip_b = 0;
};

struct Sent {
    Target* target;
    uint64_t previous;
};

// With the lock. The layer shows the part of the frame that is within the clip, as large as the view has it.
void put(Target* t, ASurfaceTransaction* change) {
    if (!t->placed || t->width <= 0 || t->height <= 0) {
        const ARect from{0, 0, t->width, t->height}, to{0, 0, ANativeWindow_getWidth(t->window), ANativeWindow_getHeight(t->window)};
        ASurfaceTransaction_setGeometry(change, t->layer, from, to, ANATIVEWINDOW_TRANSFORM_IDENTITY);
        ASurfaceTransaction_setVisibility(change, t->layer, ASURFACE_TRANSACTION_VISIBILITY_SHOW);
        return;
    }
    const float l = t->left > t->clip_l ? t->left : float(t->clip_l), u = t->top > t->clip_t ? t->top : float(t->clip_t);
    const float r = t->right < t->clip_r ? t->right : float(t->clip_r), d = t->bottom < t->clip_b ? t->bottom : float(t->clip_b);
    const float across = t->width / (t->right - t->left), down = t->height / (t->bottom - t->top);
    ARect to{int(l + .5f), int(u + .5f), int(r + .5f), int(d + .5f)};
    ARect from{int((l - t->left) * across + .5f), int((u - t->top) * down + .5f),
               int((r - t->left) * across + .5f), int((d - t->top) * down + .5f)};
    if (from.right > t->width) from.right = t->width;
    if (from.bottom > t->height) from.bottom = t->height;
    if (l >= r || u >= d || to.left >= to.right || to.top >= to.bottom || from.left >= from.right || from.top >= from.bottom) {
        ASurfaceTransaction_setVisibility(change, t->layer, ASURFACE_TRANSACTION_VISIBILITY_HIDE);
        return;
    }
    ASurfaceTransaction_setGeometry(change, t->layer, from, to, ANATIVEWINDOW_TRANSFORM_IDENTITY);
    ASurfaceTransaction_setVisibility(change, t->layer, ASURFACE_TRANSACTION_VISIBILITY_SHOW);
}

void drop(Slot& s) {
    if (s.buffer) AHardwareBuffer_release(s.buffer);
    if (s.idle >= 0) close(s.idle);
    s = Slot{};
}

// Each completion returns a fence only for the preceding submitted buffer on this layer.
// Other callbacks may still be in flight. Never recycle their buffers or overwrite their fences.
void shown(void* context, ASurfaceTransactionStats* stats) {
    Sent* sent = static_cast<Sent*>(context);
    Target* t = sent->target;
    bool last = false;
    {
        std::lock_guard<std::mutex> lock(t->mu);
        int fence = t->closed ? -1 : ASurfaceTransactionStats_getPreviousReleaseFenceFd(stats, t->layer);
        for (Slot& s : t->slots) {
            if (!s.out || s.sent != sent->previous) continue;
            s.out = false;
            s.idle = std::exchange(fence, -1);
            break;
        }
        if (fence >= 0) close(fence);  // first submission, or the old size has already been retired
        // close() may delete the last target as soon as we unlock.
        t->back.notify_all();
        last = --t->waited == 0 && t->closed;
    }
    delete sent;
    if (last) delete t;
}
}

extern "C" JNIEXPORT jlong JNICALL Java_com_pocketnt_app_FramePixels_open(JNIEnv* env, jclass, jobject surface) {
    if (!surface) return 0;
    ANativeWindow* window = ANativeWindow_fromSurface(env, surface);
    if (!window) return 0;
    ASurfaceControl* layer = ASurfaceControl_createFromWindow(window, "PadDesk frame");
    if (!layer) {
        ANativeWindow_release(window);
        return 0;
    }
    Target* t = new Target;
    t->window = window;
    t->layer = layer;
    return reinterpret_cast<jlong>(t);
}

extern "C" JNIEXPORT void JNICALL Java_com_pocketnt_app_FramePixels_close(JNIEnv*, jclass, jlong target) {
    Target* t = reinterpret_cast<Target*>(target);
    if (!t) return;
    bool last;
    {
        std::lock_guard<std::mutex> lock(t->mu);
        t->closed = true;
        for (Slot& s : t->slots) drop(s);
        // Taken out of the view's Surface, or it would stay there with its last picture, perhaps over the next one.
        ASurfaceTransaction* away = ASurfaceTransaction_create();
        ASurfaceTransaction_setVisibility(away, t->layer, ASURFACE_TRANSACTION_VISIBILITY_HIDE);
        ASurfaceTransaction_reparent(away, t->layer, nullptr);
        ASurfaceTransaction_apply(away);
        ASurfaceTransaction_delete(away);
        ASurfaceControl_release(t->layer);
        ANativeWindow_release(t->window);
        t->layer = nullptr;
        t->window = nullptr;
        last = t->waited == 0;
    }
    if (last) delete t;
}

// The view has the frame in this rectangle of its Surface now, and only the clip is the view's own to show it in.
extern "C" JNIEXPORT void JNICALL Java_com_pocketnt_app_FramePixels_place(
        JNIEnv*, jclass, jlong target, jfloat left, jfloat top, jfloat right, jfloat bottom,
        jint clip_l, jint clip_t, jint clip_r, jint clip_b) {
    Target* t = reinterpret_cast<Target*>(target);
    if (!t || !(right > left) || !(bottom > top)) return;
    std::lock_guard<std::mutex> lock(t->mu);
    if (t->closed) return;
    t->placed = true;
    t->left = left, t->top = top, t->right = right, t->bottom = bottom;
    t->clip_l = clip_l, t->clip_t = clip_t, t->clip_r = clip_r, t->clip_b = clip_b;
    if (!t->any) return;  // with its first picture
    ASurfaceTransaction* change = ASurfaceTransaction_create();
    put(t, change);
    ASurfaceTransaction_apply(change);
    ASurfaceTransaction_delete(change);
}

// The frame is frame_w by frame_h, of which the rectangle changed since the last call.
extern "C" JNIEXPORT jboolean JNICALL Java_com_pocketnt_app_FramePixels_post(
        JNIEnv* env, jclass, jlong target, jobject buffer, jint stride, jint frame_w, jint frame_h,
        jint x, jint y, jint width, jint height) {
    Target* t = reinterpret_cast<Target*>(target);
    if (!t || !buffer || x < 0 || y < 0 || width <= 0 || height <= 0 || stride <= 0 || frame_w <= 0 || frame_h <= 0 ||
        frame_w > stride || width > frame_w - x || height > frame_h - y) return JNI_FALSE;
    const jlong bytes = env->GetDirectBufferCapacity(buffer);
    if (bytes < 0 || (int64_t(frame_h) - 1) * stride + frame_w > bytes / 4) return JNI_FALSE;
    const auto* src = static_cast<const uint8_t*>(env->GetDirectBufferAddress(buffer));
    if (!src) return JNI_FALSE;

    const Box all{0, 0, frame_w, frame_h}, changed{x, y, x + width, y + height};
    Slot* slot = nullptr;
    Box todo;
    int fence = -1;
    uint64_t number = 0;
    {
        std::unique_lock<std::mutex> lock(t->mu);
        if (t->closed) return JNI_FALSE;
        if (t->width != frame_w || t->height != frame_h) {
            for (Slot& s : t->slots) drop(s);  // Android keeps the one it shows for itself
            t->submitted = 0;  // keep sends monotonic so old callbacks cannot match new buffers
            t->width = frame_w;
            t->height = frame_h;
        }
        for (Slot& s : t->slots)
            if (s.buffer) s.stale.add(changed);
        auto free_one = [&]() -> Slot* {
            Slot* best = nullptr;
            long least = 0;
            for (Slot& s : t->slots) {
                if (s.out) continue;
                const long area = s.buffer ? s.stale.area() : all.area() + 1;
                if (!best || area < least) best = &s, least = area;
            }
            return best;
        };
        // All are out only if Android does not show them as fast as they come. Not for long: the host waits for this.
        if (!t->back.wait_for(lock, std::chrono::milliseconds(100), [&] { return t->closed || free_one(); }) || t->closed)
            return JNI_FALSE;
        slot = free_one();
        if (!slot->buffer) {
            AHardwareBuffer_Desc want{};
            want.width = uint32_t(frame_w);
            want.height = uint32_t(frame_h);
            want.layers = 1;
            want.format = AHARDWAREBUFFER_FORMAT_R8G8B8X8_UNORM;
            want.usage = AHARDWAREBUFFER_USAGE_CPU_WRITE_OFTEN | AHARDWAREBUFFER_USAGE_GPU_SAMPLED_IMAGE |
                         AHARDWAREBUFFER_USAGE_COMPOSER_OVERLAY;
            if (AHardwareBuffer_allocate(&want, &slot->buffer) != 0) {
                slot->buffer = nullptr;
                return JNI_FALSE;
            }
            slot->stale = all;
        }
        todo = slot->stale;
        fence = std::exchange(slot->idle, -1);
        slot->stale = Box{};
        slot->out = true;
        slot->sent = number = ++t->sends;
        ++t->waited;
    }
    // Only this thread writes to a slot that is out, and only the answer above takes it back: no lock while copying.
    AHardwareBuffer_Desc has{};
    AHardwareBuffer_describe(slot->buffer, &has);
    ARect part{todo.l, todo.t, todo.r, todo.b};
    void* bits = nullptr;
    int written = -1;
    bool ok = has.stride >= uint32_t(frame_w);
    if (ok) {
        ok = AHardwareBuffer_lock(slot->buffer, AHARDWAREBUFFER_USAGE_CPU_WRITE_OFTEN, fence, &part, &bits) == 0 && bits;
    } else if (fence >= 0) {
        close(fence);
    }
    if (ok) {
        for (int row = todo.t; row < todo.b; ++row)
            convert(src + 4 * (size_t(row) * stride + todo.l),
                    static_cast<uint8_t*>(bits) + 4 * (size_t(row) * has.stride + todo.l), todo.r - todo.l);
        ok = AHardwareBuffer_unlock(slot->buffer, &written) == 0;
    }
    std::unique_lock<std::mutex> lock(t->mu);
    if (!ok || t->closed) {
        if (written >= 0) close(written);
        if (!t->closed) {
            slot->out = false;
            slot->stale = all;
        }
        const bool last = --t->waited == 0 && t->closed;
        lock.unlock();
        if (last) delete t;
        return JNI_FALSE;
    }
    const ARect damage{x, y, x + width, y + height};
    ASurfaceTransaction* change = ASurfaceTransaction_create();
    ASurfaceTransaction_setBuffer(change, t->layer, slot->buffer, written);
    put(t, change);
    t->any = true;
    ASurfaceTransaction_setBufferTransparency(change, t->layer, ASURFACE_TRANSACTION_TRANSPARENCY_OPAQUE);
    ASurfaceTransaction_setDamageRegion(change, t->layer, &damage, 1);
    ASurfaceTransaction_setOnComplete(change, new Sent{t, t->submitted}, shown);
    ASurfaceTransaction_apply(change);
    t->submitted = number;
    ASurfaceTransaction_delete(change);
    return JNI_TRUE;
}
