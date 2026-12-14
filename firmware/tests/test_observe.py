import json
from pathlib import Path
import runpy
import unittest
from unittest.mock import Mock
from tools.observe import EVENTS, FIELDS, event_record, healthy, parse, summarize


DARK = ("I (40100) cael: health t=40000 frames=0 mean_us=0 max_us=0 heap=100000 "
        "min=92000 largest=88000 stack=8500 ble=2 packets=7 battery=92 motion=0 keys=0 "
        "phase=2 sleeping=1 brightness=0 sleep_ms=10000")


class ConsoleTests(unittest.TestCase):
    def test_press_to_frame_percentile(self):
        item = event_record("I (8) cael: Key frame us=41875 key=2 unrelated=99\x1b[0m")
        self.assertEqual(item, {"event": "key_frame", "elapsed_us": 41875})
        for bad in ("", "code=111111", "us=-90", "us=99999999999999999999", "us=12bad"):
            self.assertIsNone(event_record("cael: Key frame " + bad))
        health = [parse(DARK)]
        summary = summarize(health, 10, 0)
        self.assertIsNone(summary["key_p95_ms"])
        self.assertEqual(summary["key_samples"], 0)
        self.assertEqual(summarize(health, 10, 0, [41875])["key_p95_ms"], 41.875)
        result = summarize(health, 10, 0, range(20000, 0, -1000))
        self.assertEqual(result["key_samples"], 20)
        self.assertEqual(result["key_p95_ms"], 19)

    def test_v2_timing_records_are_whitelisted(self):
        self.assertIsNone(event_record("C2,111,88,2,4"))
        self.assertEqual(event_record("I (20) cael.ble: Command applied device_us=20485 secret=11"),
                         {"event": "command_applied", "device_us": 20485})
        self.assertEqual(event_record("cael.ble: Report submitted device_us=18445698765\x1b[0m"),
                         {"event": "report_submitted", "device_us": 18445698765})
        self.assertEqual(event_record("cael.ble: Report read device_us=25"),
                         {"event": "report_read"})
        self.assertEqual(event_record("cael.ble: Report subscribed"),
                         {"event": "report_subscribed"})

    def test_no_raw_logs(self):
        self.assertIsNone(parse("unrelated private data"))
        self.assertIsNone(parse("cael: health t=25 frames=5"))
        health = parse("I (1700) cael: health t=1600 frames=10 mean_us=1234 max_us=3456 "
                       "heap=100000 min=12000 largest=25600 stack=8240 ble=1 packets=0 "
                       "battery=-1 motion=1 keys=3 phase=0 sleeping=0 brightness=42 sleep_ms=0 unrelated=54")
        self.assertNotIn("unrelated", health)
        second = dict(health, t=11600, ble=2, packets=4, frames=20)
        result = summarize([health, second], 13.8, 0)
        self.assertEqual(result["frames"], 30)
        self.assertEqual(result["authenticated_reports"], 1)
        self.assertEqual(result["packets_delta"], 4)
        self.assertEqual(result["battery_end"], -1)
        self.assertEqual(result["reboots"], 0)
        self.assertEqual(summarize([second, health], 14, 0)["reboots"], 1)
        self.assertTrue(healthy(result, 14))
        self.assertEqual(result["sleep_ms"], 0)
        self.assertEqual(result["brightness_end"], 42)

    def test_complete_health_record_required(self):
        self.assertIsNone(parse(DARK.split(" phase=")[0]))
        for key in FIELDS:
            with self.subTest(field=key):
                truncated = " ".join(s for s in DARK.split() if not s.startswith(key + "="))
                self.assertIsNone(parse(truncated))

    def test_soak_report_requires_complete_intervals(self):
        soak = runpy.run_path(str(Path(__file__).resolve().parents[2] / "scripts/soak-report.py"))
        first = parse(DARK)
        second = dict(first, t=50000)
        log = Mock()
        log.read_bytes.return_value = (json.dumps(first) + "\n" + json.dumps(second) + "\n").encode()
        result = soak["health"](*soak["read_log"](log))
        self.assertEqual(result["dark_intervals"], 1)
        self.assertEqual(result["sleep_seconds"], 10)
        self.assertIn("累计熄屏", soak["markdown"](result))
        self.assertIsNone(result["key_p95_ms"])
        self.assertIsNone(result["active_mean_ms"])
        del second["brightness"]
        log.read_bytes.return_value = (json.dumps(first) + "\n" + json.dumps(second) + "\n").encode()
        with self.assertRaisesRegex(SystemExit, "Incomplete or invalid health report"):
            soak["read_log"](log)

    def test_soak_report_uses_individual_key_samples(self):
        soak = runpy.run_path(str(Path(__file__).resolve().parents[2] / "scripts/soak-report.py"))
        awake = dict(parse(DARK), phase=0, sleeping=0, brightness=22, sleep_ms=0,
                     frames=200, mean_us=23456, max_us=36000)
        items = [awake, dict(awake, t=50000), dict(awake, t=60000, frames=80)]
        items += [dict(event="key_frame", elapsed_us=t) for t in range(20000, 0, -1000)]
        log = Mock()
        log.read_bytes.return_value = (''.join(json.dumps(r)+'\n' for r in items)+'{"event":').encode()
        result = soak["health"](*soak["read_log"](log))
        self.assertEqual(result["key_samples"], 20)
        self.assertEqual(result["key_p95_ms"], 19)
        self.assertEqual(result["key_max_ms"], 20)
        self.assertEqual(result["active_windows"], 1)
        self.assertEqual(result["active_mean_ms"], 23.456)
        self.assertEqual(result["lit_peak_ms"], 36)
        self.assertEqual(result["active_fps"], 20)
        self.assertEqual(result["lit_windows"], 2)
        rows, _, _ = soak["read_log"](log)
        rows[1]["unrelated"] = "never published"
        replay = soak["replay"](rows)
        self.assertNotIn("never published", replay)
        self.assertNotIn("/*SAMPLES*/", replay)
        self.assertIn("[10000,20.0,23.456,36.0,", replay)
        with self.assertRaisesRegex(SystemExit, "single boot"):
            soak["replay"](rows[::-1])

    def test_sleep_is_a_valid_zero_frame_interval(self):
        first = parse(DARK + " unrelated=54")
        self.assertNotIn("unrelated", first)
        second = dict(first, t=50000, packets=9)
        result = summarize([first, second], 20, 0)
        self.assertTrue(healthy(result, 20))
        self.assertEqual(result["sleep_ms"], 20000)
        self.assertEqual(result["sleeping_reports"], 2)
        self.assertEqual(result["packets_delta"], 2)
        self.assertEqual(result["zero_frame_reports"], 2)
        self.assertEqual(result["mean_us"], 0)
        self.assertEqual(result["display_faults"], 0)
        self.assertEqual(result["brightness_end"], 0)
        self.assertEqual(EVENTS["cael.ble: Power hint changed"], "power_hint")
        self.assertEqual(EVENTS["cael: power phase=2"], "power_sleep")

    def test_partial_interval_and_wake(self):
        dark = parse(DARK)
        entering = dict(dark, t=30000, frames=75, mean_us=20000, max_us=24000, sleep_ms=5000)
        awake = dict(dark, t=50000, phase=3, sleeping=0, brightness=12,
                     frames=2, mean_us=40000, max_us=42000, sleep_ms=9900)
        result = summarize([entering, dark, awake], 30, 0)
        self.assertTrue(healthy(result, 30))
        self.assertEqual(result["sleep_ms"], 24900)
        self.assertEqual(result["frames"], 77)
        self.assertEqual(result["mean_us"], 20519)
        self.assertEqual(result["brightness_max"], 12)

    def test_dark_screen_does_not_mask_failures(self):
        dark = parse(DARK)
        for invalid in (dict(dark, brightness=2), dict(dark, mean_us=18),
                        dict(dark, sleep_ms=0), dict(dark, sleeping=0, phase=0)):
            self.assertFalse(healthy(summarize([invalid], 10, 0), 10))
        self.assertFalse(healthy(summarize([], 10, 0), 10))
        self.assertFalse(healthy(summarize([dark], 10, 1), 10))
        self.assertFalse(healthy(summarize([dark, dict(dark, t=90000)], 60, 0), 60))
        unexpected = dict(dark, t=50000, frames=1, mean_us=20000, max_us=20000)
        self.assertFalse(healthy(summarize([dark, unexpected], 20, 0), 20))
