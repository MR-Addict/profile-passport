import CoreBluetooth
import Foundation
import OSLog

struct BadgeCandidate: Identifiable, Equatable {
    let id: UUID
    let name: String
    let rssi: Int
}

// All callbacks and commands run on the main queue. No outbound application
// traffic until authenticated write, subscription and an initial read succeed.
final class BadgeLink: NSObject, ObservableObject, CBCentralManagerDelegate, CBPeripheralDelegate {
    private static let service = CBUUID(string: "7FB2CA10-BEAC-47FD-912E-C0DEF0100001")
    private static let rx = CBUUID(string: "7FB2CA11-BEAC-47FD-912E-C0DEF0100001")
    private static let tx = CBUUID(string: "7FB2CA12-BEAC-47FD-912E-C0DEF0100001")
    private static let deviceKey = "pairedPeripheral"
    private static let upgrade = "需要工牌和 Cael Station 同时升级到 v2"
    private var central: CBCentralManager!
    private var peripheral: CBPeripheral?
    private var discovered = [UUID: CBPeripheral]()
    private var discoveringService: CBService?
    private var retriedDiscovery = false
    private var rx: CBCharacteristic?
    private var tx: CBCharacteristic?
    private var outbox = Outbox()
    private var session = DeviceSession()
    private var writing = false
    private var wanted = false
    private var deadline: Timer?
    private var scanTimer: Timer?
    private var retry: Timer?
    private var activity: NSObjectProtocol?
    private let origin = ContinuousClock.now
    private var now: TimeInterval {
        let delta = origin.duration(to: .now).components
        return Double(delta.seconds) + Double(delta.attoseconds) / 1e18
    }
    private var knownID: UUID? {
        UserDefaults.standard.string(forKey: Self.deviceKey).flatMap(UUID.init(uuidString:))
    }

    @Published private(set) var status = "等待蓝牙"
    @Published private(set) var ready = false
    @Published private(set) var connecting = false
    @Published private(set) var denied = false
    @Published private(set) var poweredOn = false
    @Published private(set) var paired = false
    @Published private(set) var scanning = false
    @Published private(set) var candidates: [BadgeCandidate] = []
    @Published private(set) var name = "Cael Passport"
    @Published private(set) var report: DeviceReport?
    @Published private(set) var pending = false
    @Published private(set) var message: String?
    var onChange: (() -> Void)?
    var onSelectionChanged: (() -> Void)?

    func start(paused: Bool) {
        paired = knownID != nil
        wanted = !paused && paired
        UserDefaults.standard.removeObject(forKey: "initialScan")
        central = CBCentralManager(delegate: self, queue: .main,
                                   options: [CBCentralManagerOptionShowPowerAlertKey: false])
    }

    func centralManagerDidUpdateState(_ manager: CBCentralManager) {
        poweredOn = manager.state == .poweredOn
        denied = manager.state == .unauthorized
        if manager.state != .poweredOn { clearLink() }
        switch manager.state {
        case .poweredOn:
            if wanted { connect() } else { status = paired ? "已断开" : "尚未配对" }
        case .poweredOff: status = "请开启 Mac 蓝牙"
        case .unauthorized: status = "需要允许蓝牙访问"
        case .unsupported: status = "此 Mac 不支持 BLE"
        default: status = "蓝牙初始化中"
        }
    }

    func connect() {
        // Restoring sync before authorization completes must not lose the
        // saved connection intent. No settings are queued while offline.
        if paired { wanted = true }
        guard central?.state == .poweredOn, peripheral == nil else { return }
        guard let id = knownID else { scan(); return }
        wanted = true
        retry?.invalidate()
        if let saved = central.retrievePeripherals(withIdentifiers: [id]).first {
            begin(saved)
        } else {
            connecting = true
            status = "正在寻找已选择的工牌…"
            central.scanForPeripherals(withServices: [Self.service])
            setDeadline(20, message: "工牌不在附近", retryable: true)
        }
    }

    func scan() {
        guard central?.state == .poweredOn else { return }
        stopScan()
        if !ready && peripheral == nil {
            wanted = false
            retry?.invalidate()
            deadline?.invalidate()
            connecting = false
            status = "正在搜索工牌…"
        }
        scanning = true
        central.scanForPeripherals(withServices: [Self.service])
        scanTimer = Timer.scheduledTimer(withTimeInterval: 15, repeats: false) { [weak self] _ in
            guard let self else { return }
            self.stopScan(keepResults: true)
            if self.peripheral == nil {
                self.status = self.candidates.isEmpty ? "未发现工牌，请靠近后重试" : "请选择附近的工牌"
            }
        }
    }

    private func stopScan(keepResults: Bool = false) {
        scanTimer?.invalidate()
        if central?.state == .poweredOn && central.isScanning { central.stopScan() }
        scanning = false
        if !keepResults {
            candidates.removeAll()
            discovered.removeAll()
        }
    }

    func centralManager(_ central: CBCentralManager, didDiscover device: CBPeripheral,
                        advertisementData: [String: Any], rssi RSSI: NSNumber) {
        if scanning {
            let title = advertisementData[CBAdvertisementDataLocalNameKey] as? String ?? device.name ?? "Cael Passport"
            discovered[device.identifier] = device
            candidates.removeAll { $0.id == device.identifier }
            candidates.append(BadgeCandidate(id: device.identifier, name: title, rssi: RSSI.intValue))
            candidates.sort { $0.rssi > $1.rssi }
        } else if wanted && connecting && peripheral == nil && knownID == device.identifier {
            begin(device)
        }
    }

    func select(_ candidate: BadgeCandidate) {
        guard central?.state == .poweredOn, let device = discovered[candidate.id] else { return }
        if device === peripheral { stopScan(); return }
        if knownID != candidate.id { onSelectionChanged?() }
        clearLink()
        wanted = true
        begin(device)
    }

    private func begin(_ device: CBPeripheral) {
        stopScan()
        retry?.invalidate()
        retriedDiscovery = false
        peripheral = device
        device.delegate = self
        connecting = true
        status = "正在连接工牌…"
        central.connect(device)
        setDeadline(20, message: "连接超时，请靠近工牌", retryable: device.identifier == knownID)
    }

    private func setDeadline(_ seconds: Double, message: String, retryable: Bool = false) {
        deadline?.invalidate()
        deadline = Timer.scheduledTimer(withTimeInterval: seconds, repeats: false) { [weak self] _ in
            guard let self else { return }
            if retryable && self.paired { self.reconnect() } else { self.stop(message) }
        }
    }

    func centralManager(_ central: CBCentralManager, didConnect device: CBPeripheral) {
        guard wanted, device === peripheral else { return }
        discover(device)
    }

    private func discover(_ device: CBPeripheral) {
        discoveringService = nil
        setDeadline(12, message: "工牌未响应", retryable: device.identifier == knownID)
        device.discoverServices([Self.service])
    }

    func peripheral(_ device: CBPeripheral, didModifyServices invalidated: [CBService]) {
        guard device === peripheral, invalidated.contains(where: { $0.uuid == Self.service }) else { return }
        resetSession()
        connecting = true
        status = "正在重新识别工牌…"
        discover(device)
    }

    func peripheral(_ device: CBPeripheral, didDiscoverServices error: Error?) {
        guard device === peripheral else { return }
        guard error == nil, let service = device.services?.first(where: { $0.uuid == Self.service })
        else { stop("未找到 Cael 服务，请检查固件"); return }
        discoveringService = service
        device.discoverCharacteristics([Self.rx, Self.tx], for: service)
    }

    func peripheral(_ device: CBPeripheral, didDiscoverCharacteristicsFor service: CBService, error: Error?) {
        guard device === peripheral, service === discoveringService else { return }
        discoveringService = nil
        guard error == nil, let channel = service.characteristics?.first(where: { $0.uuid == Self.rx }),
              channel.properties.contains(.write) else { stop(Self.upgrade); return }
        rx = channel
        tx = service.characteristics?.first { $0.uuid == Self.tx && $0.properties.contains([.read, .notify]) }
        status = device.identifier == knownID ? "验证已配对工牌…" : "请在系统配对框输入工牌上的六位数"
        // Authenticate even on an old cached GATT table to allow Service Changed.
        writing = true
        setDeadline(70, message: "配对超时，请重新连接")
        device.writeValue(Data([10]), for: channel, type: .withResponse)
    }

    func peripheral(_ device: CBPeripheral, didWriteValueFor channel: CBCharacteristic, error: Error?) {
        guard device === peripheral, channel === rx else { return }
        writing = false
        guard error == nil else {
            if ready { reconnect() } else { stop("未通过配对，请检查两端蓝牙配对记录") }
            return
        }
        if ready { flush(); return }
        status = "正在读取工牌状态…"
        if let tx {
            setDeadline(8, message: Self.upgrade)
            device.setNotifyValue(true, for: tx)
        } else if !retriedDiscovery {
            // Let a bonded client receive Service Changed. Some cached tables
            // are refreshed only on the next discovery, without a callback.
            retriedDiscovery = true
            deadline?.invalidate()
            deadline = Timer.scheduledTimer(withTimeInterval: 2, repeats: false) { [weak self] _ in
                guard let self, let device = self.peripheral, !self.ready else { return }
                self.resetSession()
                self.discover(device)
            }
        } else {
            setDeadline(6, message: "未发现 v2 状态通道，请同步升级两端或检查蓝牙缓存")
        }
    }

    func peripheral(_ device: CBPeripheral, didUpdateNotificationStateFor channel: CBCharacteristic, error: Error?) {
        guard device === peripheral, channel === tx else { return }
        guard error == nil else { stop("无法订阅工牌状态，请重新连接"); return }
        switch subscription.updated(notifying: channel.isNotifying, ready: ready) {
        case .disable: device.setNotifyValue(false, for: channel)
        case .enable: device.setNotifyValue(true, for: channel)
        case .read: device.readValue(for: channel)
        case .ignore: break
        case .fail: reconnect()
        }
    }

    private var subscription = ReportSubscription.starting

    func peripheral(_ device: CBPeripheral, didUpdateValueFor channel: CBCharacteristic, error: Error?) {
        guard device === peripheral, channel === tx, subscription == .active else { return }
        guard error == nil, let data = channel.value else { reconnect(); return }
        guard let value = DeviceReport.decode(data) else { stop(Self.upgrade); return }
        let previous = report
        let change = session.pending
        session.receive(value, at: now)
        if let change, session.pending == nil {
            let ms = Int((now - change.started) * 1000)
            let success = session.failure == nil
            stationLog.notice("Device edit confirmed=\(success, privacy: .public) elapsedMs=\(ms, privacy: .public)")
        } else if previous?.revision != value.revision {
            stationLog.notice("Received device settings")
        }
        if previous != value { report = value }
        if !ready {
            deadline?.invalidate()
            activity = ProcessInfo.processInfo.beginActivity(options: .userInitiatedAllowingIdleSystemSleep,
                                                             reason: "同步附近工牌的时间与状态")
            name = device.name ?? "Cael Passport"
            ready = true
            connecting = false
            status = "已连接"
            paired = true
            UserDefaults.standard.set(device.identifier.uuidString, forKey: Self.deviceKey)
            stationLog.notice("Authenticated v2 device report received")
        }
        if previous != value { onChange?() }
        dispatchEdit()
    }

    func set(_ field: Setting, _ value: Int) {
        guard ready else { return }
        session.request(field, value)
        dispatchEdit()
    }

    private func dispatchEdit() {
        if let change = session.next(at: now) {
            outbox.edit(change)
            flush()
        }
        let busy = session.pending != nil
        if pending != busy { pending = busy }
        if message != session.failure { message = session.failure }
    }

    func tick() {
        guard ready else { return }
        switch session.timeout(at: now) {
        case .read:
            if let tx { peripheral?.readValue(for: tx) }
        case .resubscribe:
            if let tx, subscription == .active {
                stationLog.notice("Missing report heartbeat, renewing notification subscription")
                subscription = .clearing
                peripheral?.setNotifyValue(false, for: tx)
            }
        case .disconnect: reconnect()
        case .none: break
        }
    }

    func send(_ line: String) {
        guard ready else { return }
        outbox.update(line)
        flush()
    }

    func post(_ event: Event.Kind) {
        guard ready else { return }
        outbox.post(event)
        flush()
    }

    private func flush() {
        guard ready, !writing, let peripheral, let rx else { return }
        let limit = min(peripheral.maximumWriteValueLength(for: .withResponse),
                        max(20, peripheral.maximumWriteValueLength(for: .withoutResponse)))
        guard let data = outbox.next(limit: limit) else { return }
        writing = true
        peripheral.writeValue(data, for: rx, type: .withResponse)
    }

    func centralManager(_ central: CBCentralManager, didDisconnectPeripheral device: CBPeripheral,
                        error: Error?) {
        guard device === peripheral else { return }
        reconnect()
    }

    func centralManager(_ central: CBCentralManager, didFailToConnect device: CBPeripheral, error: Error?) {
        guard device === peripheral else { return }
        reconnect()
    }

    private func reconnect() {
        // Never fall back to an earlier badge after a new selection failed.
        if let peripheral, peripheral.identifier != knownID {
            stop("连接失败，请重新选择工牌")
            return
        }
        clearLink()
        guard wanted, paired, central.state == .poweredOn else {
            if central.state == .poweredOn { status = "工牌已断开" }
            return
        }
        connecting = true
        status = "工牌离线，等待重连…"
        retry = Timer.scheduledTimer(withTimeInterval: 5, repeats: false) { [weak self] _ in self?.connect() }
    }

    private func resetSession() {
        if let activity { ProcessInfo.processInfo.endActivity(activity) }
        activity = nil
        deadline?.invalidate()
        discoveringService = nil
        rx = nil
        tx = nil
        subscription = .starting
        outbox = Outbox()
        session = DeviceSession()
        ready = false
        writing = false
        pending = false
        report = nil
        message = nil
        onChange?()
    }

    private func clearLink() {
        retry?.invalidate()
        stopScan()
        if central?.state == .poweredOn, let device = peripheral { central.cancelPeripheralConnection(device) }
        peripheral?.delegate = nil
        peripheral = nil
        connecting = false
        resetSession()
    }

    func stop(_ reason: String = "已断开") {
        wanted = false
        clearLink()
        status = reason
    }

    func reconnectNow() {
        guard poweredOn else { return }
        stop()
        connect()
    }

    func forget() {
        stop("已清除本机工牌选择")
        paired = false
        name = "Cael Passport"
        UserDefaults.standard.removeObject(forKey: Self.deviceKey)
        onSelectionChanged?()
    }

    #if STATION_TESTS
    func simulateReport(_ value: DeviceReport?) {
        poweredOn = true
        report = value
        ready = value != nil
        paired = true
        status = ready ? "已连接" : "工牌已断开"
        denied = false
        onChange?()
    }

    func simulateDenied() {
        simulateReport(nil)
        denied = true
        status = "尚未获得蓝牙使用权限，请在系统设置中允许 Cael Station 访问蓝牙"
    }
    #endif
}
