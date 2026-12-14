import AppKit

enum StationArt {
    enum Pose: CaseIterable { case closed, half, ready, left, right, pressed, spring, spark }

    // Cache a small set of template masks. AppKit supplies the correct ink in
    // both menu bar appearances, including when selected.
    private static let masks = Dictionary(uniqueKeysWithValues: Pose.allCases.map { ($0, mask($0)) })
    static func icon(_ pose: Pose = .closed) -> NSImage { masks[pose]! }

    private static func mask(_ pose: Pose) -> NSImage {
        let image = NSImage(size: NSSize(width: 20, height: 18), flipped: true) { _ in
            NSGraphicsContext.current?.cgContext.setShouldAntialias(false)
            NSColor.black.setFill()
            func pixel(_ x: Int, _ y: Int, _ w: Int, _ h: Int) {
                NSRect(x: x, y: y, width: w, height: h).fill()
            }
            let spread = pose == .closed ? 0 : pose == .half ? 1 : 2
            // Sliding jaws and an inset clasp over the two-stage workbench.
            pixel(7, 0, 6, 1)
            pixel(7, 1, 1, 2)
            pixel(12, 1, 1, 2)
            pixel(5, 3, 10, 1)
            for left in [true, false] {
                let x = left ? 2 - spread : 16 + spread
                let n = left ? 1 : -1
                let down = (left ? pose == .left : pose == .right) ? 3 : 0
                pixel(x + n, 4 + down, 2, 1)
                pixel(x, 5 + down, 2, 9 - down)
                pixel(x + n, 14, 2, 2)
                if spread > 0 { pixel(x + n * 2, 6 + down, 1, 2) }
            }
            pixel(3 - spread, 16, 14 + spread * 2, 1)
            pixel(4, 17, 12, 1)
            // The leaf lifts off the carriage, then the feet settle back.
            let lift = pose == .spring || pose == .spark ? 2 : pose == .pressed ? -1 : 0
            let y = 11 - lift
            if lift <= 0 { pixel(10, y - 5, 4, 1) }
            pixel(lift > 0 ? 10 : 9, y - 4, 4, 1)
            pixel(9, y - 3, 2, 1)
            pixel(7, y - 2, 6, 1)
            pixel(6, y - 1, 8, 1)
            pixel(5, y, 2, 2)
            pixel(9, y, 2, 2)
            pixel(13, y, 2, 2)
            if pose == .spark { pixel(11, y, 2, 1) }
            pixel(6, y + 2, 8, 1)
            if pose == .spark {
                pixel(17, 0, 1, 5)
                pixel(15, 2, 5, 1)
            }
            if lift > 0 {
                pixel(7, 14, 2, 1)
                pixel(11, 14, 2, 1)
            }
            return true
        }
        image.isTemplate = true
        return image
    }

    static let passport = NSImage(size: NSSize(width: 32, height: 32), flipped: true) { _ in
        drawPassport(in: NSGraphicsContext.current!.cgContext)
        return true
    }

    // A 32-unit grid with the origin at top left, shared by the app icon and
    // the device card. All coordinates align to pixels at native size.
    static func drawPassport(in context: CGContext) {
        context.setShouldAntialias(false)
        func rect(_ hex: Int, _ x: Int, _ y: Int, _ w: Int, _ h: Int) {
            context.setFillColor(red: CGFloat(hex >> 16) / 255, green: CGFloat(hex >> 8 & 255) / 255,
                                 blue: CGFloat(hex & 255) / 255, alpha: 1)
            context.fill(CGRect(x: x, y: y, width: w, height: h))
        }
        let ink = 0x09141e, mint = 0x89e6bb, cream = 0xfff0cd, coral = 0xff643d
        // Rim, recessed display, and the orange clasp.
        rect(0x247079, 7, 5, 18, 25)
        rect(0x247079, 5, 7, 22, 21)
        rect(mint, 7, 5, 18, 23)
        rect(mint, 5, 7, 22, 19)
        rect(0xdeffea, 7, 5, 16, 1)
        rect(0xdeffea, 5, 7, 1, 12)
        rect(0x4ab39c, 25, 7, 2, 19)
        rect(ink, 7, 7, 18, 18)
        rect(0x103142, 8, 8, 16, 15)
        rect(ink, 11, 5, 10, 3)
        rect(0xb03b2c, 12, 3, 8, 5)
        rect(coral, 12, 3, 8, 4)
        rect(0xffac68, 12, 3, 8, 1)
        rect(ink, 14, 4, 4, 1)
        // 芽芽, one asymmetric leaf and a pair of little feet.
        rect(0x48b28d, 15, 11, 2, 3)
        rect(0x48b28d, 16, 10, 4, 2)
        rect(mint, 17, 9, 4, 2)
        rect(0xd3ffa7, 17, 9, 3, 1)
        rect(0xf59e57, 12, 21, 3, 2)
        rect(0xf59e57, 17, 21, 3, 2)
        rect(cream, 14, 13, 4, 1)
        rect(cream, 12, 14, 8, 1)
        rect(cream, 11, 15, 10, 1)
        rect(cream, 10, 16, 12, 5)
        rect(0xffce8e, 11, 21, 10, 1)
        rect(ink, 12, 17, 2, 2)
        rect(ink, 18, 17, 2, 2)
        rect(coral, 11, 19, 2, 1)
        rect(coral, 19, 19, 2, 1)
        rect(0x247079, 9, 26, 7, 1)
        rect(coral, 21, 26, 2, 1)
    }
}
