// Build new English font sheets from vector outlines at the game's exact UVs.
import AppKit
import CoreText

enum FontError: Error { case invalidSheet, missingOutline(String) }

func drawSheet(_ destination: String, _ size: Int, _ face: String) throws {
    guard let font = NSFont(name: face, size: 128),
          let ctx = CGContext(data: nil, width: size, height: size, bitsPerComponent: 8,
                              bytesPerRow: size * 4, space: CGColorSpaceCreateDeviceRGB(),
                              bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue)
    else { throw FontError.invalidSheet }
    ctx.setFillColor(gray: 1, alpha: 1)
    for code in 33...126 {
        guard let values = readLine()?.split(separator: " ").compactMap({Int($0)}),
              values.count == 4 else { throw FontError.invalidSheet }
        let v = values.map { CGFloat($0 * 4) }
        let cell = CGRect(x: v[0], y: CGFloat(size) - v[1] - v[3], width: v[2], height: v[3])
        guard cell.maxX <= CGFloat(size), cell.maxY <= CGFloat(size), cell.minY >= 0
        else { throw FontError.invalidSheet }
        var scalar = UniChar(code)
        var glyph = CGGlyph()
        guard CTFontGetGlyphsForCharacters(font, &scalar, &glyph, 1),
              let path = CTFontCreatePathForGlyph(font, glyph, nil)
        else { throw FontError.missingOutline(String(UnicodeScalar(code)!)) }
        let bounds = path.boundingBoxOfPath
        // Leave a clear sample between cells, even for narrow punctuation.
        let bearing = size == 1024 ? max(1, min(3.5, cell.width * 0.06)) : 1
        let box = cell.insetBy(dx: bearing, dy: 1)
        ctx.saveGState()
        ctx.translateBy(x: box.minX, y: box.minY)
        ctx.scaleBy(x: box.width / bounds.width, y: box.height / bounds.height)
        ctx.translateBy(x: -bounds.minX, y: -bounds.minY)
        ctx.addPath(path)
        ctx.fillPath(using: .winding)
        ctx.restoreGState()
    }
    guard let image = ctx.makeImage(),
          let png = NSBitmapImageRep(cgImage: image).representation(using: .png, properties: [:])
    else { throw FontError.invalidSheet }
    try png.write(to: URL(fileURLWithPath: destination), options: .atomic)
}

for file in CommandLine.arguments.dropFirst() {
    guard let size = readLine().flatMap(Int.init) else { throw FontError.invalidSheet }
    try drawSheet(file, size * 4, size == 256 ? "MarkerFelt-Wide" : "ArialRoundedMTBold")
}
