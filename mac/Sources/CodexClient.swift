import Foundation
import Darwin

enum CodexClient {
    static func read(executable: String? = nil, timeout: TimeInterval = 20, hooks: ((HookTrust) -> Void)? = nil) throws -> Quota {
        let paths = [
            "/opt/homebrew/bin/codex", "/usr/local/bin/codex",
            "/Applications/ChatGPT.app/Contents/Resources/codex-cli/CodexCLI.app/Contents/MacOS/codex",
            "/Applications/Codex.app/Contents/Resources/codex"
        ]
        guard let path = executable ?? paths.first(where: { FileManager.default.isExecutableFile(atPath: $0) })
        else { throw ReadError.missingCLI }
        let cli = Process(), input = Pipe(), output = Pipe()
        cli.executableURL = URL(fileURLWithPath: path)
        cli.arguments = ["app-server", "--stdio"]
        cli.currentDirectoryURL = FileManager.default.homeDirectoryForCurrentUser
        cli.standardInput = input
        cli.standardOutput = output
        cli.standardError = FileHandle.nullDevice
        let exited = DispatchSemaphore(value: 0)
        cli.terminationHandler = { _ in exited.signal() }
        try cli.run()
        defer {
            try? input.fileHandleForWriting.close()
            try? output.fileHandleForReading.close()
            if exited.wait(timeout: .now() + .seconds(1)) == .timedOut, cli.isRunning {
                cli.terminate()
                if exited.wait(timeout: .now() + .seconds(1)) == .timedOut, cli.isRunning {
                    Darwin.kill(cli.processIdentifier, SIGKILL)
                }
            }
        }
        let deadline = ProcessInfo.processInfo.systemUptime + timeout
        let fd = output.fileHandleForReading.fileDescriptor
        var pending = Data()
        func send(_ body: [String: Any]) throws {
            var frame = try JSONSerialization.data(withJSONObject: body)
            frame.append(10)
            try input.fileHandleForWriting.write(contentsOf: frame)
        }
        func result(_ id: Int) throws -> Data {
            while true {
                if let end = pending.firstIndex(of: 10) {
                    let line = pending.prefix(upTo: end)
                    pending.removeSubrange(...end)
                    guard !line.isEmpty,
                          let item = try JSONSerialization.jsonObject(with: line) as? [String: Any],
                          item["id"] as? Int == id, item["method"] == nil else { continue }
                    guard let response = item["result"] as? [String: Any] else { throw ReadError.rpc }
                    return try JSONSerialization.data(withJSONObject: response)
                }
                guard pending.count < 2_097_152 else { throw ReadError.rpc }
                let left = deadline - ProcessInfo.processInfo.systemUptime
                guard left > 0 else { throw ReadError.timeout }
                var pollFD = pollfd(fd: fd, events: Int16(POLLIN), revents: 0)
                let ready = Darwin.poll(&pollFD, 1, Int32((left * 1000).rounded(.up)))
                if ready < 0 && errno == EINTR { continue }
                if ready == 0 { throw ReadError.timeout }
                guard ready > 0 else { throw ReadError.rpc }
                var buffer = [UInt8](repeating: 0, count: 16384)
                let n = Darwin.read(fd, &buffer, buffer.count)
                if n < 0 && errno == EINTR { continue }
                guard n > 0 else { throw ReadError.rpc }
                pending.append(contentsOf: buffer.prefix(n))
            }
        }
        let version = Bundle.main.object(forInfoDictionaryKey: "CFBundleShortVersionString") as? String ?? "dev"
        try send(["method": "initialize", "id": 1,
                  "params": ["clientInfo": ["name": "cael_station", "title": "Cael Station", "version": version]]])
        _ = try result(1)
        try send(["method": "initialized", "params": [String: String]()])
        if let hooks {
            try send(["method": "hooks/list", "id": 3, "params": [String: String]()])
            do { hooks(HookTrust.decode(try result(3))) } catch ReadError.rpc { hooks(.unavailable) }
        }
        try send(["method": "account/rateLimits/read", "id": 2])
        let data = try result(2)
        return try Quota.decode(data, at: Int(Date().timeIntervalSince1970))
    }
}
