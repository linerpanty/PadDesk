// Windows shares little-endian BGRX pixels. Android's opaque RGBA_8888 bitmap
// can receive them directly, without allocating an array as large as the desktop.
#include <android/bitmap.h>
#include <jni.h>
#include <cstdint>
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
