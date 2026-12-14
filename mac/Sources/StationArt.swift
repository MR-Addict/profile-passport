import AppKit

enum StationArt {
    enum Pose: CaseIterable { case closed, chat, focus, away, rest, blink, wink, plane, chip }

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
            if pose == .plane {
                for i in 0..<9 {
                    pixel(16 - i * 2, 1 + i, 3, 1)
                    pixel(17 - i, 1 + i * 2, 1, i == 8 ? 1 : 2)
                }
                pixel(2, 10, 4, 1)
                pixel(5, 11, 2, 5)
                for i in 0..<6 { pixel(6 + i, 10 - i, 2, 1) }
                for i in 0..<4 { pixel(6 + i, 13 - i, 1, 3) }
                for i in 0..<5 { pixel(6 + i, 12 + i, 2, 1) }
                return true
            }
            if pose == .chip {
                for i in stride(from: 5, through: 14, by: 4) {
                    pixel(i, 0, 2, 3)
                    pixel(i, 15, 2, 3)
                    pixel(1, i - 1, 3, 2)
                    pixel(16, i - 1, 3, 2)
                }
                pixel(4, 2, 12, 2)
                pixel(4, 14, 12, 2)
                pixel(3, 4, 2, 10)
                pixel(15, 4, 2, 10)
                for i in 0..<3 { pixel(6 + i, 8 + i, 2, 2) }
                for i in 0..<5 { pixel(8 + i, 10 - i, 2, 2) }
                return true
            }

            // The same headband frames all four expressions. When Cael is
            // away, only the headphones remain on the chair.
            pixel(6, 1, 8, 1)
            for left in [true, false] {
                pixel(left ? 4 : 13, 2, 3, 1)
                pixel(left ? 3 : 16, 3, 1, 5)
                pixel(left ? 1 : 16, 7, 3, 6)
                pixel(left ? 0 : 19, 8, 1, 4)
            }
            if pose == .away {
                pixel(15, 13, 2, 2)
                pixel(11, 15, 5, 1)
                pixel(10, 14, 3, 2)
                return true
            }
            pixel(6, 3, 8, 2)
            pixel(4, 4, 12, 2)
            pixel(4, 6, 3, 1)
            pixel(8, 6, 3, 1)
            pixel(12, 6, 4, 1)
            pixel(4, 7, 1, 7)
            pixel(15, 7, 1, 7)
            pixel(5, 14, 2, 1)
            pixel(13, 14, 2, 1)
            pixel(7, 15, 6, 1)
            for left in [true, false] {
                let x = left ? 6 : 11
                if pose == .focus {
                    pixel(x - 1, 8, 5, 1)
                    pixel(x - 1, 9, 1, 2)
                    pixel(x + 3, 9, 1, 2)
                    pixel(x, 11, 3, 1)
                    pixel(x + 1, 9, 1, 1)
                } else if pose == .rest {
                    pixel(x, 9, 3, 1)
                    pixel(x + (left ? 0 : 2), 8, 1, 1)
                } else if pose == .closed || pose == .blink || (pose == .wink && !left) {
                    pixel(x, 10, 3, 1)
                } else {
                    pixel(x + (left ? 1 : 0), 8, 2, 3)
                }
            }
            if pose == .chat || pose == .blink || pose == .wink {
                pixel(8, 12, 1, 1)
                pixel(11, 12, 1, 1)
                pixel(9, 13, 2, 1)
            } else if pose == .rest {
                pixel(9, 12, 2, 2)
            } else {
                pixel(9, 13, 2, 1)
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
