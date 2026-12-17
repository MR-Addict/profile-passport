import Foundation
import AppKit
import SwiftUI

func fixtures() throws {
    let base = 1_770_000_000
    let t = Date(timeIntervalSince1970: TimeInterval(base))
    let sevenDays = #"{ "primary":{"windowDurationMins":10080,"usedPercent":12,"resetsAt":1770100000} }"#
    let both = #"{"rateLimitsByLimitId":{"codex":{"primary":{"windowDurationMins":300,"usedPercent":105}, "secondary":{"windowDurationMins":10080,"usedPercent":-3}}}}"#
    func quota(_ bucket: String) throws -> Quota {
        try Quota.decode(Data(#"{"rateLimitsByLimitId":{"codex":\#(bucket)}}"#.utf8), at: base)
    }
    let single = try quota(sevenDays)
    precondition((try? Quota.decode(Data(#"{"rateLimits":\#(sevenDays)}"#.utf8), at: base)) == nil)
    precondition(single.wire == "1770000000,10080,88,1770100000,0,-1,0")
    precondition(!single.stale(at: base + 180) && single.stale(at: base + 181))
    let dual = try Quota.decode(Data(both.utf8), at: base)
    precondition(dual.wire == "1770000000,10080,100,0,300,0,0")
    let short = try quota(#"{"primary":{"windowDurationMins":300,"usedPercent":100,"resetsAt":1770000005}}"#)
    precondition(short.wire == "1770000000,0,-1,0,300,0,1770000005" && short.stale(at: base + 5))
    precondition((try? quota(#"{"primary":null}"#)) == nil)
    precondition((try? quota(#"{"limitId":"other","primary":{"windowDurationMins":300,"usedPercent":0}}"#)) == nil)
    let state = Snapshot(presence: .locked, active: 2, today: 8, quota: single)
    let frame = state.line(at: t, zone: TimeZone(secondsFromGMT: 8 * 3600)!)
    precondition(frame == "S2,1770000000,480,2,2,8,1770000000,10080,88,1770100000,0,-1,0")
    var pending = Outbox()
    pending.update(frame)
    var packet = pending.next(limit: 7)!
    pending.update("old")
    pending.update("new")
    pending.post(.started)
    pending.post(.manual)
    pending.post(.interrupted)
    pending.post(.finished)
    while let bytes = pending.next(limit: 7) {
        precondition(bytes.count <= 7)
        packet.append(bytes)
    }
    precondition(String(decoding: packet, as: UTF8.self) == frame + "\nnew\nE2,4\nE2,3\nE2,2\nE2,1\n")
    badge_init(0, 0)
    precondition(frame.withCString { badge_receive(0, $0) } == 0)
    badge_link(1, 1)
    precondition(frame.withCString { badge_receive(2, $0) } == 1)
    precondition("E2,1".withCString { badge_receive(3, $0) } == 1)
    print("PASS quota windows, reset, staleness, BLE fragmentation, shared protocol")

    let root = FileManager.default.temporaryDirectory.appendingPathComponent(UUID().uuidString)
    let spool = EventSpool(root: root)
    defer { try? FileManager.default.removeItem(at: root) }
    var ledger = Ledger()
    func make(_ kind: String, _ id: String = "TURN", at time: Date = t) -> Event {
        let raw = #"{"hook_event_name":"\#(kind)","turn_id":"\#(id)","session_id":"SESSION","prompt":"TOP SECRET","last_assistant_message":"NOT PUBLIC","cwd":"PRIVATE"}"#
        return Event.fromHook(Data(raw.utf8), now: time)!
    }
    let sample = make("UserPromptSubmit")
    let anonymous = String(decoding: try JSONEncoder().encode(sample), as: UTF8.self)
    for key in ["TOP SECRET", "NOT PUBLIC", "TURN", "SESSION", "PRIVATE"] { precondition(!anonymous.contains(key)) }
    precondition(Event.fromHook(Data("{}".utf8)) == nil)
    try spool.post(sample)
    try spool.post(sample)
    try spool.post(make("UserPromptSubmit", "2"))
    var events = try spool.drain(&ledger, now: t)
    precondition(events == [.started, .started] && ledger.inProgress == 2 && ledger.completed == 0)
    try spool.post(make("Stop"))
    try spool.post(make("Interrupt", "2"))
    events = try spool.drain(&ledger, now: t)
    precondition(events.count == 2 && ledger.inProgress == 0 && ledger.completed == 1)
    ledger = spool.restore()
    try spool.post(make("Stop"))
    try spool.post(make("UserPromptSubmit", "2"))
    events = try spool.drain(&ledger, now: t)
    precondition(events.isEmpty && ledger.completed == 1 && ledger.inProgress == 0)
    try spool.post(make("UserPromptSubmit", "3"))
    events = try spool.drain(&ledger, now: t.addingTimeInterval(60))
    precondition(events.isEmpty && ledger.inProgress == 1)
    ledger.expire(t.addingTimeInterval(7201))
    precondition(ledger.inProgress == 0)
    ledger.expire(t.addingTimeInterval(86400))
    precondition(ledger.completed == 0)
    print("PASS anonymous hooks, duplicate and parallel turns, out-of-order delivery, replay, day rollover, expiry")
}

signal(SIGPIPE, SIG_IGN)
try fixtures()
eventsFixtures()
stretchFixtures()
weatherFixtures()
powerFixtures()
deviceFixtures()
if CommandLine.arguments.contains("--live") {
    let quota = try CodexClient.read { print("Codex hooks", $0.rawValue) }
    print("LIVE quota windows (minutes)", quota.windows.map(\.minutes))
} else {
    try MainActor.assumeIsolated {
        NSApplication.shared.setActivationPolicy(.prohibited)
        try menuLayoutTests()
    }
}
