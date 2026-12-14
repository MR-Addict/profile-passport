import AppKit
import Combine

struct PortraitScene: Equatable {
    let event: Event.Kind
    let ms: Int
    static let duration = 3200
    static let takeoff = 1100
    static let ignite = 1800
}

struct PortraitFrame: Equatable {
    var icon = StationArt.Pose.closed
    var scene: PortraitScene?
    var greetingQueued = false
    var revealMS: Int?
    var reduced = false

    var greetingMS: Int? { scene?.event == .manual ? scene?.ms : nil }
}

// Events use the same priorities as the badge. Ignore repeats, and hold one
// greeting behind a completion. No extra writes or device acknowledgements.
struct PortraitTimeline {
    private var mood: SocialMood?
    private var opened: Int?
    private var start = 0
    private var event: Event.Kind?
    private var waiting = false

    mutating func set(awake: Bool, mood: Int?, at now: Int) {
        let next = awake ? mood.flatMap(SocialMood.init(rawValue:)) : nil
        if next != self.mood { opened = now }
        self.mood = next
        if next == nil { event = nil; waiting = false; opened = nil }
    }

    mutating func reveal(at now: Int) {
        if mood != nil && event == nil { opened = now }
    }

    private mutating func advance(to now: Int) {
        while event != nil, now - start >= PortraitScene.duration {
            event = waiting ? .manual : nil
            waiting = false
            start += PortraitScene.duration
        }
    }

    mutating func play(_ next: Event.Kind, at now: Int) {
        guard mood != nil, next == .finished || next == .manual else { return }
        advance(to: now)
        if event == next { return }
        if event == .finished { waiting = true; return }
        opened = nil
        event = next
        start = now
    }

    mutating func sample(at now: Int, visible: Bool, reduced: Bool) -> (frame: PortraitFrame, interval: Int?) {
        guard let mood else { return (PortraitFrame(), nil) }
        advance(to: now)
        var frame = PortraitFrame(icon: mood.pose, reduced: reduced)
        if let event {
            let t = now - start
            let greeting = event == .manual
            let change = greeting ? PortraitScene.takeoff : PortraitScene.ignite
            let end = PortraitScene.duration
            if visible {
                frame.greetingQueued = waiting
                let still = greeting ? 850 : 2200
                frame.scene = PortraitScene(event: event, ms: reduced ? still : t)
            }
            if !reduced {
                frame.icon = t < change ? (greeting ? .wink : .focus) : (greeting ? .plane : .chip)
            }
            // The status bar only needs the takeoff or ignition cue. The
            // 20 fps clock is exclusive to the visible, moving portrait.
            let untilCue = (!reduced && t < change ? change : end) - t
            return (frame, visible && !reduced ? min(50 - t % 50, untilCue) : untilCue)
        }
        if !reduced, let opened {
            let age = now - opened
            if mood == .chat && age < 330 { frame.icon = age < 100 ? .blink : .wink }
            // A single glance when opening or changing moods. No idle timer.
            if visible && age < 400 {
                frame.revealMS = age
                return (frame, 50 - age % 50)
            }
            if mood == .chat && age < 330 { return (frame, (age < 100 ? 100 : 330) - age) }
        }
        return (frame, nil)
    }
}

final class StationMotion: ObservableObject {
    @Published private(set) var frame = PortraitFrame()
    private var timeline = PortraitTimeline()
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

    func set(awake: Bool, mood: Int?) {
        timeline.set(awake: awake, mood: mood, at: now)
        update()
    }

    func showPortrait(_ show: Bool) {
        guard show != visible else { return }
        visible = show
        if show { timeline.reveal(at: now) }
        update()
    }

    func play(_ event: Event.Kind) {
        timeline.play(event, at: now)
        update()
    }

    private func update() {
        let next = timeline.sample(at: now, visible: visible, reduced: reduced)
        if next.frame != frame { frame = next.frame }
        let interval = next.interval.map { Double($0) / 1000 }
        timer?.invalidate()
        timer = nil
        guard let interval else { return }
        let clock = Timer(timeInterval: interval, repeats: false) { [weak self] _ in self?.update() }
        clock.fireDate = Date().addingTimeInterval(interval)
        clock.tolerance = min(interval * 0.1, 0.01)
        RunLoop.main.add(clock, forMode: .common)
        timer = clock
    }

    #if STATION_TESTS
    func freeze(_ sample: PortraitFrame) {
        timer?.invalidate()
        timer = nil
        frame = sample
    }
    #endif
}
