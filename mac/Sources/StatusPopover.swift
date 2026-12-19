import AppKit
import Combine
import SwiftUI

final class StatusPopover: NSObject, NSPopoverDelegate {
    private let panel = NSPopover()
    let navigation = StationNavigation()
    private let station: Station
    private let button: NSButton
    private let uninstall: () -> Void
    private var changes: AnyCancellable?
    private var outsideClick: Any?
    private var escape: Any?

    init(station: Station, button: NSButton, uninstall: @escaping () -> Void) {
        self.station = station
        self.button = button
        self.uninstall = uninstall
        super.init()

        // A transient popover can dismiss on mouse-down and reopen on mouse-up.
        // Give the status button sole ownership of clicks on its own window.
        panel.behavior = .applicationDefined
        panel.delegate = self
        panel.animates = true
        button.target = self
        button.action = #selector(toggle)
        installEventMonitors()
        changes = station.objectWillChange.merge(with: station.link.objectWillChange, navigation.objectWillChange)
            .receive(on: DispatchQueue.main)
            .sink { [weak self] _ in self?.resize() }
    }

    @objc private func toggle() {
        if panel.isShown { close() } else { show() }
    }

    func show() {
        guard !panel.isShown else { return }
        navigation.page = .home
        let view = MenuView(station: station, link: station.link, uninstall: uninstall,
                            forget: { [weak station] in station?.link.forget() },
                            navigation: navigation)
        let host = NSHostingController(rootView: view)
        host.sizingOptions = []
        panel.contentViewController = host
        panel.contentSize = size
        NSApp.activate()
        panel.show(relativeTo: button.bounds, of: button, preferredEdge: .minY)
        guard panel.isShown else { return }
        station.motion.showPortrait(true)
    }

    private func installEventMonitors() {
        NotificationCenter.default.addObserver(self, selector: #selector(applicationDidResignActive),
                                               name: NSApplication.didResignActiveNotification, object: NSApp)
        outsideClick = NSEvent.addGlobalMonitorForEvents(matching: [.leftMouseDown, .rightMouseDown, .otherMouseDown]) {
            [weak self] _ in self?.closeForOutsideClick()
        }
        // Only handle Escape delivered to this panel. A native picker's
        // tracking loop must handle its own dismissal first.
        escape = NSEvent.addLocalMonitorForEvents(matching: .keyDown) { [weak self] event in
            guard let self, event.keyCode == 53, self.panel.isShown,
                  let window = self.panel.contentViewController?.view.window,
                  event.window === window else { return event }
            if self.navigation.page == .home { self.close() }
            else { self.navigation.page = self.navigation.page.parent }
            return nil
        }
    }

    func stop() {
        NotificationCenter.default.removeObserver(self)
        if let outsideClick { NSEvent.removeMonitor(outsideClick) }
        if let escape { NSEvent.removeMonitor(escape) }
        outsideClick = nil
        escape = nil
    }

    private var size: CGSize {
        let screen = button.window?.screen ?? NSScreen.main
        let visible = screen?.visibleFrame.size ?? CGSize(width: 1024, height: 720)
        return StationLayout.popover(in: visible, station: station, page: navigation.page)
    }

    func resize() {
        guard panel.isShown else { return }
        station.motion.showPortrait(navigation.page == .home)
        let requested = size
        // Do not shrink the hosting view first. AppKit uses its current frame
        // when deciding how far the popover window needs to move and resize.
        if panel.contentSize != requested { panel.contentSize = requested }
    }

    @objc private func applicationDidResignActive(_ notification: Notification) {
        close()
    }

    private func closeForOutsideClick() {
        guard panel.isShown else { return }
        // The menu bar can report our own button press to the global monitor.
        if let window = button.window,
           window.convertToScreen(button.convert(button.bounds, to: nil)).contains(NSEvent.mouseLocation) {
            return
        }
        close()
    }

    private func close() {
        if panel.isShown { panel.performClose(nil) }
    }

    func popoverDidClose(_ notification: Notification) {
        station.motion.showPortrait(false)
        panel.contentViewController = nil
    }
}
