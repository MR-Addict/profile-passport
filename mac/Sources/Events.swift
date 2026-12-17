import Foundation
import CryptoKit

enum HookTrust: String {
    case pending = "请在 Codex 设置 → Hooks 中审核 3 个事件"
    case enabled = "Codex 事件已连接"
    case unavailable = "未启用 Codex 事件"
    case unknown = "正在检查 Codex 事件"

    static func decode(_ data: Data) -> HookTrust {
        struct Hook: Decodable {
            let command: String?
            let eventName: String
            let trustStatus: String
            let enabled: Bool
        }
        struct Entry: Decodable { let hooks: [Hook] }
        struct Response: Decodable { let data: [Entry] }
        guard let response = try? JSONDecoder().decode(Response.self, from: data) else { return .unavailable }
        let owned = response.data.flatMap(\.hooks).filter { $0.command?.contains("/Cael Station.app/Contents/Helpers/cael-codex-hook") == true }
        if owned.contains(where: { $0.trustStatus == "modified" || $0.trustStatus == "untrusted" }) {
            return .pending
        }
        let approved = owned.filter { $0.enabled && ["trusted", "managed"].contains($0.trustStatus) }
        return Set(approved.map(\.eventName)).isSuperset(of: ["userPromptSubmit", "stop", "interrupt"]) ? .enabled : .unavailable
    }
}

struct Event: Codable, Equatable {
    enum Kind: Int, Codable {
        case finished = 1, interrupted = 2, manual = 3, started = 4
        case failed = 5, celebrate = 6, stretch = 7
        var line: String { "E2,\(rawValue)" }
    }

    let kind: Kind
    let id: String
    let timestamp: TimeInterval

    static func fromHook(_ input: Data, now: Date = Date()) -> Event? {
        struct Input: Decodable {
            let hook_event_name: String
            let turn_id: String
            let session_id: String
        }
        guard let parsed = try? JSONDecoder().decode(Input.self, from: input),
              !parsed.session_id.isEmpty, !parsed.turn_id.isEmpty else { return nil }
        let kind: Kind
        switch parsed.hook_event_name {
        case "UserPromptSubmit": kind = .started
        case "Stop": kind = .finished
        case "Interrupt": kind = .interrupted
        default: return nil
        }
        // The event spool never contains user text, paths, session IDs, or completions.
        let hash = SHA256.hash(data: Data("\(parsed.session_id)\n\(parsed.turn_id)".utf8))
        return Event(kind: kind, id: Data(hash.prefix(16)).base64EncodedString(), timestamp: now.timeIntervalSince1970)
    }

    static func fromEmit(args: [String], now: Date = Date()) -> Event? {
        var parts = args
        if let first = parts.first, first == "cael-emit" || first.hasSuffix("/cael-emit") {
            parts.removeFirst()
        }
        guard (1...3).contains(parts.count) else { return nil }
        let kind: Kind
        switch parts[0] {
        case "start": kind = .started
        case "finish": kind = .finished
        case "interrupt": kind = .interrupted
        case "plane": kind = .manual
        case "fail": kind = .failed
        case "celebrate": kind = .celebrate
        case "stretch": kind = .stretch
        default: return nil
        }
        let source = parts.count > 1 ? parts[1] : ""
        if parts.count > 1 && source.isEmpty { return nil }
        let token: String
        if parts.count > 2 {
            guard !parts[2].isEmpty else { return nil }
            token = parts[2]
        } else {
            token = UUID().uuidString
        }
        // Never persist raw source text, paths or identifiers.
        let hash = SHA256.hash(data: Data("emit\n\(source)\n\(token)".utf8))
        return Event(kind: kind, id: Data(hash.prefix(16)).base64EncodedString(),
                     timestamp: now.timeIntervalSince1970)
    }
}

struct Ledger: Codable, Equatable {
    private enum CodingKeys: String, CodingKey {
        case day, active, closed, seen
    }
    private var day: Date = .distantPast
    private var active = [String: Date]()
    private var closed = [String: Bool]()
    private var seen = Set<String>()

    init() {}

    init(from decoder: Decoder) throws {
        let container = try decoder.container(keyedBy: CodingKeys.self)
        day = try container.decodeIfPresent(Date.self, forKey: .day) ?? .distantPast
        active = try container.decodeIfPresent([String: Date].self, forKey: .active) ?? [:]
        closed = try container.decodeIfPresent([String: Bool].self, forKey: .closed) ?? [:]
        seen = try container.decodeIfPresent(Set<String>.self, forKey: .seen) ?? []
    }

    var inProgress: Int { active.count }
    var completed: Int { closed.values.filter { $0 }.count }

    mutating func expire(_ now: Date, calendar: Calendar = .autoupdatingCurrent) {
        let today = calendar.startOfDay(for: now)
        if day != today {
            closed.removeAll()
            seen.removeAll()
            day = today
        }
        // A crashed Codex process may never send a terminal event.
        active = active.filter { now.timeIntervalSince($0.value) >= -10 && now.timeIntervalSince($0.value) < 7200 }
    }

    mutating func accept(_ event: Event, now: Date, calendar: Calendar = .autoupdatingCurrent) -> Bool {
        let date = Date(timeIntervalSince1970: event.timestamp)
        let age = now.timeIntervalSince(date)
        guard (-10...86400).contains(age), closed[event.id] == nil else { return false }
        switch event.kind {
        case .started:
            guard active[event.id] == nil, age < 7200 else { return false }
            active[event.id] = date
        case .interrupted, .finished:
            active[event.id] = nil
            if calendar.isDate(now, inSameDayAs: date) {
                closed[event.id] = event.kind == .finished
            }
        case .manual, .failed, .celebrate, .stretch:
            guard age < 5, seen.insert(event.id).inserted else { return false }
            return true
        }
        return age < 5
    }
}

struct EventSpool {
    static let defaultRoot = FileManager.default.homeDirectoryForCurrentUser
        .appendingPathComponent("Library/Application Support/Cael Station", isDirectory: true)
    let root: URL
    var inbox: URL { root.appendingPathComponent("Inbox", isDirectory: true) }
    var state: URL { root.appendingPathComponent("events.json") }

    init(root: URL = defaultRoot) { self.root = root }

    func prepare() throws {
        for url in [root, inbox] {
            try FileManager.default.createDirectory(at: url, withIntermediateDirectories: true,
                                                    attributes: [.posixPermissions: 0o700])
        }
    }

    func post(_ event: Event) throws {
        try prepare()
        let file = inbox.appendingPathComponent(UUID().uuidString + ".json")
        try JSONEncoder().encode(event).write(to: file, options: .atomic)
    }

    func restore() -> Ledger {
        guard let data = try? Data(contentsOf: state), let ledger = try? JSONDecoder().decode(Ledger.self, from: data)
        else { return Ledger() }
        return ledger
    }

    func drain(_ ledger: inout Ledger, now: Date) throws -> [Event.Kind] {
        let files = try FileManager.default.contentsOfDirectory(at: inbox, includingPropertiesForKeys: nil,
                                                                options: .skipsHiddenFiles)
            .filter { $0.pathExtension == "json" && UUID(uuidString: $0.deletingPathExtension().lastPathComponent) != nil }
        var next = ledger
        next.expire(now)
        var live = [Event.Kind]()
        let items: [Event] = files.compactMap { url in
            guard let bytes = try? Data(contentsOf: url) else { return nil }
            return try? JSONDecoder().decode(Event.self, from: bytes)
        }
        for event in items.sorted(by: { $0.timestamp < $1.timestamp }) {
            if next.accept(event, now: now) { live.append(event.kind) }
        }
        if next != ledger {
            try JSONEncoder().encode(next).write(to: state, options: .atomic)
            ledger = next
        }
        for file in files { try? FileManager.default.removeItem(at: file) }
        return live
    }
}
