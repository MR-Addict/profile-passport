import Foundation

struct QuotaWindow: Equatable {
    let minutes: Int
    let remaining: Int
    let reset: Int

    var title: String {
        if minutes % 1440 == 0 { return "\(minutes / 1440) 天" }
        if minutes % 60 == 0 { return "\(minutes / 60) 小时" }
        return "\(minutes) 分钟"
    }
}

struct Quota: Equatable {
    let sampled: Int
    let windows: [QuotaWindow]

    static let unavailable = Quota(sampled: 0, windows: [])

    func stale(at epoch: Int) -> Bool {
        sampled <= 0 || epoch < sampled || epoch - sampled > 180 ||
            windows.contains { $0.reset > 0 && $0.reset <= epoch }
    }

    // A short window by itself still belongs in the second field on the badge.
    var wire: String {
        var slots = ["0,-1,0", "0,-1,0"]
        for (index, window) in windows.prefix(2).enumerated() {
            let slot = windows.count == 1 && window.minutes < 10080 ? 1 : index
            slots[slot] = "\(window.minutes),\(window.remaining),\(window.reset)"
        }
        return "\(sampled)," + slots.joined(separator: ",")
    }

    static func decode(_ data: Data, at epoch: Int) throws -> Quota {
        struct Window: Decodable {
            let usedPercent: Double
            let windowDurationMins: Int?
            let resetsAt: Int?
        }
        struct Bucket: Decodable {
            let primary: Window?
            let secondary: Window?
            let limitId: String?
        }
        struct Result: Decodable {
            let rateLimitsByLimitId: [String: Bucket]?
            let rateLimits: Bucket?
        }
        let result = try JSONDecoder().decode(Result.self, from: data)
        let selected = result.rateLimitsByLimitId?["codex"] ?? result.rateLimits
        guard let bucket = selected, bucket.limitId == nil || bucket.limitId == "codex"
        else { throw ReadError.noWindows }
        let windows = [bucket.primary, bucket.secondary].compactMap { raw -> QuotaWindow? in
            guard let raw, let minutes = raw.windowDurationMins, minutes > 0,
                  minutes <= 525600, raw.usedPercent.isFinite else { return nil }
            let remaining = Int(min(100, max(0, 100 - raw.usedPercent)).rounded())
            return QuotaWindow(minutes: minutes, remaining: remaining, reset: max(0, raw.resetsAt ?? 0))
        }.sorted { $0.minutes > $1.minutes }
        guard !windows.isEmpty else { throw ReadError.noWindows }
        return Quota(sampled: epoch, windows: windows)
    }
}

enum ReadError: Error {
    case missingCLI, timeout, rpc, noWindows

    var display: String {
        switch self {
        case .missingCLI: return "未找到 Codex CLI"
        case .timeout: return "读取超时，稍后重试"
        case .rpc: return "额度暂不可用，请检查网络和 CLI 登录"
        case .noWindows: return "此账号未返回额度窗口"
        }
    }
}
