import Foundation
import CryptoKit

enum MonthlyDLC {
  enum Failure: LocalizedError {
    case wrongFile, unsupportedSave, noRoom, missingPayload
    var errorDescription: String? {
      switch self {
      case .wrongFile: return "Choose the All Floigan Bros. DLC package from Dreamcast Live."
      case .unsupportedSave: return "This save has an unsupported or damaged filesystem."
      case .noRoom: return "The DLC requires two free blocks and a directory entry."
      case .missingPayload: return "FBDLC.VMI is a descriptor. Place FBDLC.VMS next to it or choose the VMS directly."
      }
    }
  }

  static let filename = Data("FLOIGAN_.D01".utf8)
  static func payload(_ source: URL, cache: URL) throws -> Data {
    var url = source
    if source.pathExtension.lowercased() == "vmi" {
      let descriptor = try Data(contentsOf: source)
      guard descriptor.count == 108, descriptor[80..<88] == Data("FBDLC\0\0\0".utf8),
        descriptor[88..<100] == filename, descriptor[104..<108] == Data([0,4,0,0])
      else { throw Failure.wrongFile }
      let sibling = source.deletingLastPathComponent().appendingPathComponent("FBDLC.VMS")
      url = FileManager.default.fileExists(atPath: sibling.path) ? sibling : cache
      guard FileManager.default.fileExists(atPath: url.path) else { throw Failure.missingPayload }
    }
    guard try url.resourceValues(forKeys: [.fileSizeKey]).fileSize == 1024 else { throw Failure.wrongFile }
    let bytes = try Data(contentsOf: url)
    // Only the verified 12-month package. Never mount arbitrary input as a card.
    let digest = SHA256.hash(data: bytes).map { String(format: "%02x", $0) }.joined()
    guard digest == "3b8eeac631d6e16e01d654be5fcd0181dcdafdde596a287e967ffa3486529b8c"
    else { throw Failure.wrongFile }
    return bytes
  }

  static func install(_ payload: Data, in original: Data) throws -> Data {
    guard original.count == 131072, payload.count == 1024 else { throw Failure.unsupportedSave }
    var data = original
    func word(_ p: Int) -> Int { Int(data[p]) | (Int(data[p+1]) << 8) }
    func put(_ p: Int, _ n: Int) {
      data[p] = UInt8(n & 255)
      data[p+1] = UInt8(n >> 8)
    }
    let root = 255*512, fat = 254*512
    guard data[root..<root+16].allSatisfy({ $0 == 0x55 }),
      word(root+70) == 254, word(root+72) == 1, word(root+74) == 253,
      word(root+76) == 13, word(root+80) == 200 else { throw Failure.unsupportedSave }
    var used = Set<Int>()
    var empty: Int?
    var existing: [Int]?
    for block in (241...253).reversed() {
      guard word(fat+2*block) == (block == 241 ? 0xfffa : block-1) else { throw Failure.unsupportedSave }
      for entry in stride(from: block*512, to: (block+1)*512, by: 32) {
        if data[entry] == 0 {
          if empty == nil { empty = entry }
          continue
        }
        let length = word(entry+24)
        guard (1...200).contains(length) else { throw Failure.unsupportedSave }
        var chain = [Int]()
        var next = word(entry+2)
        for _ in 0..<length {
          guard next < 200, used.insert(next).inserted else { throw Failure.unsupportedSave }
          chain.append(next)
          next = word(fat+next*2)
        }
        guard next == 0xfffa else { throw Failure.unsupportedSave }
        if data[entry+4..<entry+16] == filename {
          guard existing == nil, length == 2, data[entry] == 0x33,
            data[chain[0]*512..<chain[0]*512+16] == payload.prefix(16)
          else { throw Failure.unsupportedSave }
          existing = chain
        }
      }
    }
    let blocks: [Int]
    if let existing { blocks = existing }
    else {
      let free = (0..<200).reversed().filter { word(fat+2*$0) == 0xfffc }
      guard let entry = empty, free.count >= 2 else { throw Failure.noRoom }
      blocks = Array(free.prefix(2))
      put(fat+2*blocks[0], blocks[1])
      put(fat+2*blocks[1], 0xfffa)
      data.replaceSubrange(entry..<entry+32, with: Data(count: 32))
      data[entry] = 0x33
      put(entry+2, blocks[0])
      data.replaceSubrange(entry+4..<entry+16, with: filename)
      // BCD date of the archived package.
      data.replaceSubrange(entry+16..<entry+24, with: [0x20,0x17,3,0x20,9,0x53,0x45,1])
      put(entry+24, 2)
    }
    for (i, block) in blocks.enumerated() {
      data.replaceSubrange(block*512..<(block+1)*512, with: payload[i*512..<(i+1)*512])
    }
    return data
  }
}
