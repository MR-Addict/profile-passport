import Foundation
import Darwin

@main
struct Emit {
    static func main() {
        umask(0o077)
        if let event = Event.fromEmit(args: Array(CommandLine.arguments.dropFirst())) {
            try? EventSpool().post(event)
        }
    }
}
