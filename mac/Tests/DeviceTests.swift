import Foundation

private func bytes() -> Data {
    var packet = [UInt8](repeating: 0, count: 16)
    badge_report(&packet)
    return Data(packet)
}

func deviceFixtures() {
    badge_init(0, 0)
    badge_link(1, 1)
    var y0: Int32 = 0, y1: Int32 = 0
    var clock: UInt32 = 10
    func report() -> DeviceReport {
        _ = badge_tick(clock, &y0, &y1)
        clock += 50
        return DeviceReport.decode(bytes())!
    }
    // Walk the physical controls and feed every new CA12 value through
    // exactly the same decoder and state object as a live notification.
    var physical = DeviceSession()
    physical.receive(report(), at: 0)
    let before = physical.report!
    func key(_ id: Int32, hold: UInt32 = 70) {
        badge_key(clock, id, 1)
        clock += hold
        badge_key(clock, id, 0)
        physical.receive(report(), at: Double(clock) / 1000)
    }
    key(0)
    precondition(physical.report!.mood == (before.mood + 1) % 4)
    key(1, hold: 600)
    key(2)
    precondition(physical.report!.light == (before.light + 1) % 5)
    key(1)
    key(2)
    precondition(physical.report!.automatic != before.automatic)
    key(1)
    key(2)
    precondition(physical.report!.audio != before.audio)
    key(1, hold: 600)
    precondition(physical.report!.revision == 4)
    print("PASS physical key sequence through firmware and Swift: mood, brightness, standby, sound")
    badge_init(0, 0)
    badge_link(1, 1)
    clock = 10
    var session = DeviceSession()
    session.request(.light, 4)
    precondition(session.next(at: 0) == nil)
    let initial = report()
    precondition(initial.battery == nil && initial.revision == 0 && initial.automatic)
    let sample = bytes()
    for (offset, bad) in [(0, 0), (1, 3), (6, 3), (7, 201), (8, 5), (9, 101), (10, 4),
                          (11, 8), (12, 5), (13, 9), (14, 61), (15, 7)] {
        var damaged = sample
        damaged[offset] = UInt8(bad)
        precondition(DeviceReport.decode(damaged) == nil)
    }
    precondition(DeviceReport.decode(sample.dropLast()) == nil)
    precondition(DeviceReport.decode(sample + Data([0])) == nil)
    badge_sensors(86, 0, 0, 0)
    session.receive(report(), at: 0)
    precondition(session.report?.battery == 86)
    func ship(_ c: DeviceSession.Change) {
        let before = session.report!
        precondition(c.line.withCString { badge_receive(clock, $0) } == 1)
        precondition(session.report == before && session.pending != nil)
        session.receive(report(), at: c.started + 0.1)
        precondition(session.report!.value(c.field) == c.value && session.failure == nil && session.pending == nil)
    }
    for field in Setting.allCases {
        for n in -1...31 {
            let old = session.report!
            session.request(field, n)
            if let change = session.next(at: Double(clock) / 1000) {
                precondition(field.accepts(n))
                ship(change)
                precondition(session.report!.revision == (old.revision + 1))
            } else { precondition(!field.accepts(n) || old.value(field) == n) }
        }
    }
    session.request(.light, 1)
    let first = session.next(at: 50)!
    session.request(.light, 0)
    session.request(.light, 2)
    session.request(.audio, 0)
    precondition(session.next(at: 50) == nil)
    ship(first)
    let second = session.next(at: 51)!
    precondition(second.value == 2 && second.revision == first.revision + 1)
    ship(second)
    ship(session.next(at: 52)!)
    precondition(session.next(at: 52) == nil)
    var box = Outbox()
    box.update("old")
    box.edit(first)
    box.update("new")
    var wire = Data()
    while let b = box.next(limit: 3) { wire.append(b) }
    precondition(String(decoding: wire, as: UTF8.self) == first.line + "\nnew\n")
    // A physical edit wins even if the Mac learned of it only in the conflict reply.
    session.request(.light, 4)
    let stale = session.next(at: 53)!
    session.request(.mood, 2)
    let current = session.report!
    badge_key(clock, 0, 1)
    clock += 100
    badge_key(clock, 0, 0)
    precondition(stale.line.withCString { badge_receive(clock, $0) } == 0)
    session.receive(report(), at: 53.4)
    precondition(session.failure != nil && session.report!.light == 2)
    precondition(session.report!.mood == (current.mood + 1) % 4 && session.next(at: 54) == nil)
    let saved = badge_prefs()
    badge_init(0, saved)
    let restored = report()
    for field in Setting.allCases { precondition(restored.value(field) == session.report!.value(field)) }
    // A timeout triggers one read, then discards the entire link instead of replaying edits.
    session.request(.light, 4)
    precondition(session.next(at: 54) != nil)
    precondition(session.timeout(at: 55.9) == .none && session.timeout(at: 56) == .read)
    precondition(session.timeout(at: 57) == .none && session.timeout(at: 59) == .disconnect)
    session = DeviceSession()
    session.receive(restored, at: 60)
    precondition(session.next(at: 60) == nil && session.timeout(at: 72.9) == .none)
    precondition(session.timeout(at: 73) == .resubscribe && session.timeout(at: 94.9) == .none)
    var subscription = ReportSubscription.starting
    precondition(subscription.updated(notifying: true, ready: false) == .disable)
    precondition(subscription.updated(notifying: false, ready: false) == .enable)
    precondition(subscription.updated(notifying: true, ready: false) == .read)
    precondition(subscription.updated(notifying: true, ready: true) == .ignore)
    subscription = .clearing
    precondition(subscription.updated(notifying: false, ready: true) == .enable)
    precondition(subscription.updated(notifying: true, ready: true) == .ignore)
    precondition(subscription.updated(notifying: false, ready: true) == .fail)
    print("PASS bonded notification refresh, missing heartbeat, one repair, fixed expiry")
    precondition(session.timeout(at: 95) == .disconnect)
    var wrap = restored
    wrap.revision = 65535
    session.receive(wrap, at: 96)
    session.request(.light, 4)
    let edit = session.next(at: 96)!
    wrap.revision = 0
    wrap.light = 4
    wrap.command = edit.id
    wrap.result = 1
    session.receive(wrap, at: 96.1)
    precondition(session.pending == nil && session.failure == nil)
    print("PASS C2 / 16-byte CA12 round trips, malformed reports, rapid edits, conflict, persistence, retry, expiry, wrap")
}
