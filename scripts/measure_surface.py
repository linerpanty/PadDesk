#!/usr/bin/env python3
"""Measure Android presentations of the PadDesk desktop without resetting any counters.

Bring a steady workload to the foreground and run
    python3 scripts/measure_surface.py --seconds 10

The rate uses actual presentation times between the first and last NEW frames.
It prefers the Surface desktop layer; older VRI timing includes UI updates.
Neither is guest FPS. Compare valid_seconds with
elapsed_seconds for idle time at either end. pntgpu_seen indicates that a process
with that name was observed under the app UID, not a measurement of GPU use.
"""
import argparse
import json
import math
import re
import shlex
import subprocess
import sys
import time

from measure_tablet import APP, check_front, select_device, shell


PREFIX = f"VRI-{APP}/com.pocketnt.app.MainActivity"
SURFACE = "PadDesk frame"
LAYER = re.compile(rf"(?:{re.escape(SURFACE)}|{re.escape(PREFIX)})#[0-9]+")
WRAPPED = re.compile(rf"RequestedLayerState\{{({LAYER.pattern})(?:\s+[^{{}}]*)?\}}")
MAX_TIME = (1 << 63) - 1
POLL_SECONDS = 0.5


class MeasurementError(Exception):
    pass


def main_layer(listing):
    surfaces, views = [], []
    for line in listing.splitlines():
        name = line.strip()
        wrapped = WRAPPED.fullmatch(name)
        if wrapped:
            name = wrapped.group(1)
        if LAYER.fullmatch(name):
            (surfaces if name.startswith(SURFACE + "#") else views).append(name)
    # With Surface rendering, VRI still exists but only tracks the controls and overlays.
    # Never hide an ambiguous Surface selection by falling back to VRI.
    candidates = surfaces or views
    if len(candidates) != 1:
        raise MeasurementError("Expected exactly one PadDesk desktop layer.")
    return candidates[0]


def app_uid():
    out = shell("cmd package list packages -U " + shlex.quote(APP))
    matches = re.findall(rf"^package:{re.escape(APP)}\s+uid:(\d+)\s*$", out, re.M)
    if len(matches) != 1:
        raise MeasurementError("Cannot determine a unique PadDesk UID.")
    return int(matches[0])


def gpu_present(uid):
    listing = shell(f"ps -A -o UID,PID,PPID,NAME | grep '^ *{uid} ' || true")
    names = [parts[3] for row in listing.splitlines() if
             len(parts := row.split(None, 3)) == 4 and parts[0] == str(uid)]
    if not names:
        raise MeasurementError("Cannot read PadDesk processes.")
    return "pntgpu" in names


def latency(out):
    rows = out.strip().splitlines()
    if not rows or not rows[0].isdigit() or int(rows[0]) <= 0:
        raise MeasurementError("SurfaceFlinger timing data unavailable.")
    times = set()
    for row in rows[1:]:
        if not row.strip():
            continue
        match = re.fullmatch(r"\s*-?\d+\s+(-?\d+)\s+-?\d+\s*", row)
        if not match:
            raise MeasurementError("Unrecognized SurfaceFlinger timing data.")
        stamp = int(match.group(1))  # actualPresentTime, in nanoseconds
        if 0 < stamp < MAX_TIME:
            times.add(stamp)
    if not times:
        raise MeasurementError("No valid presentation timestamps.")
    return int(rows[0]), times


def sample(seconds):
    check_front()
    uid = app_uid()
    listing = (f"dumpsys SurfaceFlinger --list | grep -F -e {shlex.quote(PREFIX)} "
               f"-e {shlex.quote(SURFACE + '#')} || true")
    layer = main_layer(shell(listing))
    # Only the strictly matched name above can reach the shell.
    command = f"dumpsys SurfaceFlinger --latency {shlex.quote(layer)}"
    gpu_seen = gpu_present(uid)
    period, history = latency(shell(command))
    last = max(history)
    fresh = []
    start = now = time.monotonic()
    deadline = start + seconds
    while now < deadline:
        target = min(now + POLL_SECONDS, deadline)
        time.sleep(max(0, target - time.monotonic()))
        current_period, stamps = latency(shell(command))
        now = time.monotonic()
        # The preceding high-water mark must survive the finite history ring.
        if last not in stamps:
            raise MeasurementError("Surface history wrapped or reset. Repeat the measurement.")
        fresh.extend(sorted(t for t in stamps if t > last))
        last = max(stamps)
        if current_period != period:
            period = None
        check_front()
        if main_layer(shell(listing)) != layer:
            raise MeasurementError("Desktop layer changed. Repeat the measurement.")
        gpu_seen |= gpu_present(uid)
    if len(fresh) < 2:
        raise MeasurementError("Fewer than two new presentations. Run a steady workload.")
    intervals = sorted(b - a for a, b in zip(fresh, fresh[1:]))
    span = fresh[-1] - fresh[0]
    return {
        "elapsed_seconds": round(now - start, 4),
        "valid_seconds": round(span / 1e9, 6),
        "presentations": len(fresh),
        "present_fps": round(len(intervals) * 1e9 / span, 2),
        "interval_p95_ms": round(intervals[math.ceil(len(intervals) * 0.95) - 1] / 1e6, 3),
        "period_ns": period,
        "pntgpu_seen": gpu_seen,
    }


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--seconds", type=int, default=10)
    args = parser.parse_args(argv)
    if not 1 <= args.seconds <= 300:
        parser.error("--seconds must be between 1 and 300")
    try:
        select_device()
        result = sample(args.seconds)
    except MeasurementError as exc:
        result = {"error": str(exc)}
    except (subprocess.SubprocessError, OSError, SystemExit):
        # A subprocess exception can include the full command, layer name or UID.
        result = {"error": "Check the selected physical device, foreground desktop and ADB access."}
    print(json.dumps(result))
    return int("error" in result)


if __name__ == "__main__":
    sys.exit(main())
