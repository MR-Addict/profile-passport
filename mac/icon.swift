import AppKit

@main
struct StationIcon {
    static func main() throws {
        let folder = URL(fileURLWithPath: CommandLine.arguments[1], isDirectory: true)
        for size in [16, 32, 128, 256, 512] {
            for scale in 1...2 {
                let n = size * scale
                let rep = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: n, pixelsHigh: n, bitsPerSample: 8,
                                           samplesPerPixel: 4, hasAlpha: true, isPlanar: false,
                                           colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
                let ctx = NSGraphicsContext(bitmapImageRep: rep)!.cgContext
                ctx.translateBy(x: 0, y: CGFloat(n))
                ctx.scaleBy(x: CGFloat(n) / 32, y: -CGFloat(n) / 32)
                ctx.addPath(CGPath(roundedRect: CGRect(x: 1, y: 1, width: 30, height: 30),
                                   cornerWidth: 7, cornerHeight: 7, transform: nil))
                ctx.clip()
                let colors = [CGColor(srgbRed: 0.13, green: 0.28, blue: 0.32, alpha: 1),
                              CGColor(srgbRed: 0.03, green: 0.07, blue: 0.12, alpha: 1)]
                let gradient = CGGradient(colorsSpace: nil, colors: colors as CFArray, locations: nil)!
                ctx.drawLinearGradient(gradient, start: .zero, end: CGPoint(x: 10, y: 32), options: [.drawsAfterEndLocation])
                StationArt.drawPassport(in: ctx)
                let suffix = scale == 2 ? "@2x" : ""
                let path = folder.appendingPathComponent("icon_\(size)x\(size)\(suffix).png")
                try rep.representation(using: .png, properties: [:])!.write(to: path)
            }
        }
    }
}
