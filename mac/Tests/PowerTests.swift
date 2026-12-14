import Foundation

// A monitor that stays online indefinitely. Keep BLE snapshots, quota
// refreshes and turns going all night, then simulate the first mouse move.
private func overnightFallback() {
    var policy = DisplayPolicy()
    let settings = PowerSettings()
    let morning = 8 * 3600
    var y0: Int32 = 0, y1: Int32 = 0
    badge_init(0, 0)
    badge_link(0, 1)
    for second in stride(from: 0, through: morning, by: 10) {
        let time = Double(second)
        let ms = UInt32(second * 1000)
        policy.sampleDisplay(false, at: time)
        let decision = policy.evaluate(settings, at: time, idleSeconds: second == morning ? 0 : time)
        let epoch = 1_800_000_000 + second
        let quota = Quota(sampled: epoch - epoch % 60, windows: [
            QuotaWindow(minutes: 10080, remaining: second / 60 % 101, reset: epoch + 900)])
        let snapshot = Snapshot(presence: decision.presence, active: second / 10 % 3,
                                today: second / 60, quota: quota)
        let wire = snapshot.line(at: Date(timeIntervalSince1970: Double(epoch)))
        for message in [decision.hint.line, wire] {
            precondition(message.withCString { badge_receive(ms, $0) } == 1)
        }
        let drew = badge_tick(ms, &y0, &y1) != 0
        _ = badge_sound()
        switch second {
        case 0..<900:
            precondition(drew && badge_power_phase() == 0)
        case 900..<1800:
            precondition(badge_power_phase() == 4 && (1...15).contains(badge_brightness()))
        case 1800:
            precondition(badge_power_phase() == 1)
            precondition(badge_tick(ms + 3000, &y0, &y1) == 0 && badge_sleeping() == 1)
        case morning:
            precondition(drew && y0 == 0 && y1 == 320 && badge_power_phase() == 3)
            _ = badge_tick(ms + 1500, &y0, &y1)
            precondition(badge_power_phase() == 0 && badge_brightness() > 15)
        default:
            precondition(!drew && badge_sleeping() == 1 && badge_brightness() == 0)
            for event in ["E2,4", "E2,1"] {
                precondition(event.withCString { badge_receive(ms + 1, $0) } == 1)
                precondition(badge_tick(ms + 1, &y0, &y1) == 0 && badge_sound() == 0 && badge_mic() == 0)
            }
        }
    }
    print("PASS 8 simulated hours, always-online display, 15m dim, 30m sleep, silent turns and input wake")
}

func powerFixtures() {
    overnightFallback()
    let p = PowerSettings()
    var probe = DisplayPolicy()
    probe.display(true, at: 100)
    probe.sampleDisplay(false, at: 101)
    probe.sampleDisplay(false, at: 104)
    probe.sampleDisplay(nil, at: 106)
    probe.sampleDisplay(false, at: 108)
    precondition(probe.darkSince == 100)
    probe.sampleDisplay(false, at: 110)
    precondition(probe.darkSince == nil)
    probe.display(true, at: 120)
    probe.sampleDisplay(true, at: 121)
    probe.sampleDisplay(true, at: 130)
    precondition(probe.evaluate(p, at: 130, idleSeconds: 20).hint.reason == .display)
    probe.sampleDisplay(false, at: 131)
    precondition(probe.evaluate(p, at: 131, idleSeconds: 4000).hint.level == .lit)
    let physical = DisplaySensors.litPanel(active: true, asleep: false, builtIn: false, vendor: 7789, model: 30470)
    let placeholder = DisplaySensors.litPanel(active: true, asleep: false, builtIn: false,
                                              vendor: 1970170734, model: 1986622068)
    precondition(physical && !placeholder)
    precondition(DisplaySensors.litPanel(active: true, asleep: false, builtIn: true,
                                        vendor: 1970170734, model: 1986622068))
    precondition(!DisplaySensors.litPanel(active: true, asleep: true, builtIn: false, vendor: 7789, model: 30470))
    // Replay the measured transition. A short disconnect must not put
    // an awake badge to sleep. A returning monitor can wake an idle badge.
    for idle in [1.0, 3600.0] {
        var hdmi = DisplayPolicy()
        hdmi.sampleDisplay(!physical, at: 0)
        hdmi.sampleDisplay(!placeholder, at: 1)
        let before = hdmi.evaluate(p, at: 3, idleSeconds: idle)
        precondition(before.hint.level == (idle > 1800 ? .dark : .lit))
        hdmi.sampleDisplay(!physical, at: 3.27)
        precondition(hdmi.evaluate(p, at: 3.27, idleSeconds: idle).hint.level == .lit)
    }
    print("PASS HDMI physical / virtual / physical replay, short disconnect and idle wake")
    print("PASS display hot-plug, absent wake notification, stale and failed display probes")
    var policy = DisplayPolicy()
    func decision(_ time: Double, _ idle: Double? = nil, _ settings: PowerSettings = PowerSettings()) -> PowerDecision {
        policy.evaluate(settings, at: time, idleSeconds: idle ?? time)
    }

    precondition(decision(0).hint.line == "P2,0,0,0")
    precondition(decision(299).presence == .working && decision(300).presence == .away)
    precondition(decision(899).hint.level == .lit && decision(900).hint.level == .dim)
    precondition(decision(1799).hint.level == .dim && decision(1800).hint.line == "P2,2,1,0")
    precondition(decision(1801, 0).hint.level == .lit)
    policy.display(true, at: 1802)
    policy.display(true, at: 1809)
    precondition(decision(1811, 5).hint.level == .lit && decision(1812, 5).hint.reason == .display)
    policy.display(false, at: 1813)
    precondition(decision(1813).hint.level == .lit)
    policy.lock(true, at: 1814)
    policy.lock(true, at: 1825)
    precondition(decision(1843).hint.level == .lit && decision(1844).hint.reason == .lock)
    policy.lock(false, at: 1850)
    precondition(decision(1850).hint.level == .lit)
    policy.system(true, at: 1852)
    precondition(decision(1852).hint.reason == .sleep)
    policy.system(false, at: 2100)
    precondition(decision(2100).hint.level == .lit)
    policy.suspend()
    precondition(decision(2100, 0).hint.reason == .manual)
    policy.toggleHold(at: 2100)
    precondition(decision(2100, 0).hint.line == "P2,0,6,3600")
    precondition(decision(5699).hint.holdSeconds == 1 && decision(5700).hint.level == .dark)
    var custom = p
    precondition(policy.evaluate(p, at: 7500, idleSeconds: 7500, automatic: false).hint.line == "P2,0,0,0")
    policy.suspend()
    precondition(policy.evaluate(p, at: 7500, idleSeconds: 0, automatic: false).hint.line == "P2,2,5,0")
    policy.resetOverrides()
    custom.idleMinutes = 0
    precondition(decision(7500, nil, custom).hint.level == .dim)
    policy.display(true, at: 7600)
    policy.lock(true, at: 7600)
    precondition(decision(9000, nil, custom).hint.level == .dark)
    precondition(policy.evaluate(custom, at: 9000, idleSeconds: 9000, automatic: false).hint.level == .lit)
    let name = "local.cael.fixture." + UUID().uuidString
    let defaults = UserDefaults(suiteName: name)!
    defer { defaults.removePersistentDomain(forName: name) }
    defaults.set(Data(#"{"idleMinutes":120,"enabled":false}"#.utf8), forKey: "displayPolicy.v1")
    precondition(PowerSettings.load(defaults).idleMinutes == 120 && defaults.object(forKey: "displayPolicy.v1") == nil)
    custom.save(defaults)
    precondition(PowerSettings.load(defaults) == custom)

    var box = Outbox()
    let bundle = "P2,2,2,0\nS2,1800000000,0,0,2,7,1800000000,10080,77,1800001000,0,-1,0"
    box.post(.finished)
    box.update(bundle)
    var wire = Data()
    while let bytes = box.next(limit: 7) { wire.append(bytes) }
    precondition(String(decoding: wire, as: UTF8.self) == bundle + "\n")
    badge_init(0, 0)
    badge_link(1,1)
    for line in bundle.split(separator: "\n") { precondition(String(line).withCString { badge_receive(1,$0) } == 1) }
    var start: Int32 = 0, end: Int32 = 0
    _ = badge_tick(1,&start,&end)
    precondition(badge_power_phase() == 1)
    precondition(badge_tick(3001,&start,&end) == 0 && badge_brightness() == 0 && badge_sleeping() == 1)
    precondition("P2,0,0,0".withCString { badge_receive(3002,$0) } == 1)
    precondition(badge_tick(3002,&start,&end) == 1 && start == 0 && end == 320)
    _ = badge_tick(4502,&start,&end)
    precondition(badge_power_phase() == 0)
    print("PASS screen 10s, lock 30s, idle 5/15/30m, system sleep, wake, 1h override, settings, P2 BLE to C++")
}
