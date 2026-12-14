#!/usr/bin/env python3
"""Correlate aggregate local activity changes with the USB display completion marker.

Run beside observe.py. Nothing is injected into Codex, Station, or the badge.
Only single, unambiguous changes are matched. Output never contains timestamps,
account information, task identifiers, snippets, or any raw console data.
"""
import argparse
import json
import os
from pathlib import Path
import time

root = Path(__file__).resolve().parents[1]
ledger = Path.home()/'Library/Application Support/Cael Station/events-v1.json'


def counts():
    with ledger.open('rb') as f:
        mtime = os.fstat(f.fileno()).st_mtime_ns
        obj = json.load(f)
    return (len(obj['active']), sum(obj['closed'].values())), mtime


def watch(log, seconds):
    before, mtime = counts()
    end = time.monotonic() + seconds
    pending = None
    last = 0
    with log.open('rb') as serial:
        serial.seek(0, 2)
        while time.monotonic() < end:
            if ledger.stat().st_mtime_ns != mtime:
                after, mtime = counts()
                delta = (after[0]-before[0], after[1]-before[1])
                before = after
                kind = {(1,0): 'submit', (-1,1): 'stop', (-1,0): 'interrupt'}.get(delta)
                pending = (kind, mtime) if kind and mtime-last > 300_000_000 else None
                last = mtime
            pos = serial.tell()
            data = serial.readline()
            if not data.endswith(b'\n'):
                serial.seek(pos)
                time.sleep(.01)
                continue
            event = json.loads(data).get('event')
            if event in ('disconnected','connected','startup'):
                pending = None
            if event != 'painted' or not pending:
                continue
            kind, stamp = pending
            elapsed = (time.time_ns()-stamp)/1e6
            if 0 < elapsed <= 5000:
                print(json.dumps({'change':kind, 'observed_ms':round(elapsed,1)}), flush=True)
            pending = None


if __name__=='__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('log', type=Path, nargs='?', default=root/'firmware/build/soak.jsonl')
    p.add_argument('--seconds',type=int,default=120)
    args = p.parse_args()
    watch(args.log, args.seconds)
