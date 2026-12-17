import AppKit
import OSLog

let stationLog = Logger(subsystem: "local.cael.station", category: "status")

struct StretchTracker {
    static let defaultThreshold: TimeInterval = 50 * 60
    let threshold: TimeInterval
    private(set) var workingSince: Date?
    private(set) var nextReminder: Date?

    init(threshold: TimeInterval = StretchTracker.defaultThreshold) {
        self.threshold = threshold
    }

    mutating func reset() {
        workingSince = nil
        nextReminder = nil
    }

    mutating func update(presence: Snapshot.Presence, sleeping: Bool, at now: Date) -> Bool {
        guard presence == .working, !sleeping, threshold > 0 else {
            reset()
            return false
        }
        guard let due = nextReminder else {
            workingSince = now
            nextReminder = now.addingTimeInterval(threshold)
            return false
        }
        guard now >= due else { return false }
        while let next = nextReminder, now >= next {
            nextReminder = next.addingTimeInterval(threshold)
        }
        return true
    }
}

final class Station: NSObject, ObservableObject {
    let link = BadgeLink()
    let motion = StationMotion()
    @Published private(set) var snapshot = Snapshot(presence: .working, active: 0, today: 0, quota: .unavailable)
    @Published private(set) var quotaError: String?
    @Published private(set) var reading = false
    @Published private(set) var hooks = HookTrust.unknown
    @Published private(set) var paused = UserDefaults.standard.bool(forKey: "paused")
    @Published private(set) var spoolFailure = false
    private let spool = EventSpool()
    private var ledger = Ledger()
    private var stretch = StretchTracker()
    private let weatherSampler = WeatherSampler()
    @Published var power = PowerSettings.load() {
        didSet {
            if power != oldValue {
                power.save()
                sync(force: true)
            }
        }
    }
    @Published private(set) var standby = false
    @Published private(set) var keepingAwake = false
    @Published private(set) var powerStatus = "自动待机已开启"
    private var policy = DisplayPolicy()
    private var lastHint: PowerHint?
    private var nextScreenPoll: TimeInterval = 0
    // The one-hour override must expire even if the Mac sleeps overnight.
    private let started = ContinuousClock.now
    private var uptime: TimeInterval {
        let parts = started.duration(to: .now).components
        return Double(parts.seconds) + Double(parts.attoseconds) / 1e18
    }
    private var timer: Timer?
    private var watcher: DispatchSourceFileSystemObject?
    private var lastDrain = Date.distantPast
    private var lastSend = Date.distantPast
    private var nextRead = Date.distantPast
    private var firstRead = true
    private var linked = false

    func start() {
        umask(0o077)
        observeEvents()
        let workspace = NSWorkspace.shared.notificationCenter
        workspace.addObserver(self, selector: #selector(sleep), name: NSWorkspace.willSleepNotification, object: nil)
        workspace.addObserver(self, selector: #selector(wake), name: NSWorkspace.didWakeNotification, object: nil)
        workspace.addObserver(self, selector: #selector(lock), name: NSWorkspace.sessionDidResignActiveNotification, object: nil)
        workspace.addObserver(self, selector: #selector(unlock), name: NSWorkspace.sessionDidBecomeActiveNotification, object: nil)
        workspace.addObserver(self, selector: #selector(screensOff), name: NSWorkspace.screensDidSleepNotification, object: nil)
        workspace.addObserver(self, selector: #selector(screensOn), name: NSWorkspace.screensDidWakeNotification, object: nil)
        NotificationCenter.default.addObserver(self, selector: #selector(screensChanged), name: NSApplication.didChangeScreenParametersNotification, object: nil)
        if let session = CGSessionCopyCurrentDictionary() as? [String: Any], session["CGSSessionScreenIsLocked"] as? Bool == true {
            policy.lock(true, at: uptime)
        }
        let distributed = DistributedNotificationCenter.default()
        distributed.addObserver(self, selector: #selector(lock), name: .init("com.apple.screenIsLocked"), object: nil)
        distributed.addObserver(self, selector: #selector(unlock), name: .init("com.apple.screenIsUnlocked"), object: nil)
        NotificationCenter.default.addObserver(self, selector: #selector(clock), name: .NSSystemTimeZoneDidChange, object: nil)
        NotificationCenter.default.addObserver(self, selector: #selector(clock), name: .NSSystemClockDidChange, object: nil)
        link.onChange = { [weak self] in
            guard let self else { return }
            let first = self.link.ready && !self.linked
            self.linked = self.link.ready
            self.sync(force: first)
        }
        link.onSelectionChanged = { [weak self] in self?.policy.resetOverrides() }
        link.start(paused: paused)
        tick()
        let timer = Timer(timeInterval: 1, repeats: true) { [weak self] _ in self?.tick() }
        timer.tolerance = 0.1
        RunLoop.main.add(timer, forMode: .common)
        self.timer = timer
    }

    private func observeEvents() {
        do {
            try spool.prepare()
            ledger = spool.restore()
            let fd = Darwin.open(spool.inbox.path, O_EVTONLY)
            guard fd >= 0 else { spoolFailure = true; return }
            let source = DispatchSource.makeFileSystemObjectSource(fileDescriptor: fd, eventMask: .write, queue: .main)
            source.setEventHandler { [weak self] in self?.drain() }
            source.setCancelHandler { Darwin.close(fd) }
            source.resume()
            watcher = source
        } catch { spoolFailure = true }
    }

    private func drain() {
        let now = Date()
        lastDrain = now
        do {
            let events = try spool.drain(&ledger, now: now)
            spoolFailure = false
            sync()
            for event in events { send(event) }
        } catch { spoolFailure = true }
    }

    private var canControl: Bool { link.ready && !paused }
    func set(_ field: Setting, _ value: Int) {
        if canControl { link.set(field, value) }
    }

    func sleepNow() { guard canControl else { return }; policy.suspend(); sync(force: true) }
    func wakeNow() { guard canControl else { return }; policy.resume(at: uptime); sync(force: true) }
    func keepAwake() { guard canControl else { return }; policy.toggleHold(at: uptime); sync(force: true) }

    @objc private func lock() { policy.lock(true, at: uptime); sync() }
    @objc private func unlock() { policy.lock(false, at: uptime); screensChanged() }
    @objc private func sleep() { policy.system(true, at: uptime); sync(force: true) }
    @objc private func wake() {
        policy.system(false, at: uptime)
        nextScreenPoll = 0
        clock()
    }
    @objc private func screensOff() {
        policy.display(true, at: uptime)
        stationLog.notice("Workspace displays asleep")
        sync(force: true)
    }
    @objc private func screensOn() {
        policy.display(false, at: uptime)
        nextScreenPoll = uptime + 2
        stationLog.notice("Workspace displays awake")
        sync(force: true)
    }
    @objc private func screensChanged() {
        nextScreenPoll = 0
        sync(force: true)
    }
    @objc private func clock() {
        lastDrain = .distantPast
        lastSend = .distantPast
        nextRead = .distantPast
        tick()
    }

    private func tick() {
        link.tick()
        let now = Date()
        if now.timeIntervalSince(lastDrain) >= 10 || watcher == nil { drain() }
        sync()
        if !policy.sleeping, now >= nextRead { refresh() }
        #if !STATION_TESTS
        weatherSampler.refresh(at: now.timeIntervalSince1970) { [weak self] weather in
            guard let self, self.snapshot.weather != weather else { return }
            self.snapshot.weather = weather
            self.sync(force: true)
        }
        #endif
    }

    private func sync(force: Bool = false) {
        let now = Date()
        let up = uptime
        let idle = DisplaySensors.inactivity()
        if up >= nextScreenPoll && !policy.sleeping {
            // One sample per one-second tick, including the short virtual
            // display interval during an external monitor's HDMI handshake.
            nextScreenPoll = up + 0.8
            let previous = policy.darkSince != nil
            policy.sampleDisplay(DisplaySensors.allScreensDark(), at: up)
            let off = policy.darkSince != nil
            if previous != off {
                stationLog.notice("Aggregate display sleep changed to \(off, privacy: .public)")
            }
        }
        let device = link.report
        let decision = policy.evaluate(power, at: up, idleSeconds: idle, automatic: device?.automatic ?? true)
        let hint = decision.hint
        let state = Snapshot(presence: decision.presence, active: ledger.inProgress, today: ledger.completed,
                             quota: snapshot.quota, weather: snapshot.weather)
        var status = decision.status
        if let device {
            if device.peekSeconds > 0 {
                status = "临时查看 · 剩余 \(device.peekSeconds) 秒"
            } else if hint.level == .dark && device.phase != 2 {
                status = device.phase == 1 ? "正在待机…" : "正在请求待机…"
            } else if hint.level != .dark && [1,2,3].contains(device.phase) {
                status = "正在唤醒工牌…"
            }
        } else { status = paused ? "同步已暂停" : "等待工牌连接" }
        if powerStatus != status { powerStatus = status }
        let dark = canControl && hint.level == .dark
        if standby != dark { standby = dark }
        if keepingAwake != (hint.holdSeconds > 0) { keepingAwake = hint.holdSeconds > 0 }
        if force || hint.differs(from: lastHint) || state != snapshot || now.timeIntervalSince(lastSend) >= 10 {
            if hint.level != lastHint?.level {
                stationLog.notice("Display request \(hint.level.rawValue, privacy: .public) reason \(hint.reason.rawValue, privacy: .public)")
            }
            lastSend = now
            lastHint = hint
            if snapshot != state { snapshot = state }
            // One snapshot, power first. A reconnect cannot play an opening
            // chime while asleep. The first authenticated report forces a fresh pair.
            if canControl { link.send(hint.line + "\n" + state.line(at: now)) }
        }
        if stretch.update(presence: decision.presence, sleeping: policy.sleeping, at: now) {
            send(.stretch)
        }
        motion.set(awake: canSend, mood: link.report?.mood)
    }

    var canSend: Bool {
        guard canControl, !standby, let report = link.report else { return false }
        return ![1, 2].contains(report.phase)
    }

    func send(_ event: Event.Kind) {
        // Local feedback starts when queued. E2 has no delivery receipt.
        guard canSend, link.post(event) else { return }
        motion.play(event)
    }

    func togglePause() {
        paused.toggle()
        UserDefaults.standard.set(paused, forKey: "paused")
        if paused {
            link.stop("同步已暂停")
        } else {
            if link.paired { link.connect() }
            clock()
        }
    }

    func refresh() {
        guard !reading else { return }
        reading = true
        DispatchQueue.global(qos: .utility).async { [weak self] in
            let result = Result { try CodexClient.read { trust in
                DispatchQueue.main.async { [weak self] in self?.hooks = trust }
            } }
            DispatchQueue.main.async { [weak self] in self?.apply(result) }
        }
    }

    func apply(_ result: Result<Quota, Error>) {
        reading = false
        let now = Date()
        nextRead = now.addingTimeInterval(60)
        switch result {
        case .success(let quota):
            snapshot.quota = quota
            quotaError = nil
            if firstRead {
                stationLog.notice("Fetched \(quota.windows.count, privacy: .public) quota window(s)")
                firstRead = false
            }
            for window in quota.windows where Double(window.reset) > now.timeIntervalSince1970 {
                nextRead = min(nextRead, Date(timeIntervalSince1970: Double(window.reset) + 1))
            }
        case .failure(let error):
            let reason = (error as? ReadError) ?? .rpc
            quotaError = reason.display
            stationLog.error("Unable to refresh quota")
            if reason == .noWindows { snapshot.quota = .unavailable }
        }
        sync(force: true)
    }

    #if STATION_TESTS
    func simulateSession() {
        hooks = .enabled
        paused = false
        link.onChange = { [weak self] in
            guard let self else { return }
            self.motion.set(awake: self.canSend, mood: self.link.report?.mood)
        }
        link.simulateReport(DeviceReport(battery: 86, light: 2, brightness: 42, automatic: true, offlineMinutes: 10))
        snapshot.active = 2
        snapshot.today = 18
        snapshot.presence = .working
        powerStatus = "空闲 · 30:00 后待机"
        standby = false
        motion.set(awake: canSend, mood: link.report?.mood)
    }

    func simulatePending() {
        hooks = .pending
        quotaError = "暂时无法刷新额度，请检查本机 Codex 登录状态后重试。已保留最近一次有效额度。"
    }
    #endif
}
