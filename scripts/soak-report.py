#!/usr/bin/env python3
"""Summarize numeric telemetry only. Can read a log while observe.py writes it."""
import argparse
from collections import Counter
import json
from pathlib import Path
from statistics import median
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'firmware/tools'))
from observe import FIELDS, display_fault, key_timings


def records(path):
    for line in path.read_bytes().splitlines(keepends=True):
        if not line.endswith(b'\n'):
            break
        yield json.loads(line)


def read_log(path):
    rows, events, key_us = [], Counter(), []
    for item in records(path):
        if 'event' in item:
            events[item['event']] += 1
            if item['event'] == 'key_frame':
                elapsed = item.get('elapsed_us')
                if type(elapsed) is not int or elapsed < 0:
                    raise SystemExit("Invalid key latency sample.")
                key_us.append(elapsed)
        elif 'error' in item:
            events['fault'] += 1
        elif 't' in item:
            if any(type(item.get(field)) is not int for field in FIELDS):
                raise SystemExit("Incomplete or invalid health report.")
            rows.append(item)
    if len(rows) < 2:
        raise SystemExit("Waiting for two health reports.")
    return rows, events, key_us


def health(rows, events, key_us=()):
    gaps = [(b['t']-a['t'])/1000 for a,b in zip(rows, rows[1:])]
    rates = [r['frames']/dt for dt, r in zip(gaps, rows[1:]) if 9.9 < dt < 10.2]
    active = [r for r in rows if r['ble'] == 2]
    samples = [r['battery'] for r in rows if r['t'] > 30000 and r['battery'] >= 0]
    frames = sum(r['frames'] for r in rows)
    if not frames and not all(r['sleeping'] and r['brightness'] == 0 for r in rows):
        raise SystemExit("No frames rendered outside standby")
    mean_us = sum(r['frames']*r['mean_us'] for r in rows)/max(1,frames)
    failures = sum(events[k] for k in [
        'fault', 'buttons_unavailable', 'ble_unavailable', 'audio_unavailable', 'audio_suspend_failed'
    ])
    peak = max(r['max_us'] for r in rows)
    restarts = max(events['startup']-1, sum(d <= 0 for d in gaps))
    total = (rows[-1]['t']-rows[0]['t'])/1000
    display_failures = sum(display_fault(row, rows[i-1] if i else None) for i, row in enumerate(rows))
    ok = total >= 3600 and failures == 0 and display_failures == 0 and restarts == 0 and max(gaps) <= 21
    last = rows[-1]
    result = dict(seconds=round(total,3), reports=len(rows), stable=ok, faults=failures,
                restarts=restarts, max_gap=round(max(gaps),3), frames=frames, mean_ms=round(mean_us/1000,3),
                peak_ms=round(peak/1000,3), windows_over_100ms=sum(r['max_us']>100000 for r in rows),
                median_fps=round(median(rates),2) if rates else None,
                peak_fps=round(max(rates),2) if rates else None,
                fast_windows=sum(rate>=19.5 for rate in rates), windows=len(rates),
                min_heap=min(r['min'] for r in rows), min_largest_block=min(r['largest'] for r in rows),
                min_stack=min(r['stack'] for r in rows), heap_last=last['heap'],
                heap_tail_median=int(median([r['heap'] for r in rows[-30:]])),
                packets=last['packets']-rows[0]['packets'], ble_reports=len(active), last_ble=last['ble'],
                connections=events['connected'], disconnections=events['disconnected'],
                painted=events['painted'], keys=sum(r['keys'] for r in rows),
                battery_start=samples[0] if samples else None, battery_end=samples[-1] if samples else None)
    dark = [b for a, b in zip(rows, rows[1:]) if a['sleeping'] and b['sleeping']
            and b['sleep_ms'] == b['t'] - a['t'] and b['sleep_ms'] > 0]
    lit = [(b, b['frames']/dt) for dt, a, b in zip(gaps, rows, rows[1:]) if 9.9 < dt < 10.2
           and not b['sleep_ms'] and a['phase'] == b['phase'] == 0 and a['ble'] == b['ble'] == 2]
    awake = [rate for _, rate in lit]
    fast = [r for r, rate in lit if rate >= 19.5]
    cost = sum(r['frames'] * r['mean_us'] for r in fast)
    count = sum(r['frames'] for r in fast)
    result.update(**key_timings(key_us), active_windows=len(fast), lit_windows=len(lit),
                  active_mean_ms=round(cost / count / 1000, 3) if count else None,
                  active_fps=round(median(rate for rate in awake if rate >= 19.5), 2) if fast else None,
                  lit_peak_ms=max((r['max_us']/1000 for r, _ in lit), default=None))
    result.update(display_faults=display_failures, dark_intervals=len(dark),
                  sleep_seconds=round(sum(r['sleep_ms'] for r in rows[1:])/1000, 3),
                  dark_frames=sum(r['frames'] for r in dark),
                  dark_brightness=max((r['brightness'] for r in dark), default=None),
                  awake_fps=round(median(awake), 2) if awake else None)
    return result


def latency(path):
    samples = list(records(path))
    result = {}
    for kind in ('submit', 'stop', 'interrupt'):
        values = [r['observed_ms'] for r in samples if r['change'] == kind]
        if values:
            result[kind] = dict(n=len(values), median_ms=round(median(values),1), max_ms=max(values))
    return result


def replay(rows):
    # This file may be shared. Only embed validated, numeric display metrics,
    # never serial events, user configuration, raw logs or local paths.
    samples = []
    for a, b in zip(rows, rows[1:]):
        dt = b['t'] - a['t']
        if dt <= 0:
            raise SystemExit("A single boot is required for the replay.")
        samples.append([b['t'] - rows[0]['t'], round(1000 * b['frames'] / dt, 2),
                        b['mean_us']/1000 if b['frames'] else None,
                        b['max_us']/1000 if b['frames'] else None,
                        round(b['heap']/1024, 2), round(b['min']/1024, 2),
                        b['phase'], b['ble'] == 2])
    template = Path(__file__).with_name('soak.html').read_text()
    return template.replace('/*SAMPLES*/[]', json.dumps(samples, separators=(',', ':')))


def markdown(s):
    def row(caption, field, unit=''):
        v = s[field]
        return f"| {caption} | " + (f"{v}{unit}" if v is not None else '—') + " |"

    if s['seconds'] < 3600:
        verdict = "本次观察不足一小时，指标仅覆盖下表中的实测时段。"
    else:
        verdict = "连续运行检查" + ("通过。" if s['stable'] else "未通过，请检查异常计数及采样间隔。")
    parts = ["# 工牌实机运行记录", "", verdict, "",
             "| 指标 | 实测 |", "| --- | ---: |",
             row("设备运行时间跨度", "seconds", " 秒"), row("健康报告", "reports", " 次"),
             row("最大报告间隔", "max_gap", " 秒"), row("重启", "restarts", " 次"), row("故障", "faults", " 次"),
             row("刷新次数", "frames", " 帧"), row("绘制与传输平均耗时", "mean_ms", " ms"),
             row("绘制与传输峰值耗时", "peak_ms", " ms"), row("出现过超过 100 ms 的帧的报告数", "windows_over_100ms"),
             row("十秒区间帧率中位数", "median_fps", " fps"), row("十秒区间最高帧率", "peak_fps", " fps"),
             f"| 达到 19.5 fps 的十秒区间 | {s['fast_windows']} / {s['windows']} |",
             row("其中在线正常亮屏区间", "active_windows"),
             row("这些区间的帧率中位数", "active_fps", " fps"),
             row("这些区间的平均绘制与传输耗时", "active_mean_ms", " ms"),
             row("最小可用堆", "min_heap", " B"), row("最大连续可分配块的最低值", "min_largest_block", " B"),
             row("主任务栈最小余量", "min_stack", " B"), row("最后可用堆", "heap_last", " B"),
             row("最后 30 份报告可用堆中位数", "heap_tail_median", " B"),
             row("建立物理连接", "connections", " 次"), row("蓝牙断开", "disconnections", " 次"),
             row("加密连接样本数", "ble_reports"), row("校验通过的数据包增量", "packets"),
             row("处理动画消息后完成屏幕传输", "painted", " 次"), row("实体按键按下", "keys", " 次"),
             row("按键首帧样本", "key_samples", " 次"), row("按键首帧 P95", "key_p95_ms", " ms"),
             row("按键首帧最长耗时", "key_max_ms", " ms"),
             row("上电预热后电量", "battery_start", "%"), row("结束时电量", "battery_end", "%"), "",
             "从第一份到最后一份设备健康报告计时，每约十秒记录一次。绘制耗时按刷新帧数加权，包含全屏、分区和 SPI 传输等待。帧率按每个完整区间内实际刷新的帧数除以区间秒数计算。连续动画目标为 20 fps，按键和状态变化会触发额外重绘，空闲、私人仪表和节能状态会主动降帧。", "",
             "按键首帧从固件确认按下计至屏幕首帧传输结束，按原始样本从小到大排序，取第 95 百分位向上取整。未测机械行程、消抖时间及液晶光学响应。缺少样本的项目以横线表示。", "",
             "电量计启动时需要稳定，表中跳过前 30 秒。USB 同时供电，电量变化不能换算为电池续航。日志不包含额度、设备标识、配对码或工作内容。"]
    parts.extend(["", "## 待机专项", "", "| 指标 | 实测 |", "| --- | ---: |",
                  row("累计熄屏", "sleep_seconds", " 秒"),
                  row("完整熄屏区间", "dark_intervals", " 个"),
                  row("完整熄屏区间的总刷帧数", "dark_frames", " 帧"),
                  row("完整熄屏区间的背光指令最高值", "dark_brightness", "%"),
                  row("显示异常", "display_faults", " 次"),
                  row("在线正常亮屏区间（含空闲）", "lit_windows", " 个"),
                  row("在线正常亮屏的峰值耗时", "lit_peak_ms", " ms"),
                  row("在线正常亮屏的帧率中位数", "awake_fps", " fps"), "",
                  "累计熄屏从首份报告后开始计时。只有连续两次报告均为熄屏且设备记录的熄屏时间覆盖整个间隔，才计入完整熄屏区间。背光值是驱动指令。在线正常亮屏要求区间首尾均已认证、处于正常阶段且整个区间没有熄屏时间。全程峰值包含待机与唤醒等过渡。"])
    if s.get('latency'):
        parts.extend(["", "## 回合事件响应", "", "| 事件 | 匹配数 | 中位耗时 | 最长耗时 |",
                      "| --- | ---: | ---: | ---: |"])
        names = {'submit': '开始', 'stop': '完成', 'interrupt': '中断'}
        for k, data in s['latency'].items():
            parts.append(f"| {names[k]} | {data['n']} | {data['median_ms']} ms | {data['max_ms']} ms |")
        parts.extend(["", "Mac 端以菜单栏程序更新匿名回合计数的文件修改时间为起点。工牌处理动画消息且该帧的最后一次 SPI 传输完成后，观察程序通过 USB 收到标记。这两个时间来自同一台 Mac。", "",
                      "统计使用本地计数变化与显示标记的时间关联。忽略重连、间隔小于 300 毫秒的密集变化和无法单独匹配的样本，等待标记最多五秒。结果包含 USB 日志延迟，不含 Codex 发起 Hook 到 Mac 完成计数更新的时间。没有采集屏幕光学信号，不能证明每个事件的端到端时间。"])
    return '\n'.join(parts)+'\n'


if __name__ == '__main__':
    p = argparse.ArgumentParser()
    p.add_argument('log', nargs='?', type=Path, default=ROOT/'firmware/build/soak.jsonl')
    p.add_argument('--report', type=Path)
    p.add_argument('--replay', type=Path, help="Save an offline, interactive timeline")
    p.add_argument('--latency', type=Path)
    p.add_argument('--require-hour', action='store_true')
    a = p.parse_args()
    rows, events, keys = read_log(a.log)
    summary = health(rows, events, keys)
    if a.latency:
        summary['latency'] = latency(a.latency)
    print(json.dumps(summary))
    if a.require_hour and not summary['stable']:
        raise SystemExit(1)
    if a.report:
        a.report.write_text(markdown(summary))
    if a.replay:
        a.replay.write_text(replay(rows))
