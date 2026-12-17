import SwiftUI

enum SocialMood: Int, CaseIterable {
    case chat, focus, away, rest

    var title: String {
        switch self {
        case .chat: return "来聊聊"
        case .focus: return "专注中"
        case .away: return "暂时离开"
        case .rest: return "休息一下"
        }
    }

    var symbol: String {
        switch self {
        case .chat: return "bubble.left.and.bubble.right.fill"
        case .focus: return "headphones"
        case .away: return "figure.walk"
        case .rest: return "moon.stars.fill"
        }
    }

    var color: Color {
        switch self {
        case .chat: return Color(red: 0.55, green: 0.93, blue: 0.77)
        case .focus: return Color(red: 1, green: 0.62, blue: 0.39)
        case .away: return Color(red: 0.58, green: 0.81, blue: 1)
        case .rest: return Color(red: 1, green: 0.84, blue: 0.49)
        }
    }

    var pose: StationArt.Pose {
        switch self {
        case .chat: return .chat
        case .focus: return .focus
        case .away: return .away
        case .rest: return .rest
        }
    }
}

// The preview has one main-thread owner and no access to BLE, real snapshots,
// device preferences, or sound. Reconstruct the selected instant in the same
// pixel renderer as the badge, so opening mid-animation needs no catch-up.
@MainActor
enum PortraitRaster {
    static let width = 240, height = 212
    private static let top = 8
    private static var stills: [SocialMood: CGImage] = [:]

    static func image(mood: SocialMood, frame: PortraitFrame) -> CGImage {
        let still = frame.scene == nil && frame.revealMS == nil
        if still, let cached = stills[mood] { return cached }
        var first: Int32 = 0, last: Int32 = 0
        badge_init(0, 0xcae10020 | UInt32(mood.rawValue))
        badge_link(0, 1)
        badge_receive(0, "S2,1797253200,0,0,0,0,0,0,-1,0,0,-1,0,0")
        let instant = frame.revealMS.map { 2800 + $0 } ?? 3200
        badge_tick(UInt32(instant), &first, &last)
        if let scene = frame.scene {
            badge_receive(3200, scene.event.line)
            badge_tick(3200 + UInt32(scene.ms), &first, &last)
        }

        var strip = [UInt16](repeating: 0, count: width * 20)
        var pixels = Data(count: width * height * 4)
        pixels.withUnsafeMutableBytes { raw in
            let rgba = raw.bindMemory(to: UInt32.self)
            for y in stride(from: 0, to: height, by: 20) {
                let rows = min(20, height - y)
                badge_render(&strip, Int32(y + top), Int32(rows))
                for i in 0..<(width * rows) {
                    let p = UInt32(strip[i])
                    let r = (p >> 11) * 255 / 31
                    let g = ((p >> 5) & 63) * 255 / 63
                    let b = (p & 31) * 255 / 31
                    rgba[y * width + i] = 0xff000000 | (b << 16) | (g << 8) | r
                }
            }
        }
        let result = CGImage(width: width, height: height, bitsPerComponent: 8, bitsPerPixel: 32,
                             bytesPerRow: width * 4, space: CGColorSpace(name: CGColorSpace.sRGB)!,
                             bitmapInfo: CGBitmapInfo(rawValue: CGImageAlphaInfo.noneSkipLast.rawValue),
                             provider: CGDataProvider(data: pixels as CFData)!, decode: nil,
                             shouldInterpolate: false, intent: .defaultIntent)!
        if still { stills[mood] = result }
        return result
    }
}

struct Portrait: View {
    @ObservedObject var motion: StationMotion
    let mood: SocialMood

    var body: some View {
        let image = PortraitRaster.image(mood: mood, frame: motion.frame)
        Image(decorative: image, scale: 2).interpolation(.none)
            .clipShape(RoundedRectangle(cornerRadius: 10))
            .accessibilityHidden(true)
    }
}
