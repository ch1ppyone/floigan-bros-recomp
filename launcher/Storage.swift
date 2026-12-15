import AppKit
import CryptoKit

enum StorageError: LocalizedError {
  case invalidVMU, conversion
  var errorDescription: String? {
    switch self {
    case .invalidVMU:
      return "Choose a formatted Floigan Bros. save file (128 KB). Your current save is unchanged."
    case .conversion:
      return "Could not extract a complete data track from this CDI. Try the original US GDI."
    }
  }
}

struct Cards {
  let card: URL
  let folder: URL
  init(root: URL, working: URL, selected: URL? = nil) {
    var path = root.appendingPathComponent("vmu_a1.bin")
    if let ini = try? String(
      contentsOf: root.appendingPathComponent("settings.ini"), encoding: .utf8)
    {
      for line in ini.components(separatedBy: .newlines) {
        let pair = line.components(separatedBy: "=").map { $0.trimmingCharacters(in: .whitespaces) }
        if pair.first == "vmu", pair.count > 1 {
          let name = pair.dropFirst().joined(separator: "=")
          if !name.isEmpty {
            path = URL(fileURLWithPath: name, relativeTo: working).standardizedFileURL
          }
        }
      }
    }
    let backups = working.appendingPathComponent("Backups")
    card = (selected ?? path).standardizedFileURL
    if card == path.standardizedFileURL {
      folder = backups
    } else {
      let id = SHA256.hash(data: Data(card.path.utf8)).map { String(format: "%02x", $0) }.joined()
      folder = backups.appendingPathComponent(id)
    }
  }
  var exists: Bool { FileManager.default.fileExists(atPath: card.path) }
  func list() -> [URL] {
    ((try? FileManager.default.contentsOfDirectory(at: folder, includingPropertiesForKeys: nil))
      ?? []).filter { $0.pathExtension == "bin" }.sorted {
        $0.lastPathComponent > $1.lastPathComponent
      }
  }
  func read(_ file: URL) throws -> Data {
    let info = try file.resourceValues(forKeys: [.fileSizeKey, .isRegularFileKey])
    guard info.isRegularFile == true, info.fileSize == 131072 else { throw StorageError.invalidVMU }
    let data = try Data(contentsOf: file)
    guard data.count == 131072, data[130560..<130576].allSatisfy({ $0 == 0x55 })
    else { throw StorageError.invalidVMU }
    return data
  }
  // Same empty filesystem as MemoryCard::format in the runtime. Never truncate an existing save.
  static func create(_ file: URL) throws {
    var data = Data(count: 256 * 512)
    let root = 255 * 512
    data.replaceSubrange(root..<root+16, with: [UInt8](repeating: 0x55, count: 16))
    data.replaceSubrange(root+16..<root+21, with: [1,255,255,255,100] as [UInt8])
    data.replaceSubrange(root+48..<root+56, with: [0x19,0x98,0x11,0x27,0,0,0x59,4] as [UInt8])
    func word(_ index: Int, _ value: Int) {
      data[index] = UInt8(value & 255)
      data[index+1] = UInt8(value >> 8)
    }
    for (i, n) in [255,0,255,254,1,253,13,5,200,31,0,128].enumerated() {
      word(root+64+i*2, n)
    }
    for i in 0..<256 {
      word(254*512+i*2, i <= 240 ? 0xfffc : (242...253).contains(i) ? i-1 : 0xfffa)
    }
    try data.write(to: file, options: .withoutOverwriting)
  }
  func backup(_ kind: String) throws {
    let data = try read(card)
    if kind == "Auto", let recent = list().first, (try? read(recent)) == data { return }
    try FileManager.default.createDirectory(at: folder, withIntermediateDirectories: true)
    let fmt = DateFormatter()
    fmt.locale = Locale(identifier: "en_US_POSIX")
    fmt.dateFormat = "yyyy-MM-dd HH.mm.ss.SSS"
    let name = fmt.string(from: Date()) + " · " + kind + " " + UUID().uuidString.prefix(6) + ".bin"
    try data.write(to: folder.appendingPathComponent(name), options: .atomic)
  }
  func restore(_ source: URL) throws {
    let data = try read(source)
    if exists { try backup("Safety") }
    try FileManager.default.createDirectory(
      at: card.deletingLastPathComponent(), withIntermediateDirectories: true)
    try data.write(to: card, options: .atomic)
  }
}

enum CDI {
  static func prepare(_ source: URL, helper: URL, cache: URL) throws -> URL {
    let fm = FileManager.default
    let values = try source.resourceValues(forKeys: [.fileSizeKey, .contentModificationDateKey])
    let key =
      "\(source.path)|\(values.fileSize ?? 0)|\(values.contentModificationDate?.timeIntervalSince1970 ?? 0)"
    let id = SHA256.hash(data: Data(key.utf8)).map { String(format: "%02x", $0) }.joined()
    let target = cache.appendingPathComponent(id)
    if let cue = sheet(target) { return cue }
    let staging = cache.appendingPathComponent(UUID().uuidString)
    try fm.createDirectory(at: staging, withIntermediateDirectories: true)
    defer { try? fm.removeItem(at: staging) }
    // Keep arguments short for CDIrip's fixed-size filename buffers.
    let input = staging.appendingPathComponent("source.cdi")
    try fm.createSymbolicLink(at: input, withDestinationURL: source)
    let job = Process()
    job.currentDirectoryURL = staging
    job.executableURL = helper
    job.arguments = ["source.cdi", ".", "-bin", "-full"]
    job.standardInput = FileHandle.nullDevice
    job.standardOutput = FileHandle.nullDevice
    job.standardError = FileHandle.nullDevice
    try job.run()
    job.waitUntilExit()
    try fm.removeItem(at: input)
    guard job.terminationStatus == 0, let cue = sheet(staging) else {
      throw StorageError.conversion
    }
    if fm.fileExists(atPath: target.path) { try fm.removeItem(at: target) }
    try fm.moveItem(at: staging, to: target)
    return target.appendingPathComponent(cue.lastPathComponent)
  }
  static func sheet(_ folder: URL) -> URL? {
    let files =
      (try? FileManager.default.contentsOfDirectory(at: folder, includingPropertiesForKeys: nil))
      ?? []
    for file in files.sorted(by: { $0.lastPathComponent > $1.lastPathComponent })
    where file.pathExtension.lowercased() == "cue" {
      guard let text = try? String(contentsOf: file, encoding: .utf8) else { continue }
      var data = false
      var tracks = 0
      var indexes = 0
      var names = 0
      var bytes = 0
      for line in text.components(separatedBy: .newlines) {
        let words = line.uppercased().split(whereSeparator: { $0.isWhitespace })
        if words.first == "FILE" {
          let parts = line.components(separatedBy: "\"")
          guard words.count >= 2 else { return nil }
          let filename =
            parts.count >= 3 ? parts[1] : String(line.split(whereSeparator: { $0.isWhitespace })[1])
          guard let track = files.first(where: { $0.lastPathComponent == filename }),
            let size = try? track.resourceValues(forKeys: [.fileSizeKey]).fileSize, size > 0
          else { return nil }
          bytes = size
          names += 1
        } else if words.first == "TRACK", words.count >= 3 {
          tracks += 1
          if words[2] == "AUDIO" { continue }
          let mode = words[2].split(separator: "/")
          guard mode.count == 2, ["MODE1", "MODE2"].contains(String(mode[0])),
            let size = Int(mode[1]), [2048, 2352].contains(size), bytes % size == 0
          else { return nil }
          data = true
        } else if words.starts(with: ["INDEX", "01"]) {
          indexes += 1
        }
      }
      if data && names == tracks && indexes == tracks { return file }
    }
    return nil
  }
}
