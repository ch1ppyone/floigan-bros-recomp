import Foundation

struct InputMap {
  static let actions = [
    "a", "b", "x", "y", "start", "dpad_up", "dpad_down", "dpad_left", "dpad_right", "ltrigger",
    "rtrigger", "stick_up", "stick_down", "stick_left", "stick_right",
    "look_up", "look_down", "look_left", "look_right", "recenter", "smoothing", "fps_counter", "screenshot", "capture", "pause_menu", "graphics",
  ]
  static let labels = [
    "A", "B", "X", "Y", "Start", "D-pad ↑", "D-pad ↓", "D-pad ←", "D-pad →", "L trigger",
    "R trigger", "Stick ↑", "Stick ↓", "Stick ←", "Stick →",
    "Cam up", "Cam down", "Cam left", "Cam right", "Recenter", "Smoothing", "FPS counter", "Screenshot", "Capture", "Game menu", "Graphics",
  ]
  static let keyboard = [
    "Z", "X", "A", "S", "Return", "Up", "Down", "Left", "Right", "Q", "W", "Up", "Down", "Left",
    "Right",
    "I", "K", "J", "L", "R", "H", "F10", "F12", "F11", "", "F6",
  ].map { $0.isEmpty ? "" : "key:" + $0 }
  static let pad =
    ["a", "b", "x", "y", "start", "dpup", "dpdown", "dpleft", "dpright"].map { "button:" + $0 }
    + ["lefttrigger+", "righttrigger+", "lefty-", "lefty+", "leftx-", "leftx+"].map { "axis:" + $0 }
    + ["axis:righty-", "axis:righty+", "axis:rightx-", "axis:rightx+", "button:rightstick",
       "", "", "", "", "button:back", ""]
  static let keys =
    (3...12).map { "F" + String($0) } + Array("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789").map { String($0) } + [
      "Up", "Down", "Left", "Right", "Space", "Return", "Tab", "Backspace", "Left Shift",
      "Right Shift", "Left Ctrl", "Right Ctrl", "Left Alt", "Right Alt", ",", ".", "/", "[", "]",
      "-", "=", ";", "'", "Home", "End", "PageUp", "PageDown", "Delete",
    ]
  static let buttons = [
    "a", "b", "x", "y", "start", "back", "dpup", "dpdown", "dpleft", "dpright", "leftshoulder",
    "rightshoulder", "leftstick", "rightstick", "misc1", "paddle1", "paddle2", "paddle3", "paddle4",
  ]
  static let axes = [
    "lefttrigger+", "righttrigger+", "lefty-", "lefty+", "leftx-", "leftx+", "righty-", "righty+",
    "rightx-", "rightx+",
  ]
  var values = [String: String]()
  var deadzone = 20
  var ramp = true
  init(file: URL? = nil) {
    for i in Self.actions.indices {
      values["keyboard." + Self.actions[i]] = Self.keyboard[i]
      values["gamepad." + Self.actions[i]] = Self.pad[i]
    }
    guard let file, let text = try? String(contentsOf: file, encoding: .utf8) else { return }
    var section = ""
    for raw in text.components(separatedBy: .newlines) {
      let line = raw.trimmingCharacters(in: .whitespaces)
      if line.hasPrefix("[") {
        section = String(line.dropFirst().dropLast())
        continue
      }
      if line.hasPrefix("#") { continue }
      guard let eq = line.firstIndex(of: "=") else { continue }
      let key = line[..<eq].trimmingCharacters(in: .whitespaces)
      let value = line[line.index(after: eq)...].trimmingCharacters(in: .whitespaces)
      if key == "deadzone" {
        deadzone = Int(value) ?? 20
      } else if key == "trigger_ramp" {
        ramp = value != "0"
      } else {
        if section == "keyboard" || section == "gamepad" { values[section + "." + key] = value }
      }
    }
  }
  func save(_ file: URL) throws {
    var text = "version = 1\ndeadzone = \(deadzone)\ntrigger_ramp = \(ramp ? 1 : 0)\n"
    for device in ["keyboard", "gamepad"] {
      text += "\n[\(device)]\n"
      for action in Self.actions {
        for key in [action, action + ".2"] {
          if let value = values[device + "." + key] { text += "\(key) = \(value)\n" }
        }
      }
    }
    try FileManager.default.createDirectory(
      at: file.deletingLastPathComponent(), withIntermediateDirectories: true)
    try text.write(to: file, atomically: true, encoding: .utf8)
  }
}
