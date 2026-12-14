import AppKit
import SwiftUI

// Hidden hosting windows include native switches, menus and scroll views.
// These fixtures never start the radio, the event listener or the CLI.
@MainActor
func menuLayoutTests() throws {
    let station = Station()
    let now = Int(Date().timeIntervalSince1970)
    let week = QuotaWindow(minutes: 10080, remaining: 83, reset: now + 369_000)
    let short = QuotaWindow(minutes: 300, remaining: 35, reset: now + 9_840)
    var device = DeviceReport()
    device.offlineMinutes = 10
    device.automatic = true
    device.light = 2
    device.brightness = 42
    device.battery = 86

    func capture(_ name: String, page: StationPage = .home, screen: NSSize = NSSize(width: 1280, height: 768)) throws {
        let size = StationLayout.popover(in: screen, station: station, page: page)
        precondition(size.width <= min(360, screen.width - 28) && size.height <= screen.height - 42)
        let navigation = StationNavigation()
        navigation.page = page
        let panel = MenuView(station: station, link: station.link, uninstall: {}, forget: {},
                             navigation: navigation)
        let host = NSHostingView(rootView: panel)
        host.sizingOptions = []
        let window = NSWindow(contentRect: NSRect(origin: .zero, size: size), styleMask: [.titled, .closable],
                              backing: .buffered, defer: false)
        window.isReleasedWhenClosed = false
        window.appearance = NSAppearance(named: .darkAqua)
        window.contentView = host
        defer { window.close() }
        host.layoutSubtreeIfNeeded()
        RunLoop.main.run(until: Date().addingTimeInterval(0.09))
        precondition(!window.isVisible && host.bounds.size == size)
        guard let bitmap = host.bitmapImageRepForCachingDisplay(in: host.bounds) else {
            preconditionFailure("Unable to capture \(name)")
        }
        host.cacheDisplay(in: host.bounds, to: bitmap)
        let path = URL(fileURLWithPath: ".build/\(name).png")
        try bitmap.representation(using: .png, properties: [:])!.write(to: path)
    }

    precondition(StationLayout.resetText(seconds: 369_000) == "4天6小时后重置")
    precondition(StationLayout.resetText(seconds: 9_840) == "2小时44分钟后重置")
    precondition(StationLayout.resetText(seconds: 52) == "52秒后重置")
    precondition(StationLayout.resetText(seconds: 0) == "等待更新")
    precondition(StationPage.connection.parent == .settings && StationPage.forget.parent == .connection)

    station.apply(.success(Quota(sampled: now, windows: [week])))
    station.simulateSession()
    station.link.simulateReport(device)
    try capture("menu-weekly")

    station.apply(.success(Quota(sampled: now, windows: [week, short])))
    station.simulateSession()
    station.link.simulateReport(device)
    try capture("station")
    popoverTests(station)
    try capture("menu-compact", screen: NSSize(width: 371, height: 459))
    try capture("menu-settings", page: .settings)
    try capture("menu-standby-settings", page: .standby)
    try capture("menu-connection", page: .connection)
    try capture("menu-forget", page: .forget)
    try capture("menu-uninstall", page: .uninstall)

    device.battery = 8
    device.brightness = 15
    station.link.simulateReport(device)
    try capture("menu-low")
    device.audio = true
    device.mood = 1
    device.phase = 2
    device.reason = 5
    device.brightness = 0
    device.battery = nil
    station.link.simulateReport(device)
    station.sleepNow()
    precondition(station.standby)
    try capture("menu-standby")

    station.link.simulateReport(nil)
    precondition(!station.link.ready && station.link.report == nil)
    try capture("menu-offline")
    try capture("menu-offline-settings", page: .standby)
    station.simulatePending()
    station.link.simulateDenied()
    try capture("menu-permissions")
    try capture("menu-scroll", screen: NSSize(width: 502, height: 384))
    try capture("menu-connection-denied", page: .connection)
    print("PASS Mac controls, mock device reports, offline state, countdowns, integrated settings and compact layouts")
}

// Reuse one AppKit window across page changes. Capturing fresh hosting views
// cannot detect the old transparent gap above shorter pages.
@MainActor
private func popoverTests(_ station: Station) {
    let screen = NSScreen.main!.visibleFrame
    let anchor = NSWindow(contentRect: NSRect(x: screen.midX, y: screen.maxY - 35, width: 29, height: 24),
                          styleMask: .borderless, backing: .buffered, defer: false)
    anchor.isReleasedWhenClosed = false
    anchor.alphaValue = 0
    let button = NSButton()
    anchor.contentView = button
    anchor.orderBack(nil)
    defer { anchor.close() }
    let status = StatusPopover(station: station, button: button, uninstall: {})
    let panel = status.panel
    precondition(panel.behavior == .applicationDefined)
    // Check which half of a press AppKit will dispatch, then restore it.
    let events = NSEvent.EventTypeMask(rawValue: UInt64(button.sendAction(on: [])))
    precondition(events.contains(.leftMouseDown) && !events.contains(.leftMouseUp))
    button.sendAction(on: events)
    func settle() { RunLoop.main.run(until: Date().addingTimeInterval(0.08)) }

    button.performClick(nil)
    panel.contentViewController?.view.window?.alphaValue = 0
    settle()
    precondition(panel.isShown)
    let host = panel.contentViewController!.view
    let initial = host.window!.frame
    let chrome = initial.height - panel.contentSize.height
    for page in [StationPage.home, .settings, .standby, .settings, .connection, .forget, .connection,
                 .home, .settings, .uninstall, .uninstallFailed, .home] {
        status.navigation.page = page
        settle()
        let size = StationLayout.popover(in: screen.size, station: station, page: page)
        let frame = host.window!.frame
        precondition(host.bounds.size == size && panel.contentSize == size,
                     "Unexpected \(page) host \(host.bounds.size) panel \(panel.contentSize), expected \(size)")
        precondition(abs(frame.height - chrome - size.height) <= 1 && abs(frame.maxY - initial.maxY) <= 1,
                     "Incorrect \(page) frame \(frame) vs \(initial), expected height \(size.height + chrome)")
    }
    for _ in 0..<3 {
        status.navigation.page = .standby
        settle()
        button.performClick(nil)
        settle()
        precondition(!panel.isShown && panel.contentViewController == nil)
        button.performClick(nil)
        panel.contentViewController?.view.window?.alphaValue = 0
        settle()
        precondition(panel.isShown && status.navigation.page == .home)
    }
    button.performClick(nil)
    settle()
    precondition(!panel.isShown)
    let icon = StationArt.icon()
    precondition(icon.isTemplate && icon.size.height == 18)
    precondition(icon.tiffRepresentation == StationArt.icon(frame: 30).tiffRepresentation)
    precondition(icon.tiffRepresentation != StationArt.icon(frame: 6).tiffRepresentation)
    print("PASS live NSPopover heights, top anchor, navigation, status button toggles and template animation")
}
