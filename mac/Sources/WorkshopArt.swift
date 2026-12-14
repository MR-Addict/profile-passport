import SwiftUI

/// The press is a 102 × 55 point window into the harbour. All motion stays
/// inside the same pixel grid, independently of AppKit's backing scale.
struct MiniWorkshop: View {
    @ObservedObject var motion: StationMotion

    var body: some View {
        let frame = motion.frame
        Canvas { context, _ in
            context.withCGContext { WorkshopArt($0).draw(frame) }
        }
        .frame(width: 102, height: 55)
        .accessibilityHidden(true)
    }
}

private struct WorkshopArt {
    let cg: CGContext
    let ink = 0x071421, shadow = 0x152437, steel = 0x445b70, rim = 0x89aabd
    let paper = 0xfff4d3, mint = 0x86ffd0, amber = 0xffb461, coral = 0xff6538

    init(_ context: CGContext) {
        cg = context
        cg.setShouldAntialias(false)
    }

    private func box(_ x: Int, _ y: Int, _ w: Int, _ h: Int, _ color: Int) {
        guard w > 0 && h > 0 else { return }
        cg.setFillColor(red: CGFloat(color >> 16) / 255, green: CGFloat(color >> 8 & 255) / 255,
                        blue: CGFloat(color & 255) / 255, alpha: 1)
        cg.fill(CGRect(x: x, y: y, width: w, height: h))
    }

    private func bevel(_ x: Int, _ y: Int, _ w: Int, _ h: Int, _ c: Int) {
        box(x + 1, y, w - 2, h, c)
        box(x, y + 1, w, h - 2, c)
    }

    private func star(_ x: Int, _ y: Int, _ color: Int) {
        box(x - 2, y, 5, 1, color)
        box(x, y - 2, 1, 5, color)
    }

    private func harbour(_ step: Int, lamp: Int) {
        for (i, c) in [0x0c1c34, 0x112948, 0x123455, 0x194862, 0x236077, 0x33839a].enumerated() {
            box(0, 6 * i, 102, 6, c)
        }
        for i in 0..<27 { box(7 + (i * 37) % 94, 3 + (i * 7) % 21 + i % 3, 1, 1, i % 3 == 0 ? paper : rim) }
        star(11, 10, mint)
        star(53, 7, paper)
        // A ringed planet seen through the open shutters.
        bevel(30, 3, 10, 14, 0x3a758f)
        bevel(28, 5, 14, 10, 0x3a758f)
        bevel(31, 4, 9, 10, 0x5bc0c1)
        bevel(35, 5, 5, 3, 0x9bf8d4)
        box(29, 12, 11, 2, 0x375f80)
        for j in 0..<8 { box(24 + j * 3, 14 - j, 3, 1, j < 2 || j > 5 ? amber : paper) }
        for i in 0..<19 {
            let h = 2 + i * 13 % 8
            box(i * 6, 35 - h, 6, h, 0x19415c)
            box(i * 6 + 3, 37 - h, 2, 1, i % 3 == 1 ? amber : 0x38839a)
        }
        box(0, 35, 102, 20, 0x14374a)
        box(0, 35, 102, 1, 0x63b2bc)
        box(0, 41, 102, 14, 0x0e2a40)
        for i in 0..<23 {
            box((i * 31 + min(step, 4 - step)) % 102, 37 + i * 7 % 18, 2 + i % 6, 1, i % 7 == 0 ? amber : 0x30849c)
        }
        // Lighthouse and a broken reflection in the bay.
        box(92, 21, 4, 14, paper)
        box(92, 27, 4, 3, coral)
        box(95, 25, 1, 10, 0xb36049)
        box(90, 24, 8, 1, shadow)
        box(91, 20, 6, 1, shadow)
        box(92, 19, 4, 1, coral)
        box(93, 17, 2, 2, shadow)
        box(93, 21, 2, 3, lamp)
        box(91, 37, 6, 1, lamp)
        box(93 + step % 2, 40, 3, 1, amber)
        box(0, 46, 8, 9, shadow)
        box(8, 46, 4, 9, ink)
        box(65, 46, 5, 8, ink)
        box(0, 38, 77, 9, ink)
        box(0, 38, 76, 1, rim)
        box(0, 39, 74, 2, steel)
        box(0, 41, 74, 3, 0x273647)
        box(0, 44, 73, 1, 0x814430)
        for i in 0..<5 {
            box(4 + i * 4, 41, 2, 1, amber)
            box(3 + i * 4, 42, 2, 1, coral)
        }
        for i in 0..<4 { box(53 + i * 5, 41, 3, 2, i == step ? paper : lamp) }
    }

    private func sprout(lift: Int, smiling: Bool) {
        let y = 25 - lift
        box(13, y + 11, 5, 2, amber)
        box(22, y + 11, 5, 2, amber)
        // Dark outline, asymmetric sprout and two shades of paper.
        bevel(18, y - 8, 4, 7, ink)
        bevel(20, y - 12, 11, 7, ink)
        box(23, y - 11, 7, 3, mint)
        box(21, y - 10, 6, 3, 0x49b995)
        box(19, y - 7, 3, 3, 0x49b995)
        box(24, y - 11, 5, 1, 0xe8ffac)
        for (i, half) in [3, 5, 6, 7, 8, 9, 10, 11, 11, 11, 11, 11, 11, 11, 10, 8].enumerated() {
            box(20 - half, y - 5 + i, half * 2, 1, ink)
            box(21 - half, y - 5 + i, half * 2 - 2, 1, i > 12 ? 0xffcf90 : paper)
        }
        box(13, y + 11, 14, 1, ink)
        box(13, y + 5, 3, 1, 0xff966e)
        box(24, y + 5, 3, 1, 0xff966e)
        box(19, y + 5, 3, 1, shadow)
        for x in [15, 24] {
            if smiling {
                box(x - 1, y + 2, 4, 1, ink)
                box(x, y + 1, 2, 1, ink)
            } else {
                box(x, y + 1, 2, 3, ink)
            }
        }
    }

    private func hinge(_ x: Int, _ y: Int) {
        bevel(x - 4, y - 4, 9, 9, ink)
        bevel(x - 3, y - 3, 7, 7, coral)
        box(x - 2, y - 3, 5, 1, amber)
        box(x - 1, y - 1, 3, 3, shadow)
        box(x, y, 1, 1, paper)
    }

    private func arm(depth: Int, clamp: Int, charge: Int, lamp: Int) {
        // Pivot and hydraulic ram. The claw retracts ahead of the catapult.
        bevel(66, 11, 9, 28, ink)
        box(68, 15, 5, 21, steel)
        box(68, 14, 1, 20, rim)
        box(70, 19, 2, 8, lamp)
        bevel(63, 32, 14, 6, ink)
        box(65, 33, 10, 3, steel)
        box(66, 33, 8, 1, rim)
        bevel(45, 9, 28, 7, ink)
        box(49, 10, 19, 4, steel)
        box(49, 10, 19, 1, rim)
        for i in 0..<3 { box(54 + 4 * i, 12, 2, 2, i < charge ? paper : coral) }
        box(45, 13, 7, depth + 2, ink)
        box(46, 13, 5, depth + 2, steel)
        box(47, 13, 2, depth + 2, rim)
        for side in [-1, 1] {
            let x = 47 + side * (7 - clamp)
            box(x, 14 + depth, 3, 7, ink)
            box(x + 1, 15 + depth, 1, 5, amber)
            box(x + (side == 1 ? -1 : 1), 20 + depth, 3, 2, coral)
        }
        bevel(40 + clamp, 13 + depth, 17 - clamp * 2, 5, ink)
        box(42 + clamp, 14 + depth, 13 - clamp * 2, 2, steel)
        box(47, 15 + depth, 3, 1, lamp)
        hinge(70, 12)
        hinge(48, 12)
        box(33, 35, 30, 3, ink)
        box(34, 35, 28, 1, amber)
        for i in 0..<6 { box(35 + i * 5, 37, 3, 1, i < charge * 2 ? lamp : steel) }
    }

    private func plane(_ x: Int, _ y: Int) {
        for i in 0..<16 {
            let dy = (15 - i) / 3
            box(x + 7 - i, y - dy, 1, dy + 1, paper)
            box(x + 7 - i, y + 1, 1, dy, rim)
        }
        box(x - 4, y, 12, 1, amber)
        box(x + 3, y + 1, 2, 4, paper)
        box(x + 9, y - 2, 4, 1, mint)
        box(x + 10, y + 1, 6, 1, paper)
    }

    private func boat(_ x: Int, _ y: Int) {
        for i in 0..<6 { box(x - 2, y - 7 + i, 1 + i, 1, i % 2 == 0 ? paper : 0xffe2ab) }
        for i in 0..<3 {
            box(x - 7 + i, y - 2 + i, 14 - i * 2, 1, i == 0 ? paper : rim)
            box(x - 7 + i, y - 2 + i, 4, 1, amber)
        }
    }

    func draw(_ frame: WorkshopFrame) {
        let step = frame.busyStep ?? 0
        let t = frame.reduced ? nil : frame.flightMS
        let lamp = frame.icon == .closed ? steel : mint
        harbour(step, lamp: lamp)
        var depth = [2, 4, 6, 4][step], clamp = 0, charge = step
        var lift = step == 2 ? 1 : 0
        var projectile: (Int, Int)?
        if let t {
            depth = 2
            charge = 0
            lift = 0
            switch t {
            case ..<900:
                let left = 900 - t
                projectile = (48 + 63 * left / 900, 30 - 24 * left * left / 810000)
            case ..<1800:
                let fold = min(t - 900, 1800 - t)
                depth += fold * 10 / 450
                clamp = fold * 4 / 450
                let width = 9 - clamp
                box(48 - width, 29, 2 * width, 6, paper)
                box(48 - width, 32, width, 3, amber)
                box(48, 30, 1, 5, rim)
            case ..<2300:
                charge = 1 + (t - 1800) / 167
                boat(48 - charge, 34)
            case ..<2900:
                let p = t - 2300
                lift = min(p, 600 - p) / 60
                let x = 45 + p * 42 / 600, y = 34 + p * (p - 450) / 7500
                projectile = (x, y)
                box(x - 16, y - 3, 7, 1, mint)
                box(x - 21, y, 10, 1, amber)
                star(48, 28, paper)
            default:
                boat(87, 46)
                let r = (t - 2900) / 45
                for d in [-1, 1] {
                    box(86 + d * (6 + r), 43 - r, 2, 2, mint)
                    box(84 + d * (5 + r), 48, 5, 1, paper)
                }
            }
        } else {
            boat(48, 34)
        }
        arm(depth: depth, clamp: clamp, charge: charge, lamp: lamp)
        if let (x, y) = projectile, let t {
            if t < 900 { plane(x, y) } else { boat(x, y) }
        }
        sprout(lift: lift, smiling: lift > 1 || (t ?? 0) >= 2900 || frame.icon == .closed)
    }
}
