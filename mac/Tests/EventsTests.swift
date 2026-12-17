import Foundation

func eventsFixtures() {
    let t = Date(timeIntervalSince1970: 1_770_000_000)
    precondition(Event.Kind.failed.rawValue == 5 && Event.Kind.celebrate.rawValue == 6 &&
                 Event.Kind.stretch.rawValue == 7)
    let mappings: [(String, Event.Kind, String)] = [
        ("start", .started, "E2,4"), ("finish", .finished, "E2,1"),
        ("interrupt", .interrupted, "E2,2"), ("plane", .manual, "E2,3"),
        ("fail", .failed, "E2,5"), ("celebrate", .celebrate, "E2,6"),
        ("stretch", .stretch, "E2,7"),
    ]
    for (word, kind, line) in mappings {
        precondition(kind.line == line)
        guard let event = Event.fromEmit(args: [word, "github", "run-42"], now: t) else {
            preconditionFailure("missing emit for \(word)")
        }
        precondition(event.kind == kind && event.timestamp == t.timeIntervalSince1970 && !event.id.isEmpty)
        let json = String(decoding: try! JSONEncoder().encode(event), as: UTF8.self)
        precondition(!json.contains("github") && !json.contains("run-42"))
    }
    for bad in [[], ["bogus"], ["fail", ""], ["fail", "ci", ""],
                ["fail", "a", "b", "c"], ["cael-emit"]] {
        precondition(Event.fromEmit(args: bad, now: t) == nil)
    }
    let direct = Event.fromEmit(args: ["fail", "ci", "#123"], now: t)!
    let named = Event.fromEmit(args: ["cael-emit", "fail", "ci", "#123"], now: t)!
    precondition(direct == named)
    let other = Event.fromEmit(args: ["fail", "ci", "#124"], now: t)!
    precondition(direct.id != other.id)
    // Identical source+id pairs start and finish the same anonymous turn.
    let start = Event.fromEmit(args: ["start", "ci", "turn"], now: t)!
    let finish = Event.fromEmit(args: ["finish", "ci", "turn"], now: t)!
    precondition(start.id == finish.id && start.kind == .started && finish.kind == .finished)
    // Missing source/id falls back to a fresh anonymous UUID.
    let firstStretch = Event.fromEmit(args: ["stretch"], now: t)!
    let secondStretch = Event.fromEmit(args: ["stretch"], now: t)!
    precondition(firstStretch.kind == .stretch && firstStretch.id != secondStretch.id)
    let firstSource = Event.fromEmit(args: ["celebrate", "github"], now: t)!
    let secondSource = Event.fromEmit(args: ["celebrate", "github"], now: t)!
    precondition(firstSource.id != secondSource.id)

    var ledger = Ledger()
    precondition(ledger.accept(start, now: t))
    precondition(ledger.accept(finish, now: t))
    precondition(ledger.inProgress == 0 && ledger.completed == 1)
    let working = Event.fromEmit(args: ["start", "ci", "turn-2"], now: t)!
    precondition(ledger.accept(working, now: t))
    precondition(ledger.inProgress == 1 && ledger.completed == 1)
    for (word, kind) in [("fail", Event.Kind.failed), ("celebrate", .celebrate), ("stretch", .stretch)] {
        let event = Event.fromEmit(args: [word, "src", "id-\(word)"], now: t)!
        precondition(event.kind == kind)
        precondition(ledger.accept(event, now: t))
        precondition(!ledger.accept(event, now: t))
        precondition(ledger.inProgress == 1 && ledger.completed == 1)
    }
    let plane = Event.fromEmit(args: ["cael-emit", "plane"], now: t)!
    precondition(plane.kind == .manual)
    precondition(ledger.accept(plane, now: t))
    precondition(!ledger.accept(plane, now: t))
    precondition(ledger.inProgress == 1 && ledger.completed == 1)
    let stale = Event.fromEmit(args: ["stretch", "src", "stale"], now: t.addingTimeInterval(-5))!
    precondition(!ledger.accept(stale, now: t))
    let fresh = Event.fromEmit(args: ["stretch", "src", "fresh"], now: t.addingTimeInterval(-4.9))!
    precondition(ledger.accept(fresh, now: t))
    let future = Event.fromEmit(args: ["stretch", "src", "future"], now: t.addingTimeInterval(11))!
    precondition(!ledger.accept(future, now: t))
    let encoded = try! JSONEncoder().encode(ledger)
    let restored = try! JSONDecoder().decode(Ledger.self, from: encoded)
    precondition(restored == ledger && restored.inProgress == 1 && restored.completed == 1)
    // Older spool state without the transient dedupe set still decodes.
    let legacy = Data(#"{"day":0,"active":{},"closed":{}}"#.utf8)
    guard let old = try? JSONDecoder().decode(Ledger.self, from: legacy) else {
        preconditionFailure("legacy ledger decode failed")
    }
    precondition(old.inProgress == 0 && old.completed == 0)
}

func stretchFixtures() {
    precondition(StretchTracker.defaultThreshold == 3000)
    let t = Date(timeIntervalSince1970: 1_770_000_000)
    var tracker = StretchTracker()
    precondition(!tracker.update(presence: .working, sleeping: false, at: t))
    precondition(!tracker.update(presence: .working, sleeping: false, at: t.addingTimeInterval(2999)))
    precondition(tracker.update(presence: .working, sleeping: false, at: t.addingTimeInterval(3000)))
    precondition(!tracker.update(presence: .working, sleeping: false, at: t.addingTimeInterval(3000)))
    precondition(!tracker.update(presence: .working, sleeping: false, at: t.addingTimeInterval(5999)))
    precondition(tracker.update(presence: .working, sleeping: false, at: t.addingTimeInterval(6000)))
    precondition(tracker.update(presence: .working, sleeping: false, at: t.addingTimeInterval(9500)))
    precondition(!tracker.update(presence: .working, sleeping: false, at: t.addingTimeInterval(11999)))

    var away = StretchTracker()
    precondition(!away.update(presence: .working, sleeping: false, at: t))
    precondition(!away.update(presence: .working, sleeping: false, at: t.addingTimeInterval(2000)))
    precondition(!away.update(presence: .away, sleeping: false, at: t.addingTimeInterval(2100)))
    precondition(!away.update(presence: .working, sleeping: false, at: t.addingTimeInterval(2200)))
    precondition(!away.update(presence: .working, sleeping: false, at: t.addingTimeInterval(5199)))
    precondition(away.update(presence: .working, sleeping: false, at: t.addingTimeInterval(5200)))

    var sleepy = StretchTracker()
    precondition(!sleepy.update(presence: .working, sleeping: false, at: t))
    precondition(!sleepy.update(presence: .working, sleeping: true, at: t.addingTimeInterval(1000)))
    precondition(!sleepy.update(presence: .working, sleeping: false, at: t.addingTimeInterval(1100)))
    precondition(!sleepy.update(presence: .working, sleeping: false, at: t.addingTimeInterval(4099)))
    precondition(sleepy.update(presence: .working, sleeping: false, at: t.addingTimeInterval(4100)))

    var locked = StretchTracker()
    precondition(!locked.update(presence: .working, sleeping: false, at: t))
    precondition(!locked.update(presence: .locked, sleeping: false, at: t.addingTimeInterval(500)))
    precondition(!locked.update(presence: .working, sleeping: false, at: t.addingTimeInterval(600)))
    precondition(!locked.update(presence: .working, sleeping: false, at: t.addingTimeInterval(3599)))
    precondition(locked.update(presence: .working, sleeping: false, at: t.addingTimeInterval(3600)))
    print("PASS cael-emit parsing, transient Ledger events and StretchTracker threshold/reset")
}
