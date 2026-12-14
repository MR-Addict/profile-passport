import Foundation
import CoreGraphics
import Darwin

// This tool is a stdout source only. The caller controls the destination,
// lifetime and rate limiting. It never attaches to a transport or consumes events.
func diagnostic(_ message: String) {
    try? FileHandle.standardError.write(contentsOf: Data((message + "\n").utf8))
}

func readQuota() -> Quota {
    do {
        return try CodexClient.read(timeout: 12)
    } catch {
        diagnostic("Cael Station: " + ((error as? ReadError) ?? .rpc).display)
        return .unavailable
    }
}

func presence() -> Snapshot.Presence {
    if let state = CGSessionCopyCurrentDictionary() as? [String: Any],
       state["CGSSessionScreenIsLocked"] as? Bool == true { return .locked }
    let types: [CGEventType] = [.keyDown, .flagsChanged, .mouseMoved, .leftMouseDown,
                                .leftMouseDragged, .rightMouseDown, .scrollWheel, .otherMouseDown]
    return types.allSatisfy { CGEventSource.secondsSinceLastEventType(.combinedSessionState, eventType: $0) >= 300 }
        ? .away : .working
}

func send(_ quota: Quota) {
    let now = Date()
    // Work on a copy of the menu application's aggregate ledger. No inbox access.
    var ledger = EventSpool().restore()
    ledger.expire(now)
    let snapshot = Snapshot(presence: presence(), active: ledger.inProgress, today: ledger.completed, quota: quota)
    let wire = snapshot.line(at: now) + "\n"
    do {
        try FileHandle.standardOutput.write(contentsOf: Data(wire.utf8))
    } catch {
        exit(0)
    }
}

signal(SIGPIPE, SIG_IGN)
switch Array(CommandLine.arguments.dropFirst()) {
case ["--once"]:
    send(readQuota())
    exit(0)
case []: break
default:
    diagnostic("Usage: mac/bench.sh [--once]")
    exit(64)
}

// Keep time moving even when the CLI is offline or slow. Mutations of the
// snapshot are serialized with the 1 Hz timer on the main queue.
var latest = Quota.unavailable
let refresh = DispatchSource.makeTimerSource(queue: .main)
refresh.schedule(deadline: .now(), repeating: .seconds(60))
refresh.setEventHandler {
    DispatchQueue.global(qos: .utility).async {
        let result = readQuota()
        DispatchQueue.main.async { latest = result }
    }
}
let output = DispatchSource.makeTimerSource(queue: .main)
output.schedule(deadline: .now(), repeating: .seconds(1), leeway: .milliseconds(30))
output.setEventHandler { send(latest) }
refresh.resume()
output.resume()
dispatchMain()
