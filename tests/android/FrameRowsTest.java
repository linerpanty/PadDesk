package com.pocketnt.app;

import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.IntBuffer;
import java.util.Arrays;

/** Run on the host JVM with assertions enabled. */
public final class FrameRowsTest {
    private static IntBuffer frame(int stride, int height) {
        ByteBuffer memory = ByteBuffer.allocateDirect(4096 + stride * height * 4);
        memory.position(4096);
        IntBuffer rows = memory.slice().order(ByteOrder.LITTLE_ENDIAN).asIntBuffer();
        for (int i = 0; i < rows.capacity(); i++) rows.put(i, 0x80123456 + i);
        return rows.asReadOnlyBuffer();
    }

    private static int[] check(IntBuffer src, int stride, int x, int y, int w, int h, int[] scratch) {
        Arrays.fill(scratch, -1);
        int[] pixels = FrameRows.copy(src, stride, x, y, w, h, scratch);
        assert (pixels == scratch) == (scratch.length >= w * h);
        assert src.position() == (y + h - 1) * stride + x + w;
        for (int j = 0; j < h; j++)
            for (int i = 0; i < w; i++)
                assert pixels[j * w + i] == src.get((y + j) * stride + x + i);
        for (int i = w * h; i < pixels.length; i++) assert pixels[i] == -1;
        return pixels;
    }

    private static void invalid(long bytes, int... header) {
        try {
            FrameRows.mappedBytes(header, bytes);
            throw new AssertionError("Accepted an invalid mapping " + Arrays.toString(header));
        } catch (IOException expected) {
            // Reject before creating the mapped byte buffer or any bitmap.
        }
    }

    private static void checkBatches(IntBuffer src, int stride, int x, int y, int w, int h) {
        int batch = FrameRows.rowsPerBatch(w);
        assert batch >= 1 && w * batch <= Math.max(65536, w);
        int[] scratch = new int[0];
        for (int offset = 0; offset < h; offset += batch) {
            int count = Math.min(batch, h - offset);
            scratch = check(src, stride, x, y + offset, w, count, scratch);
            assert scratch.length == w * Math.min(batch, h);
        }
        assert src.position() == (y + h - 1) * stride + x + w;
    }

    public static void main(String[] args) throws IOException {
        int bytes = 4096 + 3008 * 1880 * 4;
        assert FrameRows.mappedBytes(new int[]{3008, 1880, 12032, 4096}, bytes) == bytes;
        assert FrameRows.mappedBytes(new int[]{3008, 1880, 12032, 4096, 0}, bytes) == bytes;
        assert FrameRows.mappedBytes(new int[]{3008, 1880, 12032, 4096, 1}, bytes) == bytes;
        assert FrameRows.mappedBytes(new int[]{13, 2, 64, 0, 1}, 256) == 128;
        invalid(bytes - 1, 3008, 1880, 12032, 4096, 1);
        invalid(bytes, 1, 1, 4);
        invalid(bytes, 1, 1, 4, 0, -1);
        invalid(bytes, 1, 1, 4, 0, 2);
        invalid(bytes, 1, 1, 4, 0, 1, 0);
        invalid(bytes, 0, 4, 16, 0);
        invalid(bytes, 4, -1, 16, 0);
        invalid(bytes, 4, 4, 12, 0);
        invalid(bytes, 4, 4, 17, 0);
        invalid(bytes, 4, 4, 16, -1);
        invalid(Long.MAX_VALUE, Integer.MAX_VALUE, 1, 4, 0);
        invalid(Long.MAX_VALUE, 1, Integer.MAX_VALUE, 4, 0);

        IntBuffer small = frame(8, 5);
        int[] scratch = check(small, 8, 0, 2, 8, 3, new int[0]);
        check(small, 8, 0, 0, 6, 3, scratch); // two padding pixels per row
        check(small, 8, 2, 1, 4, 4, scratch);
        check(small, 8, 7, 4, 1, 1, scratch);

        int[] bgrx = {0x0074a7d4, 0x46001c38, 0x80123456, 0xff123456, 0x23002300};
        FrameRows.makeOpaque(bgrx, 4);
        assert Arrays.equals(bgrx, new int[]{0xff74a7d4, 0xff001c38, 0xff123456, 0xff123456, 0x23002300});
        int[] rgba = {0xff0000ff, 0xffff0000, 0x80123456, 0xff007f00, 0x12345678};
        FrameRows.swapRedBlue(rgba, 4);
        assert Arrays.equals(rgba, new int[]{0xffff0000, 0xff0000ff, 0x80563412, 0xff007f00, 0x12345678});
        int[] patch = FrameRows.copy(small, 8, 1, 1, 2, 2, scratch);
        FrameRows.swapRedBlue(patch, 4);
        assert patch[0] == 0x805f3412 && patch[3] == 0x80683412;

        // Whole scanlines, including a one-line remainder or a row over the limit.
        assert FrameRows.rowsPerBatch(1) == 65536;
        assert FrameRows.rowsPerBatch(1024) == 64;
        assert FrameRows.rowsPerBatch(65536) == 1;
        assert FrameRows.rowsPerBatch(65537) == 1;
        checkBatches(frame(1028, 134), 1028, 2, 4, 1024, 129);
        checkBatches(frame(65539, 3), 65539, 1, 0, 65537, 3);
        checkBatches(frame(2256, 1410), 2256, 0, 0, 2256, 1410);
        IntBuffer portrait = frame(1410, 2256);
        checkBatches(portrait, 1410, 0, 0, 1410, 2256);
        checkBatches(portrait, 1410, 0, 960, 1410, 240);
        checkBatches(portrait, 1410, 1350, 2200, 60, 56);
    }
}
