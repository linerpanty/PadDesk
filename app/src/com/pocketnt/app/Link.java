package com.pocketnt.app;

import android.graphics.Bitmap;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Rect;
import android.graphics.RectF;
import android.net.LocalSocket;
import android.net.LocalSocketAddress;
import android.os.Handler;
import android.os.Looper;
import android.os.Message;
import android.system.ErrnoException;
import android.system.Os;
import android.util.Log;
import android.view.MotionEvent;

import java.io.ByteArrayOutputStream;
import java.io.FileDescriptor;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.Buffer;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.channels.FileChannel;
import java.nio.charset.StandardCharsets;
import java.util.ArrayDeque;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.RejectedExecutionException;

/**
 * The app's end of the session host's socket (kernel/src/win32k/host.cpp describes the
 * protocol): the frame is shared memory the host composes into, told apart by dirty
 * rectangles; input, clipboard text and programs to start go back as lines.
 */
final class Link {
    /** What the host says; all of it on the link's thread. */
    interface Listener {
        /** A part of the frame changed, or the frame is new. */
        default void onFrame(DesktopFrame frame) { }

        /** Where the caret is, and the window it is in; empty when there is none. */
        default void onCaret(Rect caret, Rect window) { }

        /** Whether a finger that moves drags what is at this place, or scrolls. */
        default void onTouchKind(boolean drags, int x, int y) { }

        /** The pointer's shape, one of Windows' IDC_ numbers; 1 is a program's own, which looks as onPointerPicture said. */
        default void onPointerShape(int shape) { }

        /** What a program's own pointer looks like, the place in it that points, and how wide Windows' own ones are now. */
        default void onPointerPicture(Bitmap picture, int x, int y, int unit) { }

        /** Where the pointer is now, in Windows pixels; buttons: 1 left, 2 right, 4 middle. */
        default void onCursor(int x, int y, int buttons) { }

        /** Where a mouse can go, in Windows pixels: a program may keep it in. */
        default void onCursorClip(Rect clip) { }

        /** A game turns its view with the mouse, or no longer does. */
        default void onPointerHeld(boolean held) { }

        /** A view's window was closed, or minimized. */
        default void onWindowGone() { }

        default void onWindowMinimized() { }

        // For the desktop's link only.

        /** The keyboard selected by Windows, or the only keyboard available for Ctrl+Shift. */
        default void onKeyboardLayout(int klid, boolean only) { }

        /** A program lets a game controller shake: its number, the heavy motor and the light one, 0 to 255. */
        default void onRumble(int pad, int strong, int weak) { }

        default void onImage(String line) { }

        default void onClipboard(String text) { }

        /** A window is new, or has another title or state. */
        default void onWindow(long hwnd, boolean minimized, String program, String title) { }

        default void onWindowEnded(long hwnd) { }

        /** This window is in front now, 0 if none is; it may be one that has a view. */
        default void onFront(long hwnd, boolean hasView) { }

        default void onIcon(long hwnd, Bitmap icon) { }

        /** The shell is there: Start and the taskbar. */
        default void onShell() { }

        /** A program records sound. */
        default void onRecording() { }

        /** A program needs the screen to stay on, as for a video, or no more. */
        default void onStayAwake(boolean on) { }

        /** The user wants the app's menu, or a file, or a web address, opened or shared by an app. */
        default void onHandOver(String verb, String what) { }

        /** Windows was shut down, or is to start again. */
        default void onEnded(boolean restart) { }

        /** The session closed the connection without saying so. */
        default void onLost() { }
    }

    private final String name;
    private final Listener listener;
    private final long window;  // the one it shows alone, 0: the desktop
    private int dpi;  // desktop only, zero to keep the current DPI
    private int width, height;  // of the display, 0 while nobody sees it
    // Lines go out in order on one thread, so a drag never overtakes the tap before it.
    private final ExecutorService out = Executors.newSingleThreadExecutor();
    private volatile boolean open = true;
    private volatile boolean ended;
    private volatile LocalSocket socket;
    private final Object connected = new Object();

    private DesktopFrame.Buffer images;
    private volatile DesktopFrame frame;
    // Where a view has a Surface for the frame, it is written there and Android shows it without drawing the view
    // again (PanelActivity.showPanel). The reader and SurfaceHolder callbacks share surfaceLock.
    private final Object surfaceLock = new Object();
    private Object surfaceOwner; // a token, not an Activity: an old view may retire after its successor
    private long target;        // FramePixels.open, 0 without a Surface
    private boolean stale;      // the Surface does not have all of the frame
    private ByteBuffer shared;  // the frame the host composes, BGRX
    private int sharedWidth, sharedHeight, sharedStride;
    private boolean sharedRgba;
    private DesktopFrame surfaceFrame;
    private boolean bitmapsNeeded;  // somebody draws the frame itself, as the external screen does
    private volatile int overlays;  // counts changes of what drawDirect draws
    private volatile int ahbFd = -1;
    private DirectFrame.Swapchain directSwap;
    // Publish the bitmap and its destination as a unit. A draw may race a
    // window move, resize, or swapchain replacement on the link thread.
    private volatile Overlay overlay;

    private static final class Overlay {
        final Bitmap image;
        final Rect area;
        final int left, right;

        Overlay(Bitmap image, int[] v) {
            this.image = image;
            area = new Rect(v[2], v[3], v[2] + v[4], v[3] + v[5]);
            left = v.length > 7 ? v[6] : 0;
            right = v.length > 7 ? v[7] : 0;
        }
    }

    Link(String name, long window, int width, int height, Listener listener) {
        this.name = name;
        this.window = window;
        this.width = width;
        this.height = height;
        this.listener = listener;
        new Thread(this::run, "pocketnt-link").start();
    }

    /** The display has another size now; 0, 0 when nobody sees it. */
    void size(int w, int h) {
        size(w, h, 0);
    }

    void size(int w, int h, int nextDpi) {
        synchronized (this) {
            if (w == width && h == height && dpi == nextDpi) return;
            dpi = nextDpi;
            width = w;
            height = h;
        }
        send(hello());
    }

    private synchronized String hello() {
        return (window == 0 ? "z " : "v " + window + " ") + width + " " + height + (dpi > 0 ? " " + dpi : "");
    }

    // Only the desktop link may stop the private process group of its
    // own child. Never signal a group inherited from the Android app.
    boolean signalGroup(boolean stop) {
        LocalSocket s = socket;
        if (window != 0 || s == null || !open) return false;
        try {
            android.net.Credentials host = s.getPeerCredentials();
            int pid = host.getPid();
            if (pid <= 1 || host.getUid() != android.os.Process.myUid()) return false;
            try (java.io.BufferedReader in = new java.io.BufferedReader(new java.io.FileReader("/proc/" + pid + "/stat"))) {
                String stat = in.readLine();
                if (stat == null) return false;
                String[] fields = stat.substring(stat.lastIndexOf(')') + 2).split(" ", 4);
                if (fields.length < 4 || Integer.parseInt(fields[1]) != android.os.Process.myPid()
                        || Integer.parseInt(fields[2]) != pid) return false;
            }
            Os.kill(-pid, stop ? android.system.OsConstants.SIGSTOP : android.system.OsConstants.SIGCONT);
            return true;
        } catch (IOException | ErrnoException | RuntimeException e) {
            Log.w(Kernel.TAG, "session group", e);
            return false;
        }
    }

    /** Windows was shut down, and said so. */
    boolean ended() {
        return ended;
    }

    /** What the display shows, null before there is anything. */
    DesktopFrame frame() {
        return frame;
    }

    /** Draws that frame where it is on the desktop, of which one pixel is sx by sy large and begins at x, y. */
    void drawDirect(Canvas canvas, float x, float y, float sx, float sy, Paint paint) {
        Overlay current = overlay;
        if (current == null || current.area.isEmpty() || !canvas.isHardwareAccelerated()) return;
        Bitmap b = current.image;
        Rect r = current.area;
        float left = x + r.left * sx, top = y + r.top * sy, right = x + r.right * sx, bottom = y + r.bottom * sy;
        int w = b.getWidth(), h = b.getHeight();
        if (current.left > 0) canvas.drawBitmap(b, new Rect(0, 0, 1, h), new RectF(left - current.left * sx, top, left, bottom), paint);
        if (current.right > 0) canvas.drawBitmap(b, new Rect(w - 1, 0, w, h), new RectF(right, top, right + current.right * sx, bottom), paint);
        canvas.drawBitmap(b, null, new RectF(left, top, right, bottom), paint);
    }

    private RectF placed;
    private final Rect clip = new Rect();

    // Release only while holding surfaceLock, including when the Windows session is replaced in the same view.
    private void releaseTarget() {
        if (target != 0) FramePixels.close(target);
        target = 0;
        placed = null;
        stale = true;
    }

    /** The host resends the whole frame even when the format stays the same. Do not read an acknowledged mapping
     * from the UI thread: the host may already be composing another frame into it. */
    private void refreshFrame() {
        send(FramePixels.AVAILABLE ? "F 0" : "F 1");
    }

    void surface(Object owner, android.view.Surface to) {
        synchronized (surfaceLock) {
            if (!open || surfaceOwner == owner) return;
            releaseTarget();
            surfaceOwner = owner;
            if (to.isValid() && FramePixels.AVAILABLE) target = FramePixels.open(to);
            if (target == 0) Log.w(Kernel.TAG, "Cannot create display surface, using bitmaps");
        }
        refreshFrame();
    }

    void place(Object owner, RectF where, Rect within) {
        synchronized (surfaceLock) {
            if (surfaceOwner != owner || target == 0) return;
            if (placed != null && placed.equals(where) && clip.equals(within)) return;
            placed = new RectF(where);
            clip.set(within);
            FramePixels.place(target, where.left, where.top, where.right, where.bottom,
                    within.left, within.top, within.right, within.bottom);
        }
    }

    void noSurface(Object owner) {
        synchronized (surfaceLock) {
            if (surfaceOwner != owner) return;
            surfaceOwner = null;
            releaseTarget();
        }
        refreshFrame();
    }

    /** The external screen draws its own bitmaps, even if the tablet still has a Surface. */
    void bitmaps(boolean needed) {
        synchronized (surfaceLock) {
            if (bitmapsNeeded == needed) return;
            bitmapsNeeded = needed;
            stale = true;
        }
        refreshFrame();
    }

    /** Changes with each new picture that drawDirect draws. */
    int overlays() {
        return overlays;
    }

    private void closeDirect() {
        overlay = null;
        ++overlays;
        DirectFrame.Swapchain old = directSwap;
        directSwap = null;
        if (old != null) old.close();
        int fd = ahbFd;
        ahbFd = -1;
        if (fd >= 0) DirectFrame.close(fd);
    }

    void close() {
        synchronized (surfaceLock) {
            open = false;
            surfaceOwner = null;
            releaseTarget();
        }
        LocalSocket s = socket;
        try {
            if (s != null) s.close();
        } catch (IOException ignored) {
        }
        synchronized (connected) {
            connected.notifyAll();
        }
        out.shutdownNow();
    }

    private void run() {
        while (open) {
            LocalSocket s = new LocalSocket(LocalSocket.SOCKET_STREAM);
            try {
                s.connect(new LocalSocketAddress(name, LocalSocketAddress.Namespace.ABSTRACT));
                // The host checks its clients' UID. Require the same for the owner of
                // the abstract socket before sending input or accepting shared frames.
                if (s.getPeerCredentials().getUid() != android.os.Process.myUid())
                    throw new IOException("Wrong display owner");
                // Native conversion reads BGRX in place. Only request a second, RGBA
                // mapping from the host when the native bridge is unavailable.
                String format = FramePixels.AVAILABLE ? "F 0\n" : "F 1\n";
                s.getOutputStream().write((format + hello() + "\ng\n").getBytes(StandardCharsets.UTF_8));
                if (DirectFrame.available()) ahbFd = DirectFrame.connect(name, window);
                synchronized (connected) {
                    socket = s;
                    connected.notifyAll();
                }
                read(s);
            } catch (IOException | RuntimeException e) {
                if (socket != null) Log.i(Kernel.TAG, "link: " + e);
            }
            images = null;  // release the old mapping and both back buffers on disconnect
            closeDirect();
            boolean lost = socket != null && open && !ended;
            socket = null;
            if (lost) listener.onLost();
            try {
                s.close();
                Thread.sleep(50);  // the host is still starting, or has just ended
            } catch (IOException | InterruptedException ignored) {
            }
        }
    }

    private void read(LocalSocket s) throws IOException {
        InputStream in = s.getInputStream();
        ByteArrayOutputStream line = new ByteArrayOutputStream();
        byte[] buf = new byte[8192];
        ArrayDeque<FileDescriptor> descriptors = new ArrayDeque<>();
        try {
            for (int n; open && (n = in.read(buf)) > 0; ) {
                FileDescriptor[] got = s.getAncillaryFileDescriptors();
                if (got != null) for (FileDescriptor fd : got) descriptors.add(fd);
                for (int i = 0; i < n; i++) {
                    if (buf[i] != '\n') {
                        line.write(buf[i]);
                        continue;
                    }
                    String text = line.toString(StandardCharsets.UTF_8.name());
                    line.reset();
                    if (text.startsWith("f ")) map(text, descriptors.poll());
                    else take(text);
                }
            }
        } finally {
            for (FileDescriptor fd : descriptors) closeDescriptor(fd);
        }
    }

    private static void closeDescriptor(FileDescriptor fd) {
        try {
            Os.close(fd);
        } catch (ErrnoException ignored) {
        }
    }

    private static int[] numbers(String line) {
        String[] f = line.substring(2).split(" ");
        int[] v = new int[f.length];
        for (int i = 0; i < f.length; i++) v[i] = Integer.parseInt(f[i]);
        return v;
    }

    private void map(String line, FileDescriptor fd) throws IOException {
        if (fd == null) throw new IOException("no frame descriptor");
        try (FileInputStream f = new FileInputStream(fd)) {
            int[] v = numbers(line);
            int size = FrameRows.mappedBytes(v, f.getChannel().size());
            Buffer all = f.getChannel().map(FileChannel.MapMode.READ_ONLY, 0, size);
            all.position(v[3]);
            ByteBuffer shared = ((ByteBuffer) all).slice().order(ByteOrder.LITTLE_ENDIAN);
            // Views keep the last complete picture until the first update of this size.
            images = null;
            boolean rgba = v.length == 5 && v[4] == 1;
            boolean surface;
            synchronized (surfaceLock) {
                this.shared = shared;
                sharedWidth = v[0];
                sharedHeight = v[1];
                sharedStride = v[2] / 4;
                sharedRgba = rgba;
                surfaceFrame = DesktopFrame.onSurface(v[0], v[1], v[2] / 4, shared);
                stale = true;
                surface = target != 0 && !rgba && !bitmapsNeeded && FramePixels.AVAILABLE;
            }
            // Two bitmaps as large as the desktop are only made when a view draws them.
            if (!surface) images = new DesktopFrame.Buffer(v[0], v[1], v[2] / 4, shared, rgba);
        } finally {
            closeDescriptor(fd);
        }
    }

    private void take(String line) {
        if (line.equals("e")) listener.onWindowGone();
        if (line.equals("m")) listener.onWindowMinimized();
        if (line.length() < 2) return;
        switch (line.charAt(0)) {
            case 'L': {
                int[] v = numbers(line);
                listener.onKeyboardLayout(v[0], v[1] != 0);
                break;
            }
            case 'd': {
                int[] v = numbers(line);
                copy(v[0], v[1], v[2], v[3]);
                break;
            }
            case 'H': {
                int[] v = numbers(line);
                if (v.length >= 4 && ahbFd >= 0) {
                    DirectFrame.Swapchain sw = DirectFrame.receive(ahbFd, v[0], v[3]);
                    if (sw == null) {
                        // H is sent only after the host has passed all slots. A failed
                        // import leaves this socket out of sync. Resume composed frames.
                        closeDirect();
                        send("H 0", socket);
                        if (frame != null) listener.onFrame(frame);
                    } else {
                        DirectFrame.Swapchain prev = directSwap;
                        overlay = null;
                        ++overlays;
                        directSwap = sw;
                        if (prev != null) prev.close();
                    }
                }
                break;
            }
            case 'D': {
                int[] v = numbers(line);
                if (v.length < 6 || v[0] == 0) {
                    overlay = null;
                    ++overlays;
                    if (frame != null) listener.onFrame(frame);
                } else if (directSwap != null && directSwap.id == v[0] && v[1] >= 0 && v[1] < directSwap.bitmaps.length) {
                    overlay = new Overlay(directSwap.bitmaps[v[1]], v);
                    ++overlays;
                    if (frame != null) listener.onFrame(frame);
                }
                break;
            }
            case 'i': {
                int[] v = numbers(line);
                listener.onCaret(new Rect(v[0], v[1], v[0] + v[2], v[1] + v[3]),
                        new Rect(v[4], v[5], v[4] + v[6], v[5] + v[7]));
                break;
            }
            case 'g': {
                int[] v = numbers(line);
                listener.onTouchKind(v[0] == 2, v[1], v[2]);
                break;
            }
            case 'j': {
                int[] v = numbers(line);
                listener.onRumble(v[0], v[1], v[2]);
                break;
            }
            case 'q':
                listener.onPointerShape(numbers(line)[0]);
                break;
            case 'r': {
                String[] f = line.split(" ");
                listener.onPointerPicture(picture(f[6], Integer.parseInt(f[4]), Integer.parseInt(f[5])),
                        Integer.parseInt(f[1]), Integer.parseInt(f[2]), Integer.parseInt(f[3]));
                break;
            }
            case 'c': {
                int[] v = numbers(line);
                listener.onCursor(v[0], v[1], v[2]);
                break;
            }
            case 'm':
                listener.onPointerHeld(numbers(line)[0] != 0);
                break;
            case 'k': {
                int[] v = numbers(line);
                listener.onCursorClip(new Rect(v[0], v[1], v[2], v[3]));
                break;
            }
            case 'l': {
                String[] f = line.split("\t", 3);
                int[] v = numbers(f[0]);
                listener.onWindow(v[0], v[1] != 0, f[1], f[2]);
                break;
            }
            case '-':
                listener.onWindowEnded(numbers(line)[0]);
                break;
            case 'w':
            case 'u':
                listener.onFront(numbers(line)[0], line.charAt(0) == 'u');
                break;
            case 'o': {
                String[] f = line.split(" ");
                int size = Integer.parseInt(f[2]);
                listener.onIcon(Long.parseLong(f[1]), picture(f[3], size, size));
                break;
            }
            case 'a':
                listener.onRecording();
                break;
            case 'y':
                listener.onStayAwake(numbers(line)[0] != 0);
                break;
            case 'h':
                listener.onShell();
                break;
            case 's': {
                int space = line.indexOf(' ', 2);
                if (space > 0) listener.onHandOver(line.substring(2, space), line.substring(space + 1));
                break;
            }
            case 'x':
                ended = true;
                listener.onEnded(numbers(line)[0] != 0);
                break;
            case 'I':
                listener.onImage(line);
                break;
            case 'p':
                listener.onClipboard(unescape(line.substring(2)));
                break;
            default:
        }
    }

    /** A picture as the host writes it: eight digits a pixel. */
    private static Bitmap picture(String hex, int width, int height) {
        int[] px = new int[width * height];
        for (int i = 0; i < px.length; i++) px[i] = Integer.parseUnsignedInt(hex.substring(i * 8, i * 8 + 8), 16);
        return Bitmap.createBitmap(px, width, height, Bitmap.Config.ARGB_8888);
    }

    private static final Handler MAIN = new Handler(Looper.getMainLooper());

    /**
     * Draws a frame in a view's onDraw. Android takes the pixels only after onDraw, before the main thread does anything
     * else: they stay as they are until then, or half of the next frame would be seen.
     */
    static void draw(Canvas canvas, DesktopFrame frame, RectF to, Paint paint) {
        if (frame.onSurface()) return;  // Android shows that one by itself
        DesktopFrame shown = frame.acquire();
        Message taken = Message.obtain(MAIN, shown::release);
        taken.setAsynchronous(true);  // the next frame does not hold it up
        MAIN.sendMessage(taken);
        shown.draw(canvas, to, paint);
    }

    /** Acknowledge only after reading the shared memory. The host can then reuse it. */
    private void copy(int x, int y, int w, int h) {
        DesktopFrame ready;
        LocalSocket from = socket;
        try {
            ready = post(x, y, w, h);
            if (ready == null) {
                if (images == null) {
                    // No Surface any more, or somebody needs bitmaps now: they begin with all of the frame.
                    ByteBuffer all;
                    int width, height, stride;
                    boolean rgba;
                    synchronized (surfaceLock) {
                        all = shared;
                        width = sharedWidth;
                        height = sharedHeight;
                        stride = sharedStride;
                        rgba = sharedRgba;
                    }
                    if (all == null) return;
                    images = new DesktopFrame.Buffer(width, height, stride, all, rgba);
                    x = y = 0;
                    w = width;
                    h = height;
                }
                ready = images.copy(x, y, w, h);
            }
        } catch (InterruptedException interrupted) {
            Thread.currentThread().interrupt();
            return;
        } finally {
            if (from != null) send("g", from);
        }
        if (ready == null) return;
        frame = ready;
        listener.onFrame(ready);
    }

    /** Writes what changed to the Surface. Null where a view is to draw the frame instead. */
    private DesktopFrame post(int x, int y, int w, int h) {
        synchronized (surfaceLock) {
            if (target == 0 || bitmapsNeeded || sharedRgba || shared == null || !FramePixels.AVAILABLE) {
                stale = true;
                return null;
            }
            images = null;
            if (x < 0 || y < 0 || w <= 0 || h <= 0 || w > sharedWidth - x || h > sharedHeight - y) return surfaceFrame;
            if (stale) {
                x = y = 0;
                w = sharedWidth;
                h = sharedHeight;
            }
            if (!FramePixels.post(target, shared, sharedStride, sharedWidth, sharedHeight, x, y, w, h)) {
                // Reuse this very update before acknowledging it. A static desktop may never send another.
                Log.w(Kernel.TAG, "Cannot post display frame, using bitmaps");
                releaseTarget();
                return null;  // images == null forces copy() to start with a complete bitmap
            }
            stale = false;
            return surfaceFrame;
        }
    }

    final TrayClick trayClick = new TrayClick();
    private int buttonsTold;

    /** For reports of clicks that come more than once (#625): each change of the buttons, and the event of Android that brought it. */
    private void noteButtons(int buttons, String from, int x, int y) {
        if (buttons == buttonsTold) return;
        trayClick.buttons(buttonsTold, buttons, x, y, android.os.SystemClock.uptimeMillis());
        buttonsTold = buttons;
        Log.i(Kernel.TAG, "mouse buttons " + buttons + " from " + from);
    }

    static String nameOf(MotionEvent e) {
        return "device " + e.getDeviceId() + ", source " + Integer.toHexString(e.getSource()) + ", action " + e.getActionMasked() + ", tool "
                + e.getToolType(0);
    }

    /** What brings the next button: an event of Android, or the mouse on the screen. */
    String cause = "the screen";

    void pointer(int x, int y, int buttons) {
        noteButtons(buttons, cause, x, y);
        send("m " + x + " " + y + " " + buttons);
    }

    /** A mouse that says how far it went, which is more than the pointer does at the edge of the screen. */
    void pointer(int x, int y, int buttons, int dx, int dy) {
        noteButtons(buttons, cause, x, y);
        send("m " + x + " " + y + " " + buttons + " " + dx + " " + dy);
    }

    void click(int x, int y, int button) {
        pointer(x, y, 0);
        pointer(x, y, button);
        pointer(x, y, 0);
    }

    void wheel(int delta) {
        send("w " + delta);
    }

    /** The wheel sideways; positive is to the right. */
    void wheelSideways(int delta) {
        send("h " + delta);
    }

    /** The user is here now. */
    void focus() {
        send("f");
    }

    void askForIcon(long hwnd) {
        send("o " + hwnd);
    }

    void closeWindow(long hwnd) {
        send("x " + hwnd);
    }

    void key(int vk, boolean down) {
        send("k " + vk + " " + (down ? 1 : 0));
    }

    /** A key of a keyboard, and what it types there: Windows may have another layout. */
    void key(int vk, boolean down, int types) {
        send("k " + vk + " " + (down ? 1 : 0) + (types != 0 ? " " + types : ""));
    }

    void press(int vk) {
        key(vk, true);
        key(vk, false);
    }

    void text(String s) {
        send("t " + s.replace("\n", ""));
    }

    /** The phone has another network now, or a VPN has come or gone. The gateway is an IPv4 address, or empty. */
    void networkChanged(long network, String gateway) {
        send("N " + network + " " + gateway);
    }

    void trayStatus(int volume, int networkType) {
        send("S " + volume + " " + networkType);
    }

    void battery(int state) {
        send("B " + state);
    }

    /** What a game controller has pressed, see Gamepads. */
    void gamepad(String line) {
        send(line);
    }

    void image(String line) {
        send(line);
    }

    void clipboard(String s) {
        send("p " + s.replace("\\", "\\\\").replace("\r", "").replace("\n", "\\n"));
    }

    /** Starts another program on the same desktop. */
    void start(String program) {
        send("r\t" + program);
    }

    private static String unescape(String s) {
        StringBuilder b = new StringBuilder(s.length());
        for (int i = 0; i < s.length(); i++) {
            char c = s.charAt(i);
            if (c == '\\' && i + 1 < s.length()) c = s.charAt(++i) == 'n' ? '\n' : s.charAt(i);
            b.append(c);
        }
        return b.toString();
    }

    private void send(String line) {
        send(line, null);
    }

    private void send(String line, LocalSocket required) {
        if (!open) return;
        try {
            out.execute(() -> {
                try {
                    synchronized (connected) {
                        while (open && required == null && socket == null) connected.wait();
                    }
                    LocalSocket s = socket;
                    // A delayed frame acknowledgement belongs only to its original host.
                    if (s == null || (required != null && required != s)) return;
                    OutputStream o = s.getOutputStream();
                    o.write((line + "\n").getBytes(StandardCharsets.UTF_8));
                } catch (IOException e) {
                    Log.i(Kernel.TAG, "link: " + e);
                } catch (InterruptedException ignored) {
                }
            });
        } catch (RejectedExecutionException closing) {
            if (open) throw closing;
        }
    }

    static String readAll(InputStream in) throws IOException {
        ByteArrayOutputStream out = new ByteArrayOutputStream();
        byte[] b = new byte[4096];
        int r;
        while ((r = in.read(b)) > 0) out.write(b, 0, r);
        return out.toString(StandardCharsets.UTF_8.name());
    }
}
