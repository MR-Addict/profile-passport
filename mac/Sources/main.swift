import AppKit
import Combine
import SwiftUI

final class Application: NSObject, NSApplicationDelegate, NSPopoverDelegate {
    private var item: NSStatusItem!
    private let popover = NSPopover()
    private let station = Station()
    private var animation: Timer?
    private let navigation = StationNavigation()
    private var resizeSubscription: AnyCancellable?

    func applicationDidFinishLaunching(_ notification: Notification) {
        item = NSStatusBar.system.statusItem(withLength: 29)
        item.button?.image = StationArt.icon()
        item.button?.toolTip = "Cael Station"
        item.button?.setAccessibilityLabel("Cael Station")
        item.button?.setAccessibilityIdentifier("cael.status")
        item.button?.target = self
        item.button?.action = #selector(toggle)
        popover.behavior = .transient
        popover.delegate = self
        popover.animates = false
        station.onFlight = { [weak self] in self?.fly() }
        resizeSubscription = station.objectWillChange.merge(with: station.link.objectWillChange, navigation.objectWillChange)
            .receive(on: DispatchQueue.main)
            .sink { [weak self] _ in
                guard let self, self.popover.isShown else { return }
                self.configurePopover()
            }
        station.start()
    }

    private func fly() {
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
        if !popover.isShown { toggle() }
        return true
    }

    @objc private func toggle() {
        if popover.isShown { popover.performClose(nil); return }
        guard let button = item.button else { return }
        navigation.page = .home
        configurePopover()
        NSApp.activate(ignoringOtherApps: true)
        popover.show(relativeTo: button.bounds, of: button, preferredEdge: .minY)
        popover.contentViewController?.view.window?.makeKey()
    }

    private var visibleFrame: NSRect {
        item.button?.window?.screen?.visibleFrame ?? NSScreen.main?.visibleFrame ??
            NSRect(x: 0, y: 0, width: 1024, height: 720)
    }

    private func configurePopover() {
        let size = StationLayout.popover(in: visibleFrame.size, station: station, page: navigation.page)
        if let controller = popover.contentViewController as? NSHostingController<MenuView> {
            guard controller.rootView.size != size else { return }
            controller.rootView.size = size
            controller.preferredContentSize = size
            controller.view.setFrameSize(size)
            popover.contentSize = size
            return
        }
        let view = MenuView(station: station, link: station.link,
                            uninstall: { [weak self] in self?.uninstall() },
                            forget: { [weak self] in self?.station.link.forget() }, size: size,
                            navigation: navigation, dismiss: { [weak self] in self?.popover.performClose(nil) })
        // AppKit can otherwise choose the hosting view's compressed fitting size
        // before the first frame has been delivered.
        let controller = NSHostingController(rootView: view)
        controller.sizingOptions = []
        controller.preferredContentSize = size
        controller.view.setFrameSize(size)
        popover.contentViewController = controller
        popover.contentSize = size
    }

    func popoverDidClose(_ notification: Notification) {
        popover.contentViewController = nil
    }

    func applicationDidChangeScreenParameters(_ notification: Notification) {
        if popover.isShown { configurePopover() }
    }

    // Destructive actions are confirmed inside the popover before dispatch.
    private func uninstall() {
        guard let script = Bundle.main.url(forResource: "uninstall", withExtension: "sh") else {
            navigation.page = .uninstallFailed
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
        navigation.page = .uninstallFailed
    }
}

signal(SIGPIPE, SIG_IGN)
let app = NSApplication.shared
let delegate = Application()
app.delegate = delegate
app.setActivationPolicy(.accessory)
app.run()
