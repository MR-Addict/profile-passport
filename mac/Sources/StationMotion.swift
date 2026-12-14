import AppKit
import Combine

// A single monotonic timeline drives the template icon, the little press and
// the launch button. Only these surfaces observe frames, never the popover's
// size controller. A delayed callback samples the current pose without catch-up.
struct WorkshopFrame: Equatable {
    var icon = StationArt.Pose.closed
    var busyStep: Int?
    var flightMS: Int?
    var manual = false
    var reduced = false

    var launchMS: Int? {
        guard manual, let ms = flightMS, ms < 1050 else { return nil }
        return ms
    }
}

struct WorkshopTimeline {
    private(set) var awake = false
    private var busy = false
    private var opened: Int?
    private var flight: Int?
    private var manual = false

    mutating func set(awake: Bool, busy: Bool, at now: Int) {
        if awake && !self.awake { opened = now }
        if !awake { opened = nil; flight = nil }
        self.awake = awake
        self.busy = awake && busy
    }

    mutating func launch(manual: Bool, at now: Int) {
        guard awake else { return }
        opened = nil
        flight = now
        self.manual = manual
    }

    mutating func reveal(at now: Int) {
        guard awake, flight.map({ now - $0 >= 3200 }) ?? true else { return }
        opened = now
    }

    func sample(at now: Int, visible: Bool, reduced: Bool) -> (frame: WorkshopFrame, interval: Int?) {
        guard awake else { return (WorkshopFrame(), nil) }
        let step = reduced ? 0 : now / 250 % 4
        let cycle: [StationArt.Pose] = [.left, .ready, .right, .ready]
        var frame = WorkshopFrame(icon: busy ? cycle[step] : .ready, busyStep: busy ? step : nil, reduced: reduced)
        if let start = flight, now - start < 3200 {
            let t = now - start
            if reduced {
                // A single, stationary button highlight, also on a silent Mac.
                if visible && manual && t < 1050 {
                    frame.flightMS = 0
                    frame.manual = true
                    return (frame, 1050 - t)
                }
                return (frame, nil)
            }
            if visible {
                frame.flightMS = t
                frame.manual = manual
            }
            let rebound: [StationArt.Pose] = [.pressed, .pressed, .spring, .spark, .spark, .spring,
                                             .ready, .pressed, .ready, .spark, .ready]
            if t / 75 < rebound.count { frame.icon = rebound[t / 75] }
            if visible || t / 75 < rebound.count { return (frame, visible ? 50 : 75) }
        }
        if !reduced, let start = opened, now - start < 480 {
            let unfold: [StationArt.Pose] = [.closed, .half, .half, .spring, .ready, .ready]
            frame.icon = unfold[(now - start) / 80]
            return (frame, 80)
        }
        return (frame, busy && !reduced ? 250 : nil)
    }
}

final class StationMotion: ObservableObject {
    @Published private(set) var frame = WorkshopFrame()
    private var timeline = WorkshopTimeline()
    private var visible = false
    private var reduced = NSWorkspace.shared.accessibilityDisplayShouldReduceMotion
    private var preference: AnyCancellable?
    private var timer: Timer?
    private var now: Int { Int(ProcessInfo.processInfo.systemUptime * 1000) }

    init() {
        preference = NSWorkspace.shared.notificationCenter
            .publisher(for: NSWorkspace.accessibilityDisplayOptionsDidChangeNotification)
            .receive(on: DispatchQueue.main)
            .sink { [weak self] _ in
                self?.reduced = NSWorkspace.shared.accessibilityDisplayShouldReduceMotion
                self?.update()
            }
    }

    deinit { timer?.invalidate() }

    func set(awake: Bool, busy: Bool) {
        timeline.set(awake: awake, busy: busy, at: now)
        update()
    }

    func showWorkshop(_ show: Bool) {
        guard show != visible else { return }
        visible = show
        if show { timeline.reveal(at: now) }
        update()
    }

    func launch(manual: Bool) {
        timeline.launch(manual: manual, at: now)
        update()
    }

    private func update() {
        let next = timeline.sample(at: now, visible: visible, reduced: reduced)
        if next.frame != frame { frame = next.frame }
        let interval = next.interval.map { Double($0) / 1000 }
        guard timer?.timeInterval != interval else { return }
        timer?.invalidate()
        timer = nil
        guard let interval else { return }
        let clock = Timer(timeInterval: interval, repeats: true) { [weak self] _ in self?.update() }
        clock.fireDate = Date().addingTimeInterval(interval)
        clock.tolerance = interval * 0.1
        RunLoop.main.add(clock, forMode: .common)
        timer = clock
    }

    #if STATION_TESTS
    func freeze(_ sample: WorkshopFrame) {
        timer?.invalidate()
        timer = nil
        frame = sample
    }
    #endif
}
