#!/usr/bin/env swift

import AppKit
import Foundation

guard CommandLine.arguments.count == 2 else {
    fputs("usage: generate-app-icon.swift <output.icns|output.png>\n", stderr)
    exit(2)
}

let outputURL = URL(fileURLWithPath: CommandLine.arguments[1])
let fileManager = FileManager.default
let iconsetURL = fileManager.temporaryDirectory
    .appendingPathComponent("MacDisplayVolumeIcon-\(UUID().uuidString)")
    .appendingPathExtension("iconset")

// Draw into an explicit pixel buffer so 1x and Retina assets have the requested size.
func renderPNG(pixels: Int) throws -> Data {
    let space = CGColorSpace(name: CGColorSpace.sRGB)!
    guard let context = CGContext(data: nil, width: pixels, height: pixels, bitsPerComponent: 8,
                                  bytesPerRow: pixels * 4, space: space,
                                  bitmapInfo: CGImageAlphaInfo.premultipliedLast.rawValue) else {
        throw NSError(domain: "Icon bitmap", code: 1)
    }
    let scale = CGFloat(pixels) / 1024
    context.scaleBy(x: scale, y: scale)
    func color(_ r: CGFloat, _ g: CGFloat, _ b: CGFloat) -> CGColor {
        CGColor(srgbRed: r / 255, green: g / 255, blue: b / 255, alpha: 1)
    }
    func rounded(_ rect: CGRect, _ radius: CGFloat) -> CGPath {
        CGPath(roundedRect: rect, cornerWidth: radius, cornerHeight: radius, transform: nil)
    }
    func fill(_ rect: CGRect, _ radius: CGFloat, _ ink: CGColor) {
        context.setFillColor(ink)
        context.addPath(rounded(rect, radius))
        context.fillPath()
    }

    let tile = rounded(CGRect(x: 62, y: 62, width: 900, height: 900), 204)
    context.addPath(tile)
    context.clip()
    let gradient = CGGradient(colorsSpace: space,
                              colors: [color(58, 105, 231), color(31, 64, 172), color(20, 36, 108)] as CFArray,
                              locations: [0, 0.56, 1])!
    context.drawLinearGradient(gradient, start: CGPoint(x: 225, y: 930),
                               end: CGPoint(x: 810, y: 68), options: [.drawsBeforeStartLocation, .drawsAfterEndLocation])

    let ivory = color(241, 247, 255)
    let glass = color(17, 33, 80)
    let mint = color(112, 246, 211)
    // The screen contains one horizontal volume fader. Thicken the bezel at small sizes.
    fill(CGRect(x: 471, y: 260, width: 82, height: 115), 16, ivory)
    fill(CGRect(x: 355, y: 237, width: 314, height: 54), 27, ivory)
    fill(CGRect(x: 169, y: 340, width: 686, height: 440), 76, ivory)
    let inset: CGFloat = pixels <= 32 ? 52 : 39
    fill(CGRect(x: 169 + inset, y: 340 + inset, width: 686 - 2 * inset, height: 440 - 2 * inset),
         40, glass)
    fill(CGRect(x: 278, y: 533, width: 468, height: 54), 27, color(104, 130, 183))
    fill(CGRect(x: 278, y: 533, width: 288, height: 54), 27, mint)
    context.setFillColor(mint)
    context.fillEllipse(in: CGRect(x: 505, y: 495, width: 130, height: 130))

    guard let image = context.makeImage(),
          let png = NSBitmapImageRep(cgImage: image).representation(using: .png, properties: [:]) else {
        throw NSError(domain: "Icon PNG", code: 2)
    }
    return png
}

if outputURL.pathExtension.lowercased() == "png" {
    try renderPNG(pixels: 512).write(to: outputURL)
    exit(0)
}

try fileManager.createDirectory(at: iconsetURL, withIntermediateDirectories: true)
defer {
    try? fileManager.removeItem(at: iconsetURL)
}

let icons: [(Int, String)] = [
    (16, "icon_16x16.png"),
    (32, "icon_16x16@2x.png"),
    (32, "icon_32x32.png"),
    (64, "icon_32x32@2x.png"),
    (128, "icon_128x128.png"),
    (256, "icon_128x128@2x.png"),
    (256, "icon_256x256.png"),
    (512, "icon_256x256@2x.png"),
    (512, "icon_512x512.png"),
    (1024, "icon_512x512@2x.png"),
]

for icon in icons {
    try renderPNG(pixels: icon.0).write(to: iconsetURL.appendingPathComponent(icon.1))
}

try? fileManager.removeItem(at: outputURL)

let process = Process()
process.executableURL = URL(fileURLWithPath: "/usr/bin/iconutil")
process.arguments = ["-c", "icns", iconsetURL.path, "-o", outputURL.path]
try process.run()
process.waitUntilExit()

if process.terminationStatus != 0 {
    exit(process.terminationStatus)
}
