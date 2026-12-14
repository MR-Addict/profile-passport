import SwiftUI

private extension Color {
    static let ink = Color(red: 0.035, green: 0.079, blue: 0.143)
    static let steel = Color(red: 0.09, green: 0.153, blue: 0.235)
    static let paper = Color(red: 1, green: 0.949, blue: 0.841)
    static let mintLight = SocialMood.chat.color
    static let coral = Color(red: 1, green: 0.399, blue: 0.242)
    static let pale = Color(red: 0.598, green: 0.737, blue: 0.779)
}

enum StationPage {
    case home, settings, standby, connection, forget, uninstall, uninstallFailed

    var title: String {
        switch self {
        case .home: return "Cael Station"
        case .settings: return "设置"
        case .standby: return "待机设置"
        case .connection: return "连接管理"
        case .forget: return "清除本机选择"
        case .uninstall, .uninstallFailed: return "卸载 Cael Station"
        }
    }

    var parent: StationPage {
        switch self {
        case .home, .settings: return .home
        case .forget: return .connection
        default: return .settings
        }
    }
}

final class StationNavigation: ObservableObject {
    @Published var page = StationPage.home
}

enum StationLayout {
    static let preferred = CGSize(width: 360, height: 502)

    static func popover(in visible: CGSize, station: Station? = nil, page: StationPage = .home) -> CGSize {
        var height = preferred.height
        switch page {
        case .home:
            if let station {
                if station.snapshot.quota.windows.count > 1 { height += 38 }
                if station.quotaError != nil { height += 38 }
                if station.hooks == .pending || station.hooks == .unavailable || station.spoolFailure { height += 26 }
                if station.link.message != nil { height += 34 }
            }
        case .settings: height = 318
        case .standby:
            height = 164
            if let station {
                if station.link.message != nil { height += 38 }
                if station.link.pending || !station.link.ready || station.paused { height += 24 }
            }
        case .connection:
            // Header, vertical insets and the device card. Only reserve the
            // space for actions and search results that are actually visible.
            height = 122
            if let station {
                let link = station.link
                if !link.ready && link.status.count > 14 { height += 16 }
                if station.paused || link.denied || link.poweredOn { height += 46 }
                if !station.paused && !link.denied && link.poweredOn {
                    height += CGFloat(min(4, link.candidates.count)) * 48
                }
                if link.paired { height += 60 }
            }
        case .forget, .uninstall, .uninstallFailed: height = 222
        }
        return CGSize(width: min(preferred.width, max(1, visible.width - 28)),
                      height: min(height, max(1, visible.height - 42)))
    }

    static func resetText(seconds: Int) -> String {
        if seconds <= 0 { return "等待更新" }
        let days = seconds / 86400, hours = seconds / 3600 % 24, minutes = seconds / 60 % 60
        if days > 0 { return "\(days)天\(hours)小时后重置" }
        if hours > 0 { return "\(hours)小时\(minutes)分钟后重置" }
        if minutes > 0 { return "\(minutes)分钟后重置" }
        return "\(seconds)秒后重置"
    }
}

// Hand-set bitmap lettering keeps the identity independent of the firmware renderer.
private struct Wordmark: View {
    private let letters: [[Int]] = [
        [15,16,16,16,16,16,15], [14,17,17,31,17,17,17], [31,16,16,30,16,16,31],
        [16,16,16,16,16,16,31], [1,1,2,4,8,16,16],
        [15,16,16,14,1,1,30], [31,4,4,4,4,4,4], [14,17,17,31,17,17,17],
        [31,4,4,4,4,4,4], [14,4,4,4,4,4,14], [14,17,17,17,17,17,14], [17,25,25,21,19,19,17]
    ]

    var body: some View {
        Canvas { context, _ in
            for (i, rows) in letters.enumerated() {
                let start = 12 * i + (i >= 4 ? 4 : 0) + (i >= 5 ? 4 : 0)
                for (y, row) in rows.enumerated() {
                    for x in 0..<5 where row & (16 >> x) != 0 {
                        let pixel = CGRect(x: start + 2 * x, y: 2 * y, width: 2, height: 2)
                        context.fill(Path(pixel), with: .color(i < 4 ? .paper : .mintLight))
                    }
                }
            }
        }.frame(width: 150, height: 14)
        .accessibilityElement().accessibilityLabel("Cael Station").accessibilityAddTraits(.isHeader)
    }
}

private struct Rule: View {
    var body: some View { Color.pale.opacity(0.19).frame(height: 1) }
}

private struct ActionStyle: ButtonStyle {
    var primary = false
    var destructive = false
    @Environment(\.isEnabled) private var enabled
    func makeBody(configuration: Configuration) -> some View {
        configuration.label.font(.system(size: 13, weight: .semibold))
            .foregroundStyle(primary ? Color.ink : destructive ? .coral : .paper)
            .frame(maxWidth: .infinity, minHeight: 35)
            .background(primary ? Color.mintLight : .steel, in: RoundedRectangle(cornerRadius: 7))
            .contentShape(Rectangle())
            .opacity(!enabled ? 0.45 : configuration.isPressed ? 0.68 : 1)
    }
}

private struct DeviceSummary: View {
    let name: String
    let report: DeviceReport?
    let status: String
    var motion: StationMotion?

    private var battery: String { report?.battery.map { "\($0)%" } ?? "—" }

    private var charge: some View {
        HStack(spacing: 5) {
            let percent = report?.battery
            let color: Color = percent.map { $0 <= 12 ? Color.coral : .mintLight } ?? .pale
            HStack(spacing: 1) {
                ZStack(alignment: .leading) {
                    RoundedRectangle(cornerRadius: 2).strokeBorder(color, lineWidth: 1.5)
                    if let percent {
                        Rectangle().fill(color).frame(width: 15 * CGFloat(percent) / 100, height: 6).padding(.leading, 3)
                    }
                }.frame(width: 21, height: 12)
                Rectangle().fill(color).frame(width: 2, height: 5)
            }
            Text(battery).font(.system(size: 13, weight: .bold, design: .monospaced)).foregroundStyle(color)
        }
        .fixedSize()
        .accessibilityElement().accessibilityLabel("工牌电量")
        .accessibilityValue(report?.battery == nil ? "未知" : battery)
    }

    var body: some View {
        let mood = report.flatMap { SocialMood(rawValue: $0.mood) }
        let accent = mood?.color ?? Color.pale
        HStack(spacing: 12) {
            if let motion {
                Portrait(motion: motion, mood: mood ?? .away)
                    .saturation(report == nil ? 0.18 : 1)
                    .brightness(report == nil || report?.phase == 2 ? -0.20 : 0)
            } else {
                Image(nsImage: StationArt.passport).interpolation(.none)
                    .saturation(report == nil ? 0 : 1).accessibilityHidden(true)
            }
            VStack(alignment: .leading, spacing: motion == nil ? 3 : 7) {
                if motion != nil {
                    HStack(spacing: 6) {
                        Text(mood?.title ?? "连接管理")
                            .font(.system(size: 21, weight: .bold)).lineLimit(1).minimumScaleFactor(0.75)
                            .foregroundStyle(accent)
                        Spacer(minLength: 0)
                        charge
                    }.padding(.bottom, 1)
                }
                if motion == nil || report != nil || status.count <= 14 {
                    HStack(spacing: 4) {
                        Text(name.isEmpty ? "Cael Passport" : name)
                            .font(.system(size: motion == nil ? 15 : 14, weight: .semibold))
                            .lineLimit(1).truncationMode(.middle)
                        if motion != nil {
                            Image(systemName: "chevron.right").font(.caption2.bold()).foregroundStyle(Color.pale)
                        }
                    }
                }
                HStack(spacing: 5) {
                    Rectangle().fill(report == nil ? Color.pale : .mintLight).frame(width: 5, height: 5)
                    Text(status).foregroundStyle(Color.pale).lineLimit(motion == nil ? 2 : 4).fixedSize(horizontal: false, vertical: true)
                }.font(.system(size: 12))
            }.frame(maxWidth: .infinity, alignment: .leading)
            if motion == nil { charge }
        }
        .padding(.leading, motion == nil ? 10 : 0).padding(.trailing, 12)
        .padding(.vertical, motion == nil ? 9 : 0)
        .background(Color.steel.opacity(0.86))
        .clipShape(RoundedRectangle(cornerRadius: 10))
    }
}

private struct GreetingLabel: View {
    @ObservedObject var motion: StationMotion

    var body: some View {
        let t = motion.frame.greetingMS ?? -1
        let queued = motion.frame.greetingQueued
        let sending = t >= 0
        let still = motion.frame.reduced
        let lift = PortraitScene.takeoff
        let windup = !still && t < lift ? max(0, t - 700) / 50 : 0
        let fly = still ? 0 : min(34, max(0, t - lift) / 7)
        let reset = still ? 0 : min(24, max(0, t - 2600) / 12)
        ZStack {
            Text(sending ? "正在打招呼" : queued ? "问候排队中" : "纸飞机问候").offset(x: 10)
            Image(systemName: "paperplane.fill")
                .offset(x: CGFloat(-36 - windup + (reset > 0 ? reset - 24 : fly)),
                        y: CGFloat(reset > 0 ? 24 - reset : -fly))
            if sending {
                Canvas { context, size in
                    for i in 0..<3 where still || (t > 200 * i && t < 2200 + i * 120) {
                        for x in [10 + i * 4, Int(size.width) - 12 - i * 4] {
                            let stripe = CGRect(x: x, y: 15 - i, width: 2, height: 5 + i * 2)
                            context.fill(Path(stripe), with: .color(.ink.opacity(0.62)))
                        }
                    }
                }
            }
        }
        .frame(maxWidth: .infinity).frame(height: 35).clipped()
        .accessibilityElement().accessibilityLabel("纸飞机问候")
        .accessibilityValue(sending ? "正在播放问候动画" : queued ? "正在等待徽章点亮" : "")
    }
}

private struct Meter: View {
    let window: QuotaWindow
    let sampled: Int
    let epoch: Int

    private var title: String {
        switch window.minutes {
        case 10080: return "周额度剩余"
        case 300: return "5 小时额度剩余"
        default: return window.title + "额度剩余"
        }
    }

    private var fresh: Bool {
        sampled > 0 && epoch >= sampled && epoch - sampled <= 180 && (window.reset == 0 || epoch < window.reset)
    }

    var body: some View {
        VStack(spacing: 6) {
            HStack(alignment: .lastTextBaseline, spacing: 6) {
                Text(title).font(.system(size: 12, weight: .semibold)).lineLimit(1)
                Text(fresh ? (window.reset > 0 ? StationLayout.resetText(seconds: window.reset - epoch) : "") : "已过期，等待更新")
                    .font(.system(size: 11)).monospacedDigit().foregroundStyle(Color.pale)
                Spacer(minLength: 0)
                Text(fresh ? "\(window.remaining)%" : "—")
                    .font(.system(size: 16, weight: .bold, design: .monospaced))
                    .foregroundStyle(fresh && window.remaining < 20 ? Color.coral : .paper)
            }
            Canvas { context, size in
                let n = 32
                let unit = (size.width + 3) / CGFloat(n)
                let charge = fresh ? CGFloat(window.remaining) / 100 * CGFloat(n) : 0
                for i in 0..<n {
                    let x = CGFloat(i) * unit
                    let block = CGRect(x: x, y: 0, width: unit - 3, height: size.height)
                    context.fill(Path(block), with: .color(.steel))
                    if charge > CGFloat(i) {
                        let fill = block.width * min(1, charge - CGFloat(i))
                        context.fill(Path(CGRect(x: x, y: 0, width: fill, height: block.height)),
                                     with: .color(window.remaining < 20 ? .coral : .mintLight))
                    }
                }
            }.frame(height: 6).accessibilityHidden(true)
        }
        .accessibilityElement(children: .combine)
    }
}

private struct CodexSummary: View {
    @ObservedObject var station: Station

    var body: some View {
        VStack(alignment: .leading, spacing: 9) {
            HStack {
                Text("CODEX").tracking(1.8).font(.system(size: 13, weight: .bold, design: .monospaced))
                    .foregroundStyle(Color.pale)
                Spacer()
                Button(action: station.refresh) {
                    HStack(spacing: 5) {
                        Image(systemName: "arrow.clockwise")
                        Text(station.reading ? "读取中" : "刷新")
                    }.font(.system(size: 12, weight: .semibold)).foregroundStyle(Color.mintLight)
                        .frame(minHeight: 22).contentShape(Rectangle())
                }.buttonStyle(.plain).disabled(station.reading)
                    .accessibilityLabel("刷新 Codex 额度").accessibilityIdentifier("cael.refresh")
            }
            TimelineView(.periodic(from: .now, by: 1)) { tick in
                let quota = station.snapshot.quota
                if quota.windows.isEmpty {
                    Text(station.reading ? "正在获取额度…" : "尚无额度数据").foregroundStyle(Color.pale)
                } else {
                    ForEach(quota.windows.indices, id: \.self) { i in
                        Meter(window: quota.windows[i], sampled: quota.sampled, epoch: Int(tick.date.timeIntervalSince1970))
                    }
                }
            }
            if let error = station.quotaError {
                Text(error).foregroundStyle(Color.coral).fixedSize(horizontal: false, vertical: true)
            }
            HStack(spacing: 0) {
                tally("进行中", station.snapshot.active)
                Color.pale.opacity(0.25).frame(width: 1, height: 14)
                tally("今日完成", station.snapshot.today)
            }.padding(.top, 2)
            if station.spoolFailure || station.hooks == .pending || station.hooks == .unavailable {
                Text(station.spoolFailure ? "无法读取本机事件" : station.hooks.rawValue)
                    .font(.system(size: 12)).foregroundStyle(Color.coral)
                    .fixedSize(horizontal: false, vertical: true)
            }
        }
    }

    private func tally(_ label: String, _ count: Int) -> some View {
        HStack(spacing: 9) {
            Text(label).font(.system(size: 12)).foregroundStyle(Color.pale)
            Text("\(count)").font(.system(size: 16, weight: .bold, design: .monospaced))
        }.frame(maxWidth: .infinity).accessibilityElement(children: .combine)
    }
}

struct MenuView: View {
    @ObservedObject var station: Station
    @ObservedObject var link: BadgeLink
    let uninstall: () -> Void
    let forget: () -> Void
    @ObservedObject var navigation = StationNavigation()

    private let levels = [10, 22, 42, 68, 100]
    // A pending write never changes the selected value. Device reports do.
    private var report: DeviceReport? { link.ready && !station.paused ? link.report : nil }
    private var canEdit: Bool { report != nil }
    private var standby: Bool { canEdit && (station.standby || report?.phase == 1 || report?.phase == 2) }

    private var status: String {
        if station.paused { return "同步已暂停" }
        guard let current = report else { return link.status }
        if link.pending { return "已连接 · 等待工牌确认" }
        if current.peekSeconds > 0 { return "已连接 · 临时查看 \(current.peekSeconds) 秒" }
        let state: String
        switch current.phase {
        case 1: state = "正在待机"
        case 2: state = "已待机"
        case 3: state = "正在唤醒"
        case 4: state = "低亮显示 \(current.brightness)%"
        default:
            if levels.indices.contains(current.light), levels[current.light] != current.brightness {
                state = "实际亮度 \(current.brightness)%"
            } else { state = "正常显示" }
        }
        return "已连接 · " + state
    }

    private var header: some View {
        HStack(spacing: 9) {
            if navigation.page == .home {
                Wordmark()
                Spacer()
                Button { navigation.page = .settings } label: {
                    Image(systemName: "gearshape.fill").font(.system(size: 16))
                        .foregroundStyle(Color.pale).frame(width: 28, height: 28).contentShape(Rectangle())
                }.buttonStyle(.plain).help("设置").accessibilityLabel("设置").accessibilityIdentifier("cael.settings")
            } else {
                Button { navigation.page = navigation.page.parent } label: {
                    Image(systemName: "chevron.left").font(.system(size: 13, weight: .semibold))
                        .frame(width: 27, height: 27).background(Color.steel, in: RoundedRectangle(cornerRadius: 6))
                }.buttonStyle(.plain).accessibilityLabel("返回").accessibilityIdentifier("cael.back")
                Text(navigation.page.title).font(.system(size: 15, weight: .bold))
                    .accessibilityAddTraits(.isHeader)
                Spacer()
                Button { navigation.page = .home } label: {
                    Image(systemName: "xmark").font(.system(size: 12, weight: .semibold))
                        .foregroundStyle(Color.pale).frame(width: 28, height: 28).contentShape(Rectangle())
                }.buttonStyle(.plain).help("返回主页").accessibilityLabel("返回主页").accessibilityIdentifier("cael.home")
            }
        }.frame(height: 28)
    }

    private var homeSummary: some View {
        Button { navigation.page = .connection } label: {
            DeviceSummary(name: link.name, report: report, status: status, motion: station.motion)
        }.buttonStyle(.plain).help("连接管理").accessibilityIdentifier("cael.device")
            .accessibilityLabel("\(link.name)，\(status)，连接管理")
            .accessibilityValue(report?.battery.map { "电量 \($0)%" } ?? "电量未知")
    }

    private var mood: some View {
        HStack(spacing: 6) {
            ForEach(SocialMood.allCases, id: \.self) { mood in
                let selected = mood.rawValue == report?.mood
                Button { station.set(.mood, mood.rawValue) } label: {
                    VStack(spacing: 5) {
                        Image(systemName: mood.symbol).font(.system(size: 15, weight: .semibold))
                            .foregroundStyle(selected ? Color.ink : mood.color).frame(height: 16)
                        Text(mood.title).font(.system(size: 12, weight: .semibold))
                            .lineLimit(1).minimumScaleFactor(0.8)
                            .foregroundStyle(selected ? Color.ink : .paper)
                    }
                    .frame(maxWidth: .infinity, minHeight: 52)
                    .background(selected ? mood.color : .steel, in: RoundedRectangle(cornerRadius: 8))
                    .contentShape(Rectangle())
                }.buttonStyle(.plain)
                    .accessibilityLabel(mood.title).accessibilityAddTraits(selected ? .isSelected : [])
                    .accessibilityIdentifier("cael.mood.\(mood.rawValue)")
            }
        }
        .disabled(!canEdit)
        .accessibilityElement(children: .contain).accessibilityLabel("社交状态")
        .accessibilityIdentifier("cael.mood")
    }

    private var light: some View {
        HStack(spacing: 6) {
            Text("亮度")
            Spacer(minLength: 0)
            HStack(spacing: 3) {
                ForEach(levels.indices, id: \.self) { i in
                    let selected = report?.light == i
                    Button { station.set(.light, i) } label: {
                        Text("\(levels[i])%").lineLimit(1).minimumScaleFactor(0.85)
                            .font(.system(size: 12, weight: .semibold, design: .monospaced))
                            .foregroundStyle(selected ? Color.ink : .paper)
                            .frame(maxWidth: .infinity, minHeight: 26)
                            .background(selected ? Color.mintLight : .steel, in: RoundedRectangle(cornerRadius: 5))
                    }
                    .buttonStyle(.plain).accessibilityLabel("亮度 \(levels[i])%")
                    .accessibilityIdentifier("cael.light.\(levels[i])")
                    .accessibilityAddTraits(selected ? .isSelected : [])
                }
            }.frame(maxWidth: 230).opacity(canEdit ? 1 : 0.45).disabled(!canEdit)
        }.frame(minHeight: 28)
    }

    private func toggle(_ name: String, field: Setting, value: Bool?) -> some View {
        HStack {
            Text(name)
            Spacer()
            if let value {
                Toggle(name, isOn: Binding(get: { value }, set: { station.set(field, $0 ? 1 : 0) }))
                    .labelsHidden().toggleStyle(.switch).controlSize(.small)
                    .disabled(link.pending).accessibilityLabel(name)
                    .accessibilityIdentifier(field == .audio ? "cael.audio" : "cael.automatic")
            } else {
                Text("—").foregroundStyle(Color.pale).frame(width: 36).accessibilityLabel("\(name)未知")
            }
        }.frame(minHeight: 26)
    }

    @ViewBuilder private var feedback: some View {
        if let text = link.message {
            Text(text).font(.system(size: 12)).foregroundStyle(Color.coral)
                .fixedSize(horizontal: false, vertical: true)
        }
    }

    private var dashboard: some View {
        VStack(alignment: .leading, spacing: 10) {
            homeSummary
            mood
            VStack(spacing: 7) {
                light
                HStack(spacing: 18) {
                    toggle("自动待机", field: .automatic, value: report?.automatic)
                    Color.pale.opacity(0.25).frame(width: 1, height: 15)
                    toggle("提示音", field: .audio, value: report?.audio)
                }
            }.padding(.horizontal, 2)
            feedback
            Rule()
            CodexSummary(station: station)
        }
    }

    private var actions: some View {
        VStack(spacing: 11) {
            Rule()
            HStack(spacing: 6) {
                Image(systemName: standby ? "moon.stars.fill" : "timer")
                    .foregroundStyle(canEdit ? Color.coral : .pale)
                Text(canEdit ? station.powerStatus : station.paused ? "同步已暂停" : "连接工牌后可控制")
                    .font(.system(size: 12, weight: .medium)).monospacedDigit()
                    .foregroundStyle(Color.pale)
            }
            HStack(spacing: 8) {
                Button {
                    if standby { station.wakeNow() } else { station.sleepNow() }
                } label: {
                    Label(standby ? "唤醒工牌" : "立即待机", systemImage: standby ? "sun.max.fill" : "moon.fill")
                }.buttonStyle(ActionStyle()).disabled(!canEdit)
                    .frame(maxWidth: 124).accessibilityIdentifier("cael.power")
                Button {
                    let frame = station.motion.frame
                    if frame.greetingMS == nil && !frame.greetingQueued { station.send(.manual) }
                } label: {
                    GreetingLabel(motion: station.motion)
                }.buttonStyle(ActionStyle(primary: true)).disabled(!station.canSend)
                    .help("让工牌上的 Cael 用纸飞机打招呼")
                    .accessibilityIdentifier("cael.plane")
            }
        }.padding(.top, 11)
    }

    private func option(_ name: String, icon: String, disclosure: Bool = false, destructive: Bool = false,
                        action: @escaping () -> Void) -> some View {
        Button(action: action) {
            HStack(spacing: 10) {
                Image(systemName: icon).frame(width: 18).foregroundStyle(destructive ? Color.coral : .pale)
                Text(name).foregroundStyle(destructive ? Color.coral : .paper)
                Spacer()
                if disclosure { Image(systemName: "chevron.right").font(.caption).foregroundStyle(Color.pale) }
            }
            .padding(.horizontal, 10).frame(minHeight: 37).contentShape(Rectangle())
        }.buttonStyle(.plain).accessibilityLabel(name)
    }

    private var settings: some View {
        VStack(spacing: 3) {
            option("待机设置", icon: "moon.stars", disclosure: true) { navigation.page = .standby }
            option(station.keepingAwake ? "结束临时常亮" : "临时常亮一小时", icon: "sun.max") {
                station.keepAwake()
                navigation.page = .home
            }.disabled(!canEdit)
            option(station.paused ? "恢复同步" : "暂停同步", icon: station.paused ? "play.circle" : "pause.circle") {
                station.togglePause()
                navigation.page = .home
            }
            option("连接管理", icon: "antenna.radiowaves.left.and.right", disclosure: true) {
                navigation.page = .connection
            }
            Rule().padding(.vertical, 5)
            option("退出 Cael Station", icon: "power") { NSApp.terminate(nil) }.keyboardShortcut("q")
            option("卸载 Cael Station", icon: "trash", destructive: true) { navigation.page = .uninstall }
        }.background(Color.steel.opacity(0.68), in: RoundedRectangle(cornerRadius: 10))
    }

    private func minutes(_ label: String, value: Int?, choices: [Int], set: @escaping (Int) -> Void) -> some View {
        HStack {
            Text(label)
            Spacer()
            Menu {
                ForEach(choices, id: \.self) { option in
                    let title = option == 0 ? "关闭" : "\(option) 分钟"
                    Button { set(option) } label: {
                        if option == value { Label(title, systemImage: "checkmark") } else { Text(title) }
                    }
                }
            } label: {
                HStack(spacing: 8) {
                    Text(value.map { $0 == 0 ? "关闭" : "\($0) 分钟" } ?? "—")
                    Image(systemName: "chevron.up.chevron.down").font(.system(size: 9, weight: .bold))
                }.frame(width: 96, height: 28).background(Color.steel, in: RoundedRectangle(cornerRadius: 6))
            }.menuStyle(.borderlessButton).menuIndicator(.hidden).fixedSize()
                .disabled(value == nil).accessibilityLabel(label)
                .accessibilityValue(value.map { $0 == 0 ? "关闭" : "\($0) 分钟" } ?? "未知")
        }.frame(minHeight: 40)
    }

    private var standbySettings: some View {
        VStack(alignment: .leading, spacing: 8) {
            minutes("空闲后熄屏", value: station.power.idleMinutes, choices: PowerSettings.options) { station.power.idleMinutes = $0 }
            Rule()
            minutes("离线后熄屏", value: report?.offlineMinutes, choices: [1, 5, 10, 30, 0]) { station.set(.offlineMinutes, $0) }
            feedback
            if link.pending { Text("等待工牌确认…").font(.caption).foregroundStyle(Color.pale) }
            else if !canEdit { Text("连接工牌后可设置离线时间").font(.caption).foregroundStyle(Color.pale) }
        }
    }

    private var connections: some View {
        VStack(alignment: .leading, spacing: 11) {
            DeviceSummary(name: link.name, report: report, status: status)
            if station.paused {
                Button("恢复同步", action: station.togglePause).buttonStyle(ActionStyle(primary: true))
            } else if link.denied {
                Button("打开蓝牙权限设置") {
                    if let url = URL(string: "x-apple.systempreferences:com.apple.preference.security?Privacy_Bluetooth") {
                        NSWorkspace.shared.open(url)
                    }
                }.buttonStyle(ActionStyle(primary: true))
            } else if link.poweredOn {
                HStack(spacing: 8) {
                    if link.paired && !link.connecting {
                        Button("重新连接", action: link.reconnectNow).buttonStyle(ActionStyle()).disabled(link.scanning)
                    } else if link.connecting {
                        Button("取消连接") { link.stop() }.buttonStyle(ActionStyle())
                    }
                    Button(link.scanning ? "正在搜索…" : "搜索附近工牌", action: link.scan)
                        .buttonStyle(ActionStyle(primary: true)).disabled(link.scanning)
                }
                ForEach(link.candidates) { candidate in
                    Button { link.select(candidate) } label: {
                        HStack(spacing: 8) {
                            VStack(alignment: .leading, spacing: 3) {
                                Text(candidate.name).lineLimit(1).truncationMode(.middle)
                                Text("\(candidate.id.uuidString.prefix(6))  ·  \(candidate.rssi) dBm")
                                    .font(.system(size: 11, design: .monospaced)).foregroundStyle(Color.pale)
                            }
                            Spacer()
                            Text("选择").fontWeight(.semibold).foregroundStyle(Color.mintLight)
                        }.frame(minHeight: 37).contentShape(Rectangle())
                    }.buttonStyle(.plain).accessibilityLabel("选择 \(candidate.name)，\(candidate.id.uuidString.prefix(6))")
                }
            }
            if link.paired {
                Rule()
                option("清除本机选择", icon: "xmark.circle", destructive: true) { navigation.page = .forget }
            }
        }
    }

    private var confirmation: some View {
        let removing = navigation.page == .uninstall
        let failed = navigation.page == .uninstallFailed
        return VStack(alignment: .leading, spacing: 20) {
            Text(failed ? "卸载未完成。请检查本机权限和 Codex 事件配置，再运行 mac/uninstall.sh。" :
                 removing ? "将移除应用、登录启动项、应用自己的 Codex 事件配置和本机统计。系统蓝牙配对会保留。" :
                    "将断开连接并清除 Cael Station 保存的工牌选择。系统蓝牙配对和工牌上的绑定均会保留。")
                .foregroundStyle(Color.pale).lineSpacing(4).fixedSize(horizontal: false, vertical: true)
            HStack(spacing: 8) {
                Button(failed ? "返回设置" : "取消") { navigation.page = navigation.page.parent }
                    .buttonStyle(ActionStyle())
                if !failed {
                    Button(removing ? "确认卸载" : "确认清除") {
                        if removing { uninstall() } else { forget(); navigation.page = .connection }
                    }.buttonStyle(ActionStyle(destructive: true))
                }
            }
        }.padding(.vertical, 8)
    }

    @ViewBuilder private var page: some View {
        switch navigation.page {
        case .home: dashboard
        case .settings: settings
        case .standby: standbySettings
        case .connection: connections
        case .forget, .uninstall, .uninstallFailed: confirmation
        }
    }

    var body: some View {
        VStack(spacing: 0) {
            header.padding(.bottom, 11)
            ScrollView(.vertical) {
                page.frame(maxWidth: .infinity, alignment: .topLeading)
            }
            .scrollBounceBehavior(.basedOnSize).scrollIndicators(.visible)
            .id(navigation.page)
            if navigation.page == .home { actions }
        }
        .padding(.horizontal, 16).padding(.top, 12).padding(.bottom, 15)
        .frame(maxWidth: .infinity, maxHeight: .infinity, alignment: .topLeading)
        .font(.system(size: 13, weight: .medium))
        .foregroundStyle(Color.paper)
        .background(Color.ink.ignoresSafeArea())
        .tint(Color.mintLight)
        .environment(\.colorScheme, .dark)
    }
}
