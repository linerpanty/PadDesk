package com.pocketnt.app;

import java.util.ArrayList;
import java.util.List;
import java.util.TreeMap;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.FutureTask;
import java.util.concurrent.TimeUnit;

/** Deterministic main-thread deadlines and a real wait/notify race. Run with assertions enabled. */
public final class SessionCallbacksTest {
    private static final class Main implements SessionCallbacks.Queue {
        private final TreeMap<Long, List<Runnable>> tasks = new TreeMap<>();
        private long now;

        public void postDelayed(Runnable task, long delay) {
            tasks.computeIfAbsent(now + delay, ignored -> new ArrayList<>()).add(task);
        }

        void until(long deadline) {
            while (!tasks.isEmpty() && tasks.firstKey() <= deadline) {
                now = tasks.firstKey();
                tasks.pollFirstEntry().getValue().forEach(Runnable::run);
            }
            now = deadline;
        }
    }

    private static void stale() {
        throw new AssertionError("callback from a previous session");
    }

    private static void kernelExit() {
        Main main = new Main();
        SessionCallbacks run = new SessionCallbacks(main);
        List<String> seen = new ArrayList<>();
        run.kernelExited(() -> false, () -> seen.add("lost")); // exit before the link connected
        main.until(499);
        assert seen.isEmpty();
        main.until(500);
        assert seen.equals(List.of("lost"));
        run.close();

        SessionCallbacks next = new SessionCallbacks(main);
        boolean[] ended = {false};
        next.kernelExited(() -> ended[0], SessionCallbacksTest::stale);
        next.postDelayed(() -> ended[0] = true, 250); // the clean shutdown message arrived in time
        main.until(1000);
        assert ended[0];
    }

    private static void rapidRestarts() {
        Main main = new Main();
        Object kernel = new Object();
        Runnable stale = SessionCallbacksTest::stale;
        for (int i = 0; i < 1000; i++) {
            SessionCallbacks old = new SessionCallbacks(main);
            old.post(stale);
            old.kernelExited(() -> { throw new AssertionError("read the next link"); }, stale);
            old.afterExit(kernel, () -> { assert Thread.holdsLock(kernel); }, stale);
            old.postDelayed(stale, 1000);
            old.postDelayed(stale, 1500);
            old.postDelayed(stale, 20000);
            old.close();
            old.afterExit(kernel, stale, stale); // a late onEnded must not even call Kernel.finish()
            old.kernelExited(() -> false, stale);
        }
        SessionCallbacks live = new SessionCallbacks(main);
        List<String> seen = new ArrayList<>();
        live.post(() -> seen.add("shell"));
        live.postDelayed(() -> seen.add("programs"), 1000);
        live.postDelayed(() -> seen.add("window"), 1500);
        live.postDelayed(() -> seen.add("refresh"), 20000);
        main.until(999);
        assert seen.equals(List.of("shell"));
        main.until(19999);
        assert seen.equals(List.of("shell", "programs", "window"));
        main.until(20000);
        assert seen.equals(List.of("shell", "programs", "window", "refresh"));

        // Socket loss and the process watcher may both report the same exit.
        Runnable end = () -> {
            live.close();
            seen.add("ended");
        };
        live.afterExit(kernel, () -> {}, end);
        live.afterExit(kernel, () -> {}, end);
        main.until(20000);
        assert seen.equals(List.of("shell", "programs", "window", "refresh", "ended"));
    }

    private static void restartDuringWait() throws Exception {
        Main main = new Main();
        Object kernel = new Object();
        SessionCallbacks old = new SessionCallbacks(main);
        CountDownLatch entered = new CountDownLatch(1);
        FutureTask<Void> worker = new FutureTask<>(() -> {
            old.afterExit(kernel, () -> {
                entered.countDown();
                try {
                    while (old.open()) kernel.wait();
                } catch (InterruptedException e) {
                    throw new AssertionError(e);
                }
            }, SessionCallbacksTest::stale);
            return null;
        });
        Thread link = new Thread(worker);
        link.setDaemon(true);
        link.start();
        if (!entered.await(5, TimeUnit.SECONDS)) throw new AssertionError("link did not start");
        synchronized (kernel) {
            old.close();
            kernel.notifyAll();
        }
        SessionCallbacks next = new SessionCallbacks(main);
        next.post(next::close);
        worker.get(5, TimeUnit.SECONDS);
        main.until(0);
        assert !next.open();
    }

    public static void main(String[] args) throws Exception {
        kernelExit();
        rapidRestarts();
        restartDuringWait();
    }
}
