import Foundation

enum Weather: Int {
    case clear = 0, cloudy = 1, rain = 2, fog = 3, snow = 4, windy = 5
}

struct Snapshot: Equatable {
    enum Presence: Int {
        case working = 0, away = 1, locked = 2

        var label: String {
            switch self {
            case .working: return "在线"
            case .away: return "暂离"
            case .locked: return "锁屏"
            }
        }
    }
    var presence: Presence
    var active: Int
    var today: Int
    var quota: Quota
    var weather: Weather = .clear

    func line(at date: Date, zone: TimeZone = .autoupdatingCurrent) -> String {
        let offset = zone.secondsFromGMT(for: date) / 60
        let numbers = [Int(date.timeIntervalSince1970), offset, presence.rawValue,
                       min(99999, max(0, active)), min(99999, max(0, today))]
        let base = "S2," + numbers.map(String.init).joined(separator: ",") + "," + quota.wire
        return weather == .clear ? base : base + ",\(weather.rawValue)"
    }
}

// One acknowledged CoreBluetooth write at a time. Never splice two logical lines.
// Coalesce snapshots while the device is busy. Unsent events expire on disconnect.
struct Outbox {
    private var current = Data()
    private var command: String?
    private var snapshot: String?

    mutating func edit(_ change: DeviceSession.Change) {
        precondition(command == nil)
        command = change.line
    }

    private var events = [String]()

    mutating func update(_ line: String) {
        if line.hasPrefix("P2,2,") { events.removeAll(keepingCapacity: true) }
        snapshot = line
    }

    @discardableResult
    mutating func post(_ event: Event.Kind) -> Bool {
        guard events.count < 64 else { return false }
        events.append(event.line)
        return true
    }

    mutating func next(limit: Int) -> Data? {
        guard limit > 0 else { return nil }
        if current.isEmpty {
            let line: String
            if let command {
                line = command
                self.command = nil
            } else if let snapshot {
                line = snapshot
                self.snapshot = nil
            } else if !events.isEmpty {
                line = events.removeFirst()
            } else {
                return nil
            }
            current = Data((line + "\n").utf8)
        }
        let bytes = current.prefix(limit)
        current.removeFirst(bytes.count)
        return Data(bytes)
    }
}
