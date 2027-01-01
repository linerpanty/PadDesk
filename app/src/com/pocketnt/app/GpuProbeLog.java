package com.pocketnt.app;

/** Bound driver diagnostics without dropping the final result of pntgpu --probe. */
final class GpuProbeLog {
    private static final int LIMIT = 4000, HEAD = 1500;
    private static final String GAP = "\n...\n";
    private final StringBuilder lines = new StringBuilder();

    synchronized void add(String line) {
        lines.append(line).append('\n');
        // Keep the device information at the start and the renderer choice and verdict at the end.
        if (lines.length() > LIMIT)
            lines.replace(HEAD, lines.length() - (LIMIT - HEAD - GAP.length()), GAP);
    }

    synchronized String result(String failure) {
        if (failure != null) add(failure);
        return lines.toString().trim();
    }
}
