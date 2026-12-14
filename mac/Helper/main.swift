import Foundation
import Darwin

umask(0o077)
let input = FileHandle.standardInput.readDataToEndOfFile()
if let event = Event.fromHook(input) {
    // Failure must never block a Codex turn or return content to the model.
    try? EventSpool().post(event)
}
