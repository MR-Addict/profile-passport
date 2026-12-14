import AppKit

// Draw at each native icon size to preserve the stepped silhouette.
let folder = URL(fileURLWithPath: CommandLine.arguments[1], isDirectory: true)
let pixels = [
    "................",
    "................",
    ".............##.",
    "..........#####.",
    ".......#####.#..",
    "....#####..###..",
    ".######..####...",
    "...##..######...",
    "....#..####.....",
    ".....###..##....",
    ".....##.........",
    ".....#..........",
    "................",
    "................",
    "................",
    "................"
]
for size in [16, 32, 128, 256, 512] {
    for scale in 1...2 {
        let n = size * scale
        let rep = NSBitmapImageRep(bitmapDataPlanes: nil, pixelsWide: n, pixelsHigh: n, bitsPerSample: 8,
                                   samplesPerPixel: 4, hasAlpha: true, isPlanar: false,
                                   colorSpaceName: .deviceRGB, bytesPerRow: 0, bitsPerPixel: 0)!
        let ctx = NSGraphicsContext(bitmapImageRep: rep)!.cgContext
        ctx.scaleBy(x: CGFloat(n) / 16, y: CGFloat(n) / 16)
        ctx.setFillColor(CGColor(red: 0.045, green: 0.095, blue: 0.15, alpha: 1))
        ctx.addPath(CGPath(roundedRect: CGRect(x: 1, y: 1, width: 14, height: 14),
                           cornerWidth: 3, cornerHeight: 3, transform: nil))
        ctx.fillPath()
        for (row, line) in pixels.enumerated() {
            for (col, fill) in line.enumerated() where fill == "#" {
                ctx.setFillColor(CGColor(red: 1, green: 0.94, blue: 0.8, alpha: 1))
                ctx.fill(CGRect(x: col, y: 14 - row, width: 1, height: 1))
            }
        }
        ctx.setFillColor(CGColor(red: 1, green: 0.392, blue: 0.239, alpha: 1))
        ctx.fill(CGRect(x: 3, y: 3, width: 1, height: 1))
        ctx.fill(CGRect(x: 4, y: 4, width: 1, height: 1))
        let suffix = scale == 2 ? "@2x" : ""
        let path = folder.appendingPathComponent("icon_\(size)x\(size)\(suffix).png")
        try rep.representation(using: .png, properties: [:])!.write(to: path)
    }
}
