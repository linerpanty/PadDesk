"""Offline tests. No physical device, ADB client or third-party modules required."""
import contextlib
import io
import json
import subprocess
import sys
import unittest
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'scripts'))
import measure_surface as sf


LAYER = sf.PREFIX + "#12345"
SURFACE = "PadDesk frame#67890"
SURFACE_LISTING = "RequestedLayerState{" + SURFACE + " parentId=34560 z=0}\n"
LISTING = "RequestedLayerState{" + LAYER + " parentId=12300}\n"
PS = "12346 13781 4819 pntgpu\n12345 22222 100 " + sf.APP + "\n"
GPU = "12345 55555 4819 pntgpu\n"
MS = 1_000_000


def dump(*milliseconds, period=8_333_333):
    return str(period) + "\n" + "".join(f"0\t{ms * MS}\t900\n" for ms in milliseconds)


class SurfaceTest(unittest.TestCase):
    def test_main_only(self):
        other = "\n".join(("SurfaceView[" + LAYER + "]", "Animation " + LAYER,
                           sf.PREFIX + "Extra#45", "VRI-other/com.pocketnt.app.MainActivity#76"))
        self.assertEqual(sf.main_layer(other + "\n" + LISTING), LAYER)
        self.assertEqual(sf.main_layer(LAYER), LAYER)
        for listing in (other, LISTING + sf.PREFIX + "#88", LAYER + "'; id", sf.PREFIX):
            with self.subTest(listing=listing), self.assertRaises(sf.MeasurementError):
                sf.main_layer(listing)

    def test_surface_only_or_with_vri(self):
        for listing in (SURFACE, SURFACE_LISTING, LISTING + SURFACE_LISTING, SURFACE_LISTING + LISTING):
            with self.subTest(listing=listing):
                self.assertEqual(sf.main_layer(listing), SURFACE)
        for invalid in ("PadDesk frame", "PadDesk frame#1; id", "PadDesk frame#3' extra",
                        "PadDesk frame probe#123", "Other PadDesk frame#5", "PadDesk frame#123/other",
                        "RequestedLayerState{PadDesk frame#8'; id parentId=5}",
                        LISTING + SURFACE_LISTING + "PadDesk frame#8"):
            with self.subTest(listing=invalid), self.assertRaises(sf.MeasurementError):
                sf.main_layer(invalid)

    def test_second_column_only(self):
        text = dump(40, 32, 40) + f"27 0 42\n3 {sf.MAX_TIME} 5\n78 -1 9\n"
        self.assertEqual(sf.latency(text), (8_333_333, {40 * MS, 32 * MS}))
        for bad in ("", "0\n1 2 3", "8333333", "8333333\n0 0 0", "8333333\n1 2 3\njunk"):
            with self.subTest(output=bad), self.assertRaises(sf.MeasurementError):
                sf.latency(bad)

    def test_uid_and_process(self):
        with patch.object(sf, "shell", side_effect=[
                "package:" + sf.APP + ".other uid:12346\npackage:" + sf.APP + " uid:12345\n",
                PS + "12345 88 11 pntgpu-other", PS + GPU, "", ""]):
            self.assertEqual(sf.app_uid(), 12345)
            self.assertFalse(sf.gpu_present(12345))
            self.assertTrue(sf.gpu_present(12345))
            with self.assertRaises(sf.MeasurementError):
                sf.gpu_present(12345)
            with self.assertRaises(sf.MeasurementError):
                sf.app_uid()

    def run_cli(self, dumps, listings=(LISTING,) * 3, processes=(PS,) * 3, layer=LAYER):
        timings, layers, status = map(iter, (dumps, listings, processes))
        commands = {
            "cmd package list packages -U " + sf.APP: iter(["package:" + sf.APP + " uid:12345"]),
            f"dumpsys SurfaceFlinger --list | grep -F -e {sf.PREFIX} -e 'PadDesk frame#' || true": layers,
            f"dumpsys SurfaceFlinger --latency '{layer}'": timings,
            "ps -A -o UID,PID,PPID,NAME | grep '^ *12345 ' || true": status,
        }

        def read(command):
            response = next(commands[command])
            if isinstance(response, Exception):
                raise response
            return response

        output = io.StringIO()
        with patch.object(sf, "select_device") as select, patch.object(sf, "check_front") as front, \
                patch.object(sf, "shell", side_effect=read), patch.object(sf, "time") as clock, \
                contextlib.redirect_stdout(output):
            clock.monotonic.return_value = 100.0

            def wait(seconds):
                clock.monotonic.return_value += seconds

            clock.sleep.side_effect = wait
            code = sf.main(["--seconds", "1"])
            select.assert_called_once_with()
            self.assertTrue(front.called)
            if code == 0:
                self.assertEqual(front.call_count, 3)
                self.assertEqual([call.args[0] for call in clock.sleep.call_args_list], [0.5, 0.5])
        raw = output.getvalue()
        for private in (sf.APP, "12345", "55555", "22222", "4819", "parentId", "VRI-", SURFACE, "67890"):
            self.assertNotIn(private, raw)
        result = json.loads(raw)
        self.assertEqual(code, int("error" in result))
        return result

    def test_surface_latency_quoted_and_switches_rejected(self):
        both = LISTING + SURFACE_LISTING
        result = self.run_cli([dump(10), dump(10, 20), dump(20, 30)], (both,) * 3, layer=SURFACE)
        self.assertEqual(result["presentations"], 2)
        self.assertEqual(result["present_fps"], 100)
        for initial, changed, expected in ((both, LISTING, SURFACE), (LISTING, both, LAYER),
                                           (both, both.replace("#67890", "#98"), SURFACE),
                                           (both, both + "PadDesk frame#89", SURFACE)):
            with self.subTest(changed=changed):
                result = self.run_cli([dump(10), dump(10, 20, 30)], (initial, changed), layer=expected)
                self.assertIn("error", result)

    def test_overlap_and_prior_frames(self):
        result = self.run_cli([dump(5, 10), dump(10, 110, 100, 110), dump(110, 140, 120)],
                              processes=(PS, PS + GPU, PS))
        self.assertEqual(result, {"elapsed_seconds": 1, "valid_seconds": 0.04, "presentations": 4,
                                  "present_fps": 75, "interval_p95_ms": 20, "period_ns": 8_333_333,
                                  "pntgpu_seen": True})

    def test_refresh_change_idle_poll_and_percentile(self):
        result = self.run_cli([dump(100), dump(100), dump(100, *range(110, 310, 10), 350,
                                                           period=16_666_666)])
        self.assertEqual(result["interval_p95_ms"], 10)
        self.assertEqual(result["presentations"], 21)
        self.assertIsNone(result["period_ns"])
        self.assertFalse(result["pntgpu_seen"])

    def test_gap_reset_or_idle(self):
        for dumps in ([dump(100), dump(150, 160)], [dump(100), dump(1, 2)],
                      [dump(100), dump(100), dump(100, 110)]):
            with self.subTest(dumps=dumps):
                self.assertIn("error", self.run_cli(dumps))

    def test_recreated_or_ambiguous_layer(self):
        changed = LISTING.replace("#12345", "#88888")
        for listing in (changed, changed + LISTING):
            with self.subTest(listing=listing):
                self.assertIn("error", self.run_cli([dump(10), dump(10, 20, 30)], (LISTING, listing)))

    def test_redact_failure(self):
        error = subprocess.CalledProcessError(1, "latency " + LAYER)
        self.assertIn("error", self.run_cli([error]))


if __name__ == "__main__":
    unittest.main()
