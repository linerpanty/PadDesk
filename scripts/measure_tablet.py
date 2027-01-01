#!/usr/bin/env python3
"""Read PadDesk's CPU, memory and Android frame counters without resetting device statistics.

    python3 scripts/measure_tablet.py --seconds 15
    python3 scripts/measure_tablet.py --probe 1504 894

Use one connected tablet. For --probe, open tests/android/frame_probe.cpp on the
guest first and supply the start button coordinates (physical screen pixels).
CPU time sums user and kernel ticks of stable app-UID processes. Android's
gfxinfo counters can include multiple surfaces per update. They are not guest
FPS. Confirm submissions on the probe itself after each run.
"""
import argparse
import json
import math
import os
import re
import subprocess
import time

# PADDESK_APP=dev.linerpanty.paddesk.dev measures the development build, which installs beside the release.
APP = os.environ.get("PADDESK_APP", "dev.linerpanty.paddesk")


def shell(cmd):
    return subprocess.check_output(["adb", "shell", cmd], text=True, encoding="utf-8", errors="replace", timeout=30)


def select_device():
    serial = subprocess.check_output(["adb", "get-serialno"], text=True, timeout=15).strip()
    if not serial or serial == "unknown" or serial.startswith("emulator-"):
        raise SystemExit("Select one physical tablet using ANDROID_SERIAL.")
    os.environ["ANDROID_SERIAL"] = serial
    if any(shell(f"getprop {prop}").strip() not in ("", "0") for prop in ("ro.kernel.qemu", "ro.boot.qemu")):
        raise SystemExit("This test requires a physical device.")


def check_front():
    if f"{APP}/com.pocketnt.app.MainActivity" not in shell("dumpsys window | grep mCurrentFocus="):
        raise SystemExit("Bring the PadDesk desktop to the front.")


def graphics():
    out = shell("dumpsys gfxinfo " + APP)

    def count(prefix):
        found = re.search(r"^" + prefix + r":\s*(\d+)", out, re.M)
        if not found:
            raise SystemExit(f"Missing {prefix} in gfxinfo.")
        return int(found.group(1))

    bins = re.search(r"^HISTOGRAM: (.*)", out, re.M)
    if not bins or not re.search(r"\d+ms=\d+", bins.group(1)):
        raise SystemExit("No frame histogram on this device.")
    histogram = {int(k): int(v) for k, v in re.findall(r"(\d+)ms=(\d+)", bins.group(1))}
    return count("Total frames rendered"), count("Janky frames"), histogram


def ps(uid):
    listing = shell(f"ps -A -o UID,PID,NAME | grep '^ *{uid} '")
    return {int(p): name for _, p, name in (line.split(None, 2) for line in listing.splitlines())}


def cpu(pids):
    cmd = "cat /proc/uptime " + " ".join(f"/proc/{p}/stat" for p in pids)
    clock, *processes = shell(cmd + " 2>/dev/null || true").splitlines()
    if len(processes) != len(pids):
        raise SystemExit("Process went away or counters unavailable. Repeat with a steady workload.")
    ticks = {}
    for line in processes:
        pid = int(line.split()[0])
        fields = line.rsplit(")", 1)[1].split()
        ticks[pid] = (int(fields[19]), int(fields[11]) + int(fields[12]))
    return float(clock.split()[0]), ticks


def memory(pids):
    out = shell("for p in " + " ".join(map(str, pids)) +
                '; do echo "pid=$p"; dumpsys meminfo --local --no-gc -s $p | grep "TOTAL PSS"; done')
    values = re.findall(r"pid=(\d+)\s+TOTAL PSS:\s*(\d+)", out)
    return {int(p): int(pss) for p, pss in values}


def percentile(hist, p):
    rank = math.ceil(sum(hist.values()) * p / 100)
    if rank == 0:
        return None
    for ms, sample in sorted(hist.items()):
        rank -= sample
        if rank <= 0:
            return ms


def sample(seconds, probe):
    check_front()
    package = re.search(rf"^package:{re.escape(APP)}\s+uid:(\d+)", shell("cmd package list packages -U " + APP), re.M)
    if not package:
        raise SystemExit("Cannot determine the PadDesk UID.")
    uid = int(package.group(1))
    hz = int(shell("getconf CLK_TCK"))
    before = ps(uid)
    android = next((pid for pid, name in before.items() if name == APP), None)
    if not android:
        raise SystemExit("Cannot identify the PadDesk UI process.")
    start_frames, start_jank, bins = graphics()
    check_front()
    start, a = cpu(before)
    if probe:
        shell(f"input tap {probe[0]} {probe[1]}")
    time.sleep(seconds)
    end, b = cpu(before)
    frames, jank, current = graphics()
    check_front()
    after = ps(uid)
    if end <= start or before != after or a.keys() != b.keys() or any(a[p][0] != b[p][0] for p in a):
        raise SystemExit("The set of active processes changed. Repeat with a steady workload.")
    hist = {k: v - bins.get(k, 0) for k, v in current.items()}
    if frames < start_frames or jank < start_jank or any(v < 0 for v in hist.values()):
        raise SystemExit("Frame counters reset during the test.")
    delta = {p: (b[p][1] - a[p][1]) for p in a}
    pss = memory(before)
    result = {
        "seconds": round(end - start, 2), "processes": len(delta),
        "cpu_ms": round(1000 * sum(delta.values()) / hz),
        "android_cpu_ms": round(1000 * delta[android] / hz),
        "one_core_pct": round(100 * sum(delta.values()) / (hz * (end - start)), 2),
        "pss_mib": round(sum(pss.values()) / 1024, 1) if pss.keys() == before.keys() else None,
        "android_pss_mib": round(pss[android] / 1024, 1) if android in pss else None,
        "android_frames": frames - start_frames, "janky": jank - start_jank,
        "frame_p50_ms": percentile(hist, 50), "frame_p95_ms": percentile(hist, 95),
    }
    print(json.dumps(result), flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--seconds", type=int, default=16)
    parser.add_argument("--probe", type=int, nargs=2, metavar=("X", "Y"))
    args = parser.parse_args()
    if not 1 <= args.seconds <= 300:
        parser.error("--seconds must be between 1 and 300")
    if args.probe and (min(args.probe) < 0 or args.seconds < 16):
        parser.error("--probe needs non-negative coordinates and at least 16 seconds")
    select_device()
    sample(args.seconds, args.probe)
