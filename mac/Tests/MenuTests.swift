import AppKit
import SwiftUI

// Hidden hosting windows include native switches, menus and scroll views.
// These fixtures never start the radio, the event listener or the CLI.
@MainActor
func menuLayoutTests() throws {
    motionTests()
    portraitTests()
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
    var demo = PortraitTimeline()
    for mood in SocialMood.allCases {
        device.mood = mood.rawValue
        station.link.simulateReport(device)
        demo.set(awake: true, mood: mood.rawValue, at: 0)
        station.motion.freeze(demo.sample(at: 500, visible: true, reduced: false).frame)
        try capture(mood == .chat ? "station" : "menu-\(mood)")
    }
    device.mood = SocialMood.chat.rawValue
    station.link.simulateReport(device)
    demo.set(awake: true, mood: device.mood, at: 0)
    let size = StationLayout.popover(in: NSSize(width: 1280, height: 768), station: station)
    for (name, event, ms) in [("menu-greeting", Event.Kind.manual, 850),
                              ("menu-takeoff", .manual, 1350), ("menu-chip", .finished, 2200)] {
        var scene = demo
        scene.play(event, at: 500)
        station.motion.freeze(scene.sample(at: 500 + ms, visible: true, reduced: false).frame)
        precondition(StationLayout.popover(in: NSSize(width: 1280, height: 768), station: station) == size)
        try capture(name)
    }
    station.motion.freeze(demo.sample(at: 500, visible: true, reduced: false).frame)
    if CommandLine.arguments.contains("--motion-preview") {
        for frame in 0..<160 {
            if frame == 16 { demo.play(.manual, at: 800) }
            if frame == 88 { demo.play(.finished, at: 4400) }
            let sample = demo.sample(at: frame * 50, visible: true, reduced: false).frame
            station.motion.freeze(sample)
            try capture(String(format: "portrait-%03d", frame))
            let image = StationArt.icon(sample.icon)
            let bitmap = NSBitmapImageRep(data: image.tiffRepresentation!)!
            let path = URL(fileURLWithPath: String(format: ".build/icon-%03d.png", frame))
            try bitmap.representation(using: .png, properties: [:])!.write(to: path)
        }
    }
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
    // AppKit can defer sizing past one run-loop turn while rendering fixtures.
    // Wait for the requested geometry and keep all assertions below.
    func settle(until ready: () -> Bool = { true }) {
        let deadline = Date().addingTimeInterval(1)
        repeat {
            RunLoop.main.run(until: Date().addingTimeInterval(0.08))
        } while !ready() && Date() < deadline
    }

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
        let size = StationLayout.popover(in: screen.size, station: station, page: page)
        settle { host.bounds.size == size && panel.contentSize == size }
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
    print("PASS live NSPopover heights, top anchor, navigation, status button toggles and template animation")
}

@MainActor
private func motionTests() {
    var track = PortraitTimeline()
    func frame(_ ms: Int, visible: Bool = true, reduced: Bool = false) -> PortraitFrame {
        track.sample(at: ms, visible: visible, reduced: reduced).frame
    }
    var masks = Set<Data>()
    for pose in StationArt.Pose.allCases {
        let icon = StationArt.icon(pose)
        precondition(icon.isTemplate && icon.size == NSSize(width: 20, height: 18))
        precondition(masks.insert(icon.tiffRepresentation!).inserted)
    }

    track.play(.manual, at: 0)
    precondition(frame(1) == PortraitFrame())
    for mood in SocialMood.allCases {
        track.set(awake: true, mood: mood.rawValue, at: 10)
        precondition(frame(20, reduced: true).icon == mood.pose)
        precondition(frame(500).icon == mood.pose)
        precondition(track.sample(at: 500, visible: true, reduced: false).interval == nil)
    }
    track.set(awake: true, mood: 0, at: 500)
    precondition(frame(550).icon == .blink && frame(650).icon == .wink)
    precondition(frame(650, reduced: true).revealMS == nil && frame(650, visible: false).revealMS == nil)
    precondition(frame(650).revealMS == 150 && frame(900).revealMS == nil)
    precondition(frame(900).icon == .chat)
    track.play(.started, at: 900)
    track.play(.interrupted, at: 950)
    precondition(frame(950).scene == nil)

    track.play(.manual, at: 1000)
    precondition(frame(1000).icon == .wink)
    precondition(frame(1000).greetingMS == 0)
    precondition(frame(1150, visible: false).scene == nil)
    precondition(track.sample(at: 1150, visible: false, reduced: false).interval == 950)
    precondition(frame(1150, reduced: true) == frame(1850, reduced: true))
    precondition(track.sample(at: 1850, visible: true, reduced: true).interval == 2350)
    track.play(.manual, at: 2000)
    precondition(frame(2099).icon == .wink && frame(2100).icon == .plane)
    precondition(frame(4199).greetingMS == 3199 && frame(4200).scene == nil)

    track.play(.manual, at: 4300)
    track.play(.finished, at: 4500)
    track.play(.finished, at: 4900)
    precondition(frame(5000).greetingMS == nil && frame(5000).scene == PortraitScene(event: .finished, ms: 500))
    precondition(frame(6299).icon == .focus && frame(6300).icon == .chip)
    precondition(frame(6350, reduced: true).greetingMS == nil)
    track.play(.manual, at: 6500)
    track.play(.manual, at: 7000)
    precondition(frame(7699).greetingQueued && frame(7699).icon == .chip)
    precondition(!frame(7700).greetingQueued && frame(7700).greetingMS == 0)
    precondition(frame(10899).greetingMS == 3199 && frame(10900).scene == nil)

    track.play(.finished, at: 11000)
    track.play(.manual, at: 11500)
    track.set(awake: false, mood: 1, at: 12000)
    precondition(frame(12000) == PortraitFrame())
    precondition(track.sample(at: 12000, visible: true, reduced: false).interval == nil)
    track.set(awake: true, mood: 1, at: 13000)
    precondition(frame(14200).icon == .focus && frame(14200).scene == nil)

    var queue = Outbox()
    for _ in 0..<64 { precondition(queue.post(.manual)) }
    precondition(!queue.post(.manual))
    let station = Station()
    station.simulateSession()
    station.motion.showPortrait(true)
    let before = station.snapshot
    station.send(.manual)
    precondition(station.motion.frame.greetingMS != nil && station.snapshot == before)
    station.send(.finished)
    precondition(station.motion.frame.scene?.event == .finished && station.motion.frame.greetingMS == nil)
    station.link.simulateReport(DeviceReport(phase: 2))
    station.send(.manual)
    precondition(!station.canSend && station.motion.frame == PortraitFrame())
    station.link.simulateReport(nil)
    station.send(.manual)
    precondition(!station.canSend && station.motion.frame == PortraitFrame())
    print("PASS avatar template masks, four social moods, plane timing, badge priority, reduced motion and standby")
}


@MainActor
private func portraitTests() {
    var images = Set<Data>()
    func check(_ mood: SocialMood, _ frame: PortraitFrame) {
        let image = PortraitRaster.image(mood: mood, frame: frame)
        precondition(!image.shouldInterpolate && image.width == 240 && image.height == 212)
        precondition(images.insert(image.dataProvider!.data! as Data).inserted)
        if frame.scene == nil && frame.revealMS == nil {
            precondition(PortraitRaster.image(mood: mood, frame: frame) === image)
        }
    }
    for mood in SocialMood.allCases { check(mood, PortraitFrame()) }
    check(.chat, PortraitFrame(revealMS: 250))
    for event in [Event.Kind.manual, .finished] {
        for ms in [850, 1100, 1450, 2200, 2600] {
            check(.chat, PortraitFrame(scene: PortraitScene(event: event, ms: ms)))
        }
    }
    print("PASS shared pixel portraits, cached idle poses, blink, greeting, chip and badge frames")
}
