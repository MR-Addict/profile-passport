import unittest
from tools.observe import EVENTS, event_record, healthy, parse, summarize


DARK = ("I (40100) cael: health t=40000 frames=0 mean_us=0 max_us=0 heap=100000 "
        "min=92000 largest=88000 stack=8500 ble=2 packets=7 battery=92 motion=0 keys=0 "
        "phase=2 sleeping=1 brightness=0 sleep_ms=10000")


class ConsoleTests(unittest.TestCase):
    def test_v2_timing_records_are_whitelisted(self):
        self.assertIsNone(event_record("C2,111,88,2,4"))
        self.assertEqual(event_record("I (20) cael.ble: Command applied device_us=20485 secret=11"),
                         {"event": "command_applied", "device_us": 20485})
        self.assertEqual(event_record("cael.ble: Report submitted device_us=18445698765\x1b[0m"),
                         {"event": "report_submitted", "device_us": 18445698765})
        self.assertEqual(event_record("cael.ble: Report read device_us=25"),
                         {"event": "report_read"})
        self.assertEqual(event_record("cael.ble: Service changed"),
                         {"event": "service_changed"})
        self.assertEqual(event_record("cael.ble: Report subscribed"),
                         {"event": "report_subscribed"})

    def test_no_raw_logs(self):
        self.assertIsNone(parse("unrelated private data"))
        self.assertIsNone(parse("cael: health t=25 frames=5"))
        health = parse("I (1700) cael: health t=1600 frames=10 mean_us=1234 max_us=3456 "
                       "heap=100000 min=12000 largest=25600 stack=8240 ble=1 packets=0 "
                       "battery=-1 motion=1 keys=3 unrelated=54")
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
        self.assertNotIn("sleep_ms", result)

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
        self.assertIsNone(parse(DARK.split(" sleep_ms=")[0]))
        legacy = parse(DARK.split(" phase=")[0])
        for invalid in (legacy, dict(dark, brightness=2), dict(dark, mean_us=18),
                        dict(dark, sleep_ms=0), dict(dark, sleeping=0, phase=0)):
            self.assertFalse(healthy(summarize([invalid], 10, 0), 10))
        self.assertFalse(healthy(summarize([], 10, 0), 10))
        self.assertFalse(healthy(summarize([dark], 10, 1), 10))
        self.assertFalse(healthy(summarize([dark, dict(dark, t=90000)], 60, 0), 60))
        unexpected = dict(dark, t=50000, frames=1, mean_us=20000, max_us=20000)
        self.assertFalse(healthy(summarize([dark, unexpected], 20, 0), 20))
