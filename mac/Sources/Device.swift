import Foundation

enum Setting: Int, CaseIterable {
    case mood = 1, light, audio, automatic, offlineMinutes

    func accepts(_ value: Int) -> Bool {
        switch self {
        case .mood: return (0...3).contains(value)
        case .light: return (0...4).contains(value)
        case .audio, .automatic: return value == 0 || value == 1
        case .offlineMinutes: return [0, 1, 5, 10, 30].contains(value)
        }
    }
}

// One ATT value, even on the minimum negotiated MTU. This is the only source
// of confirmed device settings. A successful ATT write is not an acknowledgement.
struct DeviceReport: Equatable {
    var revision = 0
    var command = 0
    var result = 0
    var battery: Int?
    var light = 0
    var brightness = 0
    var mood = 0
    var automatic = false
    var audio = false
    var phase = 0
    var offlineMinutes = 0
    var peekSeconds = 0
    var reason = 0

    static func decode(_ data: Data) -> Self? {
        guard data.count == 16 else { return nil }
        let b = data.map(Int.init)
        let id = b[4] | (b[5] << 8)
        guard b[0] == 0x52, b[1] == 2, b[6] <= 3, (id == 0) == (b[6] == 0),
              b[7] == 255 || b[7] <= 100, Setting.light.accepts(b[8]), b[9] <= 100,
              Setting.mood.accepts(b[10]), b[11] < 8, b[12] <= 4,
              Setting.offlineMinutes.accepts(b[13]), b[14] <= 60, b[15] <= 6,
              b[12] != 2 || b[9] == 0 else { return nil }
        return Self(revision: b[2] | (b[3] << 8), command: id, result: b[6],
                    battery: b[7] == 255 ? nil : b[7], light: b[8], brightness: b[9], mood: b[10],
                    automatic: b[11] & 1 != 0, audio: b[11] & 2 != 0, phase: b[12],
                    offlineMinutes: b[13], peekSeconds: b[11] & 4 != 0 ? b[14] : 0, reason: b[15])
    }

    func value(_ field: Setting) -> Int {
        switch field {
        case .mood: return mood
        case .light: return light
        case .audio: return audio ? 1 : 0
        case .automatic: return automatic ? 1 : 0
        case .offlineMinutes: return offlineMinutes
        }
    }
}

struct DeviceSession {
    struct Change {
        let id: Int
        let revision: Int
        let field: Setting
        let value: Int
        let started: TimeInterval
        var line: String { "C2,\(id),\(revision),\(field.rawValue),\(value)" }
    }
    enum Timeout: Equatable { case none, read, resubscribe, disconnect }
    private(set) var report: DeviceReport?
    private(set) var pending: Change?
    private(set) var failure: String?
    private var queue: [(Setting, Int)] = []
    private var lastReceived: TimeInterval = 0
    private var readingBack = false
    private var repairing = false
    private var nextID = Int.random(in: 1...65535)

    mutating func receive(_ value: DeviceReport, at now: TimeInterval) {
        lastReceived = now
        repairing = false
        report = value
        guard let change = pending else { return }
        if value.command == change.id {
            pending = nil
            readingBack = false
            if value.result != 1 || value.value(change.field) != change.value ||
                value.revision != ((change.revision + 1) & 65535) {
                queue.removeAll()
                failure = value.result == 3 ? "工牌拒绝了这项设置" : "工牌设置已变化，已读取最新值"
            }
        } else if value.revision != change.revision {
            // The wearer changed a preference while our request was in flight.
            // Do not rebase queued edits onto that physical action.
            queue.removeAll()
        }
    }

    mutating func request(_ field: Setting, _ value: Int) {
        guard report != nil, field.accepts(value) else { return }
        failure = nil
        queue.removeAll { $0.0 == field }
        queue.append((field, value))
    }

    mutating func next(at now: TimeInterval) -> Change? {
        guard pending == nil, let report else { return nil }
        while !queue.isEmpty {
            let (field, value) = queue.removeFirst()
            guard value != report.value(field) else { continue }
            repeat { nextID = nextID % 65535 + 1 } while nextID == report.command
            pending = Change(id: nextID, revision: report.revision, field: field, value: value, started: now)
            return pending
        }
        return nil
    }

    mutating func timeout(at now: TimeInterval) -> Timeout {
        if report != nil && now - lastReceived >= 35 { return .disconnect }
        if let pending {
            if now - pending.started >= 5 { return .disconnect }
            if !readingBack && now - pending.started >= 2 {
                readingBack = true
                return .read
            }
        }
        // A silent notification channel can coexist with successful ATT writes.
        // Attempt one repair without postponing the 35-second expiry.
        if report != nil && !repairing && now - lastReceived >= 13 {
            repairing = true
            return .resubscribe
        }
        return .none
    }
}

// CoreBluetooth can acknowledge a cached subscription before a bonded
// peripheral has restored its CCCD. Establish an actual off -> on edge.
enum ReportSubscription {
    case starting, clearing, enabling, active
    enum Action { case disable, enable, read, ignore, fail }

    mutating func updated(notifying: Bool, ready: Bool) -> Action {
        switch (self, notifying) {
        case (.starting, true):
            self = .clearing
            return .disable
        case (.clearing, false):
            self = .enabling
            return .enable
        case (.enabling, true):
            self = .active
            return ready ? .ignore : .read
        case (.active, true):
            return .ignore
        default:
            return .fail
        }
    }
}
