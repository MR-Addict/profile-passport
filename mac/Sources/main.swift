import AppKit

final class Application: NSObject, NSApplicationDelegate {
    private var item: NSStatusItem!
    private var popover: StatusPopover!
    private let station = Station()
    private var animation: Timer?

    func applicationDidFinishLaunching(_ notification: Notification) {
        item = NSStatusBar.system.statusItem(withLength: 29)
        guard let button = item.button else { return }
        button.image = StationArt.icon()
        button.toolTip = "Cael Station"
        button.setAccessibilityLabel("Cael Station")
        button.setAccessibilityIdentifier("cael.status")
        popover = StatusPopover(station: station, button: button) { [weak self] in self?.uninstall() }
        station.onFlight = { [weak self] in self?.celebrate() }
        station.start()
    }

    private func celebrate() {
        animation?.invalidate()
        var frame = 0
        let timer = Timer(timeInterval: 0.045, repeats: true) { [weak self] timer in
            frame += 1
            self?.item.button?.image = StationArt.icon(frame: frame)
            if frame >= 30 { timer.invalidate() }
        }
        RunLoop.main.add(timer, forMode: .common)
        animation = timer
    }

    func applicationShouldHandleReopen(_ sender: NSApplication, hasVisibleWindows flag: Bool) -> Bool {
        popover?.show()
        return false
    }

    func applicationDidResignActive(_ notification: Notification) {
        popover?.close()
    }

    func applicationDidChangeScreenParameters(_ notification: Notification) {
        popover?.resize()
    }

    // Destructive actions are confirmed inside the popover before dispatch.
    private func uninstall() {
        guard let script = Bundle.main.url(forResource: "uninstall", withExtension: "sh") else {
            popover.navigation.page = .uninstallFailed
            return
        }
        let process = Process()
        process.executableURL = URL(fileURLWithPath: "/bin/bash")
        process.arguments = [script.path, "--from-app"]
        process.currentDirectoryURL = FileManager.default.homeDirectoryForCurrentUser
        do {
            try process.run()
            process.waitUntilExit()
            if process.terminationStatus == 0 { NSApp.terminate(nil); return }
        } catch {}
        popover.navigation.page = .uninstallFailed
    }
}

signal(SIGPIPE, SIG_IGN)
let app = NSApplication.shared
let delegate = Application()
app.delegate = delegate
app.setActivationPolicy(.accessory)
app.run()
