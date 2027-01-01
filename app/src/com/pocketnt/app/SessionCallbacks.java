package com.pocketnt.app;

import java.util.function.BooleanSupplier;

/**
 * Callbacks for one start of Windows. Closing them on the main thread invalidates both
 * queued work and messages still arriving from the old connection. No Link is kept here.
 */
class SessionCallbacks {
    interface Queue {
        void postDelayed(Runnable task, long delay);
    }

    private final Queue main;
    private volatile boolean open = true;

    SessionCallbacks(Queue main) {
        this.main = main;
    }

    final boolean open() {
        return open;
    }

    final void close() {
        open = false;
    }

    final void post(Runnable task) {
        postDelayed(task, 0);
    }

    final void postDelayed(Runnable task, long delay) {
        if (open) main.postDelayed(() -> {
            if (open) task.run();
        }, delay);
    }

    // Allow the connection to report a clean shutdown first. There may never have been a connection.
    final void kernelExited(BooleanSupplier ended, Runnable lost) {
        postDelayed(() -> {
            if (!ended.getAsBoolean()) lost.run();
        }, 500);
    }

    final void afterExit(Object kernel, Runnable waitForExit, Runnable task) {
        // Kernel.start() holds this same lock. An old finish() must never stop its replacement.
        synchronized (kernel) {
            if (!open) return;
            waitForExit.run();
        }
        // awaitExit() releases the lock while waiting. A stop or restart may already have happened.
        post(task);
    }
}
