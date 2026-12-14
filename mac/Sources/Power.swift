import AppKit
import CoreGraphics

struct PowerSettings: Equatable, Decodable {
    var idleMinutes = 30
    static let options = [15, 30, 60, 120, 0]
    private static let storage = "idleMinutes"

    static func load(_ defaults: UserDefaults = .standard) -> Self {
        let old = "displayPolicy.v1"
        if let data = defaults.data(forKey: old) {
            // Extract only the one Mac-owned timeout, then discard obsolete controls.
            if defaults.object(forKey: storage) == nil,
               let saved = try? JSONDecoder().decode(Self.self, from: data),
               options.contains(saved.idleMinutes) { saved.save(defaults) }
            defaults.removeObject(forKey: old)
        }
        guard let minutes = defaults.object(forKey: storage) as? Int,
              options.contains(minutes) else { return Self() }
        return Self(idleMinutes: minutes)
    }

    func save(_ defaults: UserDefaults = .standard) {
        defaults.set(idleMinutes, forKey: Self.storage)
    }
}

struct PowerHint: Equatable {
    enum Level: Int { case lit, dim, dark }
    enum Reason: Int { case normal, idle, display, lock, sleep, manual, hold }
    var level: Level
    var reason: Reason
    var holdSeconds: Int

    var line: String {
        "P2,\(level.rawValue),\(reason.rawValue),\(holdSeconds)"
    }
    // A decreasing hold is refreshed by the regular heartbeat.
    func differs(from last: Self?) -> Bool {
        guard var previous = last else { return true }
        if holdSeconds > 0, previous.holdSeconds >= holdSeconds { previous.holdSeconds = holdSeconds }
        return self != previous
    }
}

struct PowerDecision {
    let presence: Snapshot.Presence
    let hint: PowerHint
    let status: String
}

// All deadlines use elapsed time. Only real user activity, a display return or
// a deliberate override can reset inactivity. Background jobs are not inputs.
struct DisplayPolicy {
    private(set) var lockedSince: TimeInterval?
    private(set) var darkSince: TimeInterval?
    private(set) var sleeping = false
    private(set) var manual = false
    private var returned: TimeInterval?
    private var holdUntil: TimeInterval?
    private var sleepNotice: TimeInterval?
    private var awakeSample: TimeInterval?

    mutating func lock(_ value: Bool, at now: TimeInterval) {
        if value {
            if lockedSince == nil { lockedSince = now }
        } else if lockedSince != nil {
            lockedSince = nil
            resume(at: now)
        }
    }

    mutating func display(_ dark: Bool, at now: TimeInterval) {
        sleepNotice = dark ? now : nil
        awakeSample = nil
        setDisplay(dark, at: now)
    }

    // AppKit can lead the GPU by a few seconds. A monitor added during
    // sleep can also become active without a matching workspace wake.
    mutating func sampleDisplay(_ dark: Bool?, at now: TimeInterval) {
        guard let dark else { awakeSample = nil; return }
        if !dark, let notice = sleepNotice {
            guard now - notice >= 3 else { return }
            guard let first = awakeSample else { awakeSample = now; return }
            guard now - first >= 1 else { return }
        }
        // Once Core Graphics has seen all screens off, the first genuine
        // return is enough. A failed probe never counts as a return.
        sleepNotice = nil
        awakeSample = nil
        setDisplay(dark, at: now)
    }

    private mutating func setDisplay(_ dark: Bool, at now: TimeInterval) {
        if dark {
            if darkSince == nil { darkSince = now }
        } else if darkSince != nil {
            darkSince = nil
            resume(at: now)
        }
    }

    mutating func system(_ asleep: Bool, at now: TimeInterval) {
        sleeping = asleep
        if !asleep { resume(at: now) }
    }

    mutating func suspend() {
        manual = true
        holdUntil = nil
    }

    mutating func resume(at now: TimeInterval) {
        manual = false
        returned = now
    }

    mutating func toggleHold(at now: TimeInterval) {
        manual = false
        if let deadline = holdUntil, deadline > now { holdUntil = nil }
        else { holdUntil = now + 3600 }
    }

    mutating func resetOverrides() {
        holdUntil = nil
        manual = false
        returned = nil
    }

    func evaluate(_ settings: PowerSettings, at now: TimeInterval, idleSeconds: TimeInterval,
                  automatic: Bool = true) -> PowerDecision {
        let idle = max(0, min(idleSeconds, returned.map { now - $0 } ?? idleSeconds))
        let presence: Snapshot.Presence = sleeping || lockedSince != nil ? .locked : idle >= 300 ? .away : .working
        let hold = Int(ceil(max(0, (holdUntil ?? now) - now)))
        func value(_ level: PowerHint.Level, _ reason: PowerHint.Reason, _ status: String) -> PowerDecision {
            let hint = PowerHint(level: level, reason: reason, holdSeconds: hold)
            return PowerDecision(presence: presence, hint: hint, status: status)
        }
        func timer(_ seconds: TimeInterval) -> String {
            let n = max(0, Int(ceil(seconds)))
            return String(format: "%02d:%02d", n / 60, n % 60)
        }
        if manual { return value(.dark, .manual, "待机 · 手动") }
        if hold > 0 { return value(.lit, .hold, "临时常亮 · " + timer(Double(hold))) }
        if !automatic { return value(.lit, .normal, "自动待机已关闭") }
        if sleeping { return value(.dark, .sleep, "待机 · Mac 休眠") }

        var deadlines: [(TimeInterval, PowerHint.Reason, String)] = []
        if let since = darkSince {
            deadlines.append((since + 10 - now, .display, "显示器关闭"))
        }
        if let since = lockedSince {
            deadlines.append((since + 30 - now, .lock, "锁屏"))
        }
        if settings.idleMinutes > 0 {
            deadlines.append((Double(settings.idleMinutes * 60) - idle, .idle, "空闲"))
        }
        let dim = idle >= 900
        let next = deadlines.min { $0.0 < $1.0 }
        if let (left, reason, cause) = next, left <= 0 {
            return value(.dark, reason, "待机 · " + cause)
        }
        let countdown = next.map { $0.2 + " · " + timer($0.0) + " 后待机" }
        if dim { return value(.dim, .idle, "低亮 · " + (countdown ?? "空闲")) }
        return value(.lit, .normal, countdown ?? "自动待机已开启")
    }
}

enum DisplaySensors {
    // This Mac mini reports a temporary "unkn"/"virt" display while its
    // HDMI monitor is absent. It stays active and never reports sleep.
    static func litPanel(active: Bool, asleep: Bool, builtIn: Bool,
                         vendor: UInt32, model: UInt32) -> Bool {
        guard active && !asleep else { return false }
        return builtIn || vendor != 0x756e6b6e || model != 0x76697274
    }

    static func inactivity() -> TimeInterval {
        let types: [CGEventType] = [.keyDown, .keyUp, .flagsChanged, .mouseMoved, .leftMouseDown,
                                    .leftMouseDragged, .rightMouseDown, .rightMouseDragged,
                                    .scrollWheel, .otherMouseDown, .otherMouseDragged]
        return types.map { CGEventSource.secondsSinceLastEventType(.combinedSessionState, eventType: $0) }
            .filter { $0.isFinite && $0 >= 0 }.min() ?? 0
    }

    static func allScreensDark() -> Bool? {
        var count: UInt32 = 0
        var ids = [CGDirectDisplayID](repeating: 0, count: 32)
        guard CGGetOnlineDisplayList(32, &ids, &count) == .success else { return nil }
        return !ids.prefix(Int(count)).contains { id in
            litPanel(active: CGDisplayIsActive(id) != 0, asleep: CGDisplayIsAsleep(id) != 0,
                     builtIn: CGDisplayIsBuiltin(id) != 0, vendor: CGDisplayVendorNumber(id),
                     model: CGDisplayModelNumber(id))
        }
    }
}
