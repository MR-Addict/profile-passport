import AppKit

enum StationArt {
    // The menu extra stays a template at every frame, including the wink.
    static func icon(frame: Int = 0) -> NSImage {
        let image = NSImage(size: NSSize(width: 20, height: 18), flipped: true) { _ in
            NSColor.black.setFill()
            func pixel(_ x: Int, _ y: Int, _ w: Int, _ h: Int) {
                NSRect(x: x, y: y, width: w, height: h).fill()
            }
            // Clip, two rails and the rounded base of the Passport.
            pixel(7, 0, 6, 4)
            pixel(4, 2, 2, 2)
            pixel(14, 2, 2, 2)
            pixel(2, 4, 2, 12)
            pixel(16, 4, 2, 12)
            pixel(3, 3, 1, 1)
            pixel(16, 3, 1, 1)
            pixel(3, 16, 14, 1)
            pixel(4, 17, 12, 1)
            // A seedling peeking out of the badge.
            let y = (3...8).contains(frame) || (15...18).contains(frame) ? -1 : 0
            pixel(10, 6 + y, 4, 1)
            pixel(9, 7 + y, 4, 1)
            pixel(9, 8 + y, 2, 1)
            pixel(7, 9 + y, 6, 1)
            pixel(6, 10 + y, 8, 1)
            pixel(5, 11 + y, 2, 2)
            pixel(9, 11 + y, 2, 2)
            pixel(13, 11 + y, 2, 2)
            if (8...14).contains(frame) { pixel(11, 11 + y, 2, 1) }
            pixel(6, 13 + y, 8, 1)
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
