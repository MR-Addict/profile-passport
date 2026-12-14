import AppKit

enum StationArt {
    static let plane = [
        "...............##",
        "............#####",
        ".........#####.##",
        "......######..##.",
        "...#######..####.",
        "########..######.",
        "..####..#######..",
        "....#.#########..",
        ".....####..####..",
        ".....###.....#...",
        ".....##..........",
        ".....#..........."
    ]

    static func icon(frame: Int = 0) -> NSImage {
        let image = NSImage(size: NSSize(width: 23, height: 18), flipped: true) { _ in
            NSColor.black.setFill()
            let x = frame < 18 ? 3 + frame : 3 - max(0, 30 - frame) * 2
            let y = frame < 18 ? 3 - frame / 2 : 3 + max(0, 30 - frame) / 2
            for (i, line) in plane.enumerated() {
                for (j, pixel) in line.enumerated() where pixel == "#" {
                    NSRect(x: x + j, y: y + i, width: 1, height: 1).fill()
                }
            }
            if frame > 0 && frame < 23 {
                for k in 0..<4 {
                    let u = frame - k * 5
                    NSRect(x: u, y: 11 - u / 3, width: 3, height: 1).fill()
                    NSRect(x: u + 4, y: 15 - u / 3, width: 2, height: 1).fill()
                }
            }
            return true
        }
        image.isTemplate = true
        return image
    }
}
