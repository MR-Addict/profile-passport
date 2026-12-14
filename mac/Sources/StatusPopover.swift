import AppKit
import Combine
import SwiftUI

final class StatusPopover: NSObject, NSPopoverDelegate {
    let panel = NSPopover()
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
        panel.animates = false
        button.target = self
        button.action = #selector(toggle)
        button.sendAction(on: [.leftMouseDown, .rightMouseDown])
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
        panel.show(relativeTo: button.bounds, of: button, preferredEdge: .minY)
        guard panel.isShown else { return }
        station.motion.showWorkshop(true)
        button.highlight(true)
        NSApp.activate()
        host.view.window?.makeKey()
        // Only handle Escape delivered to this panel. A native picker's
        // tracking loop must handle its own dismissal first.
        escape = NSEvent.addLocalMonitorForEvents(matching: .keyDown) { [weak self] event in
            guard let self, event.keyCode == 53, let window = self.panel.contentViewController?.view.window,
                  event.window === window else { return event }
            if self.navigation.page == .home { self.close() }
            else { self.navigation.page = self.navigation.page.parent }
            return nil
        }
        // Other apps' clicks only. Menus and the status button belong to this
        // process, so neither a SwiftUI picker nor a second click races close().
        outsideClick = NSEvent.addGlobalMonitorForEvents(matching: [.leftMouseDown, .rightMouseDown, .otherMouseDown]) {
            [weak self] _ in self?.close()
        }
    }

    private var size: CGSize {
        let screen = button.window?.screen ?? NSScreen.main
        let visible = screen?.visibleFrame.size ?? CGSize(width: 1024, height: 720)
        return StationLayout.popover(in: visible, station: station, page: navigation.page)
    }

    func resize() {
        guard panel.isShown else { return }
        station.motion.showWorkshop(navigation.page == .home)
        let requested = size
        // Do not shrink the hosting view first. AppKit uses its current frame
        // when deciding how far the popover window needs to move and resize.
        if panel.contentSize != requested { panel.contentSize = requested }
    }

    func close() {
        if panel.isShown { panel.close() }
    }

    func popoverDidClose(_ notification: Notification) {
        station.motion.showWorkshop(false)
        if let outsideClick { NSEvent.removeMonitor(outsideClick) }
        if let escape { NSEvent.removeMonitor(escape) }
        outsideClick = nil
        escape = nil
        button.highlight(false)
        panel.contentViewController = nil
    }
}
