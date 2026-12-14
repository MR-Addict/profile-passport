#!/usr/bin/env python3
"""Watch the USB console without resetting the badge. Never persist raw serial data."""

import argparse
import json
import re
import time

FIELDS = ("t frames mean_us max_us heap min largest stack ble packets battery motion keys "
          "phase sleeping brightness sleep_ms").split()
ERROR = re.compile(r"Guru Meditation|panic'ed|Task watchdog|assert failed|abort\(\)|Brownout detector", re.I)


EVENTS = {
    "cael: Running:": "startup",
    "cael: Event frame transferred": "painted",
    "cael: Key frame": "key_frame",
    "cael.ble: Power hint changed": "power_hint",
    "cael: power phase=0": "power_normal",
    "cael: power phase=1": "power_fading",
    "cael: power phase=2": "power_sleep",
    "cael: power phase=3": "power_wake",
    "cael: power phase=4": "power_dim",
    "cael.ble: Advertising": "advertising",
    "cael.ble: Central connected": "connected",
    "cael.ble: Pairing code on display": "pairing",
    "cael.ble: Encrypted owner link ready": "authenticated",
    "cael.ble: Report subscribed": "report_subscribed",
    "cael.ble: Report read": "report_read",
    "cael: Local edit": "local_edit",
    "cael.ble: Command applied": "command_applied",
    "cael.ble: Report submitted": "report_submitted",
    "cael.ble: Disconnected": "disconnected",
    "cael.audio: Audio unavailable": "audio_unavailable",
    "cael.audio: Codec suspend failed": "audio_suspend_failed",
    "cael: Buttons unavailable": "buttons_unavailable",
    "cael: BLE unavailable": "ble_unavailable",
}


def event_record(line):
    for marker, event in EVENTS.items():
        if marker not in line:
            continue
        item = {"event": event}
        if event == "key_frame":
            match = re.match(r" us=([0-9]{1,19})\b", line.split(marker, 1)[1])
            if not match:
                return None
            item["elapsed_us"] = int(match.group(1))
        elif event in ("local_edit", "command_applied", "report_submitted"):
            # Whitelist the device's monotonic timestamp alone. An accepted
            # notification submission does not prove reception on the Mac.
            match = re.match(r" device_us=(\d{1,19})\b", line.split(marker, 1)[1])
            if match:
                item["device_us"] = int(match.group(1))
        return item
    return None


def parse(line):
    if "cael: health " not in line:
        return None
    fields = dict(re.findall(r"([a-z_]+)=(-?\d+)", line.split("cael: health ", 1)[1]))
    if not all(key in fields for key in FIELDS):
        return None
    return {key: int(fields[key]) for key in FIELDS}


def display_fault(row, previous=None):
    if (row["phase"] not in range(5) or row["sleeping"] != int(row["phase"] == 2) or
            row["brightness"] not in range(101) or row["sleep_ms"] < 0 or row["frames"] < 0):
        return True
    if row["sleeping"] and row["brightness"]:
        return True
    if previous and previous["sleeping"] and row["sleeping"]:
        delta = row["t"] - previous["t"]
        if delta > 0 and row["sleep_ms"] == delta and row["frames"]:
            return True
    # The first interval containing a transition can include active frames.
    # Conversely a full dark interval must have zero rendering cost.
    return row["frames"] == 0 and not (
        row["sleeping"] and row["sleep_ms"] and not row["mean_us"] and not row["max_us"])


def key_timings(key_us):
    # Nearest-rank percentile of actual samples, not per-interval averages.
    samples = sorted(key_us)
    p95 = samples[(95 * len(samples) - 1) // 100] / 1000 if samples else None
    return dict(key_samples=len(samples), key_p95_ms=p95,
                key_max_ms=samples[-1] / 1000 if samples else None)


def summarize(data, elapsed, faults, key_us=()):
    result = dict(seconds=round(elapsed, 1), reports=len(data), faults=faults, **key_timings(key_us))
    if not data:
        return result
    gaps = [(b["t"] - a["t"]) / 1000 for a, b in zip(data, data[1:])]
    frames = sum(r["frames"] for r in data)
    result.update(
        observed_device_seconds=(data[-1]["t"] - data[0]["t"]) / 1000,
        reboots=sum(gap <= 0 for gap in gaps),
        max_gap_seconds=max(gaps, default=0),
        frames=frames,
        zero_frame_reports=sum(r["frames"] == 0 for r in data),
        display_faults=sum(display_fault(r, data[i - 1] if i else None)
                           for i, r in enumerate(data)),
        mean_us=round(sum(r["mean_us"] * r["frames"] for r in data) / max(frames, 1)),
        max_us=max(r["max_us"] for r in data),
        heap_start=data[0]["heap"], heap_end=data[-1]["heap"],
        min_heap=min(r["min"] for r in data),
        min_largest_block=min(r["largest"] for r in data),
        min_stack=min(r["stack"] for r in data),
        key_presses=sum(r["keys"] for r in data),
        authenticated_reports=sum(r["ble"] == 2 for r in data),
        packets_delta=data[-1]["packets"] - data[0]["packets"],
        battery_start=data[0]["battery"], battery_end=data[-1]["battery"],
        motion=bool(data[-1]["motion"]),
        sleeping_reports=sum(r["sleeping"] == 1 for r in data),
        sleep_ms=sum(r["sleep_ms"] for r in data),
        brightness_min=min(r["brightness"] for r in data),
        brightness_max=max(r["brightness"] for r in data),
        brightness_end=data[-1]["brightness"],
        phase_end=data[-1]["phase"],
    )
    return result


def healthy(result, seconds):
    return (result["reports"] > 0 and not result["faults"] and not result["reboots"] and
            result["max_gap_seconds"] <= 21 and result["observed_device_seconds"] >= seconds - 22 and
            not result["display_faults"])


def watch(port, seconds):
    import serial
    data = []
    key_us = []
    faults = 0
    start = time.monotonic()
    dev = serial.Serial(baudrate=115200, timeout=0.5, exclusive=True)
    dev.dtr = dev.rts = False
    dev.port = port
    with dev:
        while time.monotonic() - start < seconds:
            line = dev.readline(1024).decode("utf-8", "replace")
            if ERROR.search(line):
                faults += 1
                print('{"error":"device fault"}', flush=True)
            item = event_record(line)
            if item:
                if item["event"] == "key_frame":
                    key_us.append(item["elapsed_us"])
                print(json.dumps(item), flush=True)
            row = parse(line)
            if row:
                data.append(row)
                print(json.dumps(row, separators=(",", ":")), flush=True)
    result = summarize(data, time.monotonic() - start, faults, key_us)
    print(json.dumps({"summary": result}, ensure_ascii=False), flush=True)
    if not healthy(result, seconds):
        raise SystemExit(1)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port")
    parser.add_argument("--seconds", type=int, default=60)
    args = parser.parse_args()
    watch(args.port, args.seconds)
