import AppKit
import GameController
import SwiftUI
import UniformTypeIdentifiers

enum Tab: String, CaseIterable {
  case game = "Game"
  case video = "Video"
  case extras = "Extras"
  case saves = "Saves"
  case controls = "Controls"
  case logs = "Logs"
  var icon: String {
    switch self {
    case .game: return "gamecontroller.fill"
    case .video: return "display"
    case .extras: return "slider.horizontal.3"
    case .saves: return "externaldrive"
    case .controls: return "keyboard"
    case .logs: return "terminal"
    }
  }
}

final class Session: ObservableObject {
  static let hd = Bundle.main.bundleURL.deletingLastPathComponent()
    .appendingPathComponent("workspace/hd", isDirectory: true)
  static let textureChoices = [
    ("off", "Original"), ("video", "Custom 1"),
    ("anime", "HD 4×"), ("plus", "Custom 2"),
  ]
  static func textureFolder(_ model: String) -> URL? {
    guard model != "off", textureChoices.contains(where: { $0.0 == model }) else { return nil }
    var roots = [working.appendingPathComponent("HD", isDirectory: true)]
    if model == "anime" {
      let installed = working.appendingPathComponent("HD/4x-v1", isDirectory: true)
      if files.fileExists(atPath: installed.path) { return installed }
      roots.append(hd.appendingPathComponent("full", isDirectory: true))
    }
    roots.append(hd)
    for base in roots {
      let folder = base.appendingPathComponent(model, isDirectory: true)
      if let names = try? files.contentsOfDirectory(atPath: folder.path),
        names.contains(where: { $0.hasSuffix(".png") })
      {
        return folder
      }
    }
    return nil
  }
  static let home = Bundle.main.resourceURL!
  static let files = FileManager.default
  let logs = files.urls(for: .applicationSupportDirectory, in: .userDomainMask)[0]
    .appendingPathComponent("Floigan Bros/Logs", isDirectory: true)
  let iso = Bundle.main.bundleURL.deletingLastPathComponent().appendingPathComponent(
    "workspace/runtime/iso")
  @Published var tab = Tab.game
  @Published var disc: URL?
  @Published var status = "Choose a US disc image"
  @Published var valid = false
  @Published var busy = false
  @Published var playing = false
  @Published var transcript = ""
  @Published var errorMessage: String?
  var prepared: URL?
  static let support = files.urls(for: .applicationSupportDirectory, in: .userDomainMask)[0]
  static let working = support.appendingPathComponent("Floigan Bros", isDirectory: true)
  static let bindings = working.appendingPathComponent("bindings.txt")
  static let sharedBindings = support.appendingPathComponent(
    "dream-recomp/dream-recomp/bindings.txt")
  static func loadInput() -> InputMap {
    InputMap(file: files.fileExists(atPath: bindings.path) ? bindings : sharedBindings)
  }
  static let saveRoot = support.appendingPathComponent("dreamcomp/floiganbros")
  static let saves = working.appendingPathComponent("Saves", isDirectory: true)
  static let legacy = Cards(root: saveRoot, working: working)
  static let defaultSave = legacy.exists ? legacy.card : saves.appendingPathComponent("Floigan.sav")
  @Published var cards = Cards(root: saveRoot, working: working,
    selected: UserDefaults.standard.url(forKey: "saveFile") ?? defaultSave)
  var saveName: String {
    cards.card == Self.legacy.card ? "Original save" : cards.card.lastPathComponent
  }
  func chooseSave(_ file: URL) throws {
    let candidate = Cards(root: Self.saveRoot, working: Self.working, selected: file)
    _ = try candidate.read(file)
    guard Self.files.isWritableFile(atPath: file.path) else { throw CocoaError(.fileWriteNoPermission) }
    cards = candidate
    UserDefaults.standard.set(file, forKey: "saveFile")
    refreshCards()
  }
  func importMonthlyDLC() {
    manage {
      let picker = NSOpenPanel()
      picker.title = "All Floigan Bros. DLC"
      picker.message = "Select FBDLC.VMS or FBDLC.VMI to create a copy with all 12 months. Your original save stays unchanged."
      picker.allowedContentTypes = ["vms","vmi"].compactMap { UTType(filenameExtension: $0) }
      guard picker.runModal() == .OK, let file = picker.url else { return }
      let cache = Bundle.main.bundleURL.deletingLastPathComponent()
        .appendingPathComponent("workspace/dlc/FBDLC.VMS")
      let payload = try MonthlyDLC.payload(file, cache: cache)
      try Self.files.createDirectory(at: Self.saves, withIntermediateDirectories: true)
      let destination = NSSavePanel()
      destination.directoryURL = Self.saves
      destination.title = "Save a copy with DLC"
      destination.nameFieldStringValue = cards.card.deletingPathExtension().lastPathComponent + " DLC.sav"
      destination.allowedContentTypes = [UTType(filenameExtension: "sav") ?? .data]
      guard destination.runModal() == .OK, let output = destination.url else { return }
      let data = try MonthlyDLC.install(payload, in: cards.read(cards.card))
      try data.write(to: output, options: .withoutOverwriting)
      try chooseSave(output)
      tab = .saves
    }
  }

  func selectSave(create: Bool) {
    manage {
      try Self.files.createDirectory(at: Self.saves, withIntermediateDirectories: true)
      if create {
        let picker = NSSavePanel()
        picker.directoryURL = Self.saves
        picker.title = "New save file"
        picker.nameFieldStringValue = "Floigan.sav"
        picker.allowedContentTypes = [UTType(filenameExtension: "sav") ?? .data]
        guard picker.runModal() == .OK, let file = picker.url else { return }
        try Cards.create(file)
        try chooseSave(file)
      } else {
        let picker = NSOpenPanel()
        picker.directoryURL = Self.saves
        picker.title = "Choose save file"
        picker.message = "Open a .sav, .bin or .vmu file. Progress will be saved directly to this file."
        picker.allowedContentTypes = ["sav","bin","vmu"].compactMap { UTType(filenameExtension: $0) }
        guard picker.runModal() == .OK, let file = picker.url else { return }
        try chooseSave(file)
      }
    }
  }
  @Published var backups: [URL] = []
  @Published var hasCard = false
  @Published var input = Session.loadInput()
  @Published var controllers = "No controller connected"
  var controllerTimer: Timer?
  func updateControllers() {
    let names = GCController.controllers().map { $0.vendorName ?? "Gamepad" }
    controllers = names.isEmpty ? "No controller connected" : names.joined(separator: ", ")
  }
  func refreshCards() {
    backups = cards.list()
    hasCard = cards.exists
  }
  func manage(_ operation: () throws -> Void) {
    guard !playing else { return }
    do { try operation() } catch { errorMessage = error.localizedDescription }
    refreshCards()
  }
  func restoreCard(_ file: URL) {
    let alert = NSAlert()
    alert.messageText = "Restore this save?"
    alert.informativeText =
      "A safety copy will be kept before replacing \(saveName) with " + file.lastPathComponent
    alert.addButton(withTitle: "Cancel")
    alert.addButton(withTitle: "Restore")
    if alert.runModal() == .alertSecondButtonReturn { manage { try cards.restore(file) } }
  }
  func shortcut(_ action: String) -> String {
    let labels = ["keyboard.", "gamepad."].compactMap { prefix -> String? in
      guard let value = input.values[prefix + action], !value.isEmpty else { return nil }
      let code = String(value.split(separator: ":").last ?? "")
      return code == "rightstick" ? "R3" : code.uppercased()
    }
    return labels.isEmpty ? "See Controls" : labels.joined(separator: " / ")
  }
  func saveInput() { manage { try input.save(Self.bindings) } }
  var process: Process?
  var monitoring: Timer?

  func restore() {
    guard disc == nil, !busy else { return }
    refreshCards()
    updateControllers()
    controllerTimer = Timer.scheduledTimer(withTimeInterval: 1, repeats: true) { [weak self] _ in
      self?.updateControllers()
    }
    if let saved = UserDefaults.standard.string(forKey: "disc") {
      verify(URL(fileURLWithPath: saved))
    } else if let local = try? Self.files.contentsOfDirectory(
      at: iso, includingPropertiesForKeys: nil),
      let gdi = local.first(where: { $0.pathExtension.lowercased() == "gdi" })
    {
      verify(gdi)
    }
  }

  func choose() {
    let picker = NSOpenPanel()
    picker.allowedContentTypes = ["gdi", "chd", "cue", "cdi"].compactMap {
      UTType(filenameExtension: $0)
    }
    picker.directoryURL = disc?.deletingLastPathComponent() ?? iso
    picker.message =
      "Select Floigan Bros. Episode 1 (USA). Keep the track files beside the disc image."
    picker.prompt = "Select Disc"
    if picker.runModal() == .OK, let url = picker.url { verify(url) }
  }

  func verify(_ url: URL) {
    guard !busy, !playing else { return }
    disc = url
    valid = false
    guard Self.files.isReadableFile(atPath: url.path) else {
      status = "Image unavailable. Choose another file."
      return
    }
    prepared = url
    if url.pathExtension.lowercased() == "cdi" {
      busy = true
      status = "Extracting CDI…"
      DispatchQueue.global(qos: .userInitiated).async {
        let result = Result {
          try CDI.prepare(
            url, helper: Self.home.appendingPathComponent("runtime/cdirip"),
            cache: Self.files.urls(for: .cachesDirectory, in: .userDomainMask)[0]
              .appendingPathComponent("Floigan Bros/CDI"))
        }
        DispatchQueue.main.async {
          self.busy = false
          do {
            self.prepared = try result.get()
            self.status = "Verifying disc…"
            self.run(check: true)
          } catch {
            self.status = "CDI conversion failed"
            self.errorMessage = error.localizedDescription
          }
        }
      }
      return
    }
    status = "Verifying disc…"
    run(check: true)
  }

  func refresh() {
    let path = logs.appendingPathComponent("game.log")
    guard let file = try? FileHandle(forReadingFrom: path) else { return }
    defer { try? file.close() }
    let length = (try? file.seekToEnd()) ?? 0
    try? file.seek(toOffset: length > 48000 ? length - 48000 : 0)
    if let data = try? file.readToEnd() {
      transcript = String(decoding: data, as: UTF8.self)
    }
  }

  func run(check: Bool = false, options: [String] = []) {
    guard let disc, !playing, !busy, check || valid else { return }
    let model = UserDefaults.standard.string(forKey: "hdTextures") ?? "off"
    var textures = "off"
    if !check && model != "off" {
      guard let folder = Self.textureFolder(model) else {
        tab = .extras
        errorMessage =
          "The selected HD pack is missing. Choose Original or install the pack before launch."
        return
      }
      textures = folder.path
    }
    let job = Process()
    job.executableURL = Self.home.appendingPathComponent("runtime/floigan-bros-recomp")
    job.arguments =
      [
        "--config", Self.home.appendingPathComponent("floiganbros.toml").path,
        "--disc", (prepared ?? disc).path, "--set", "mods=", "--set", "texture_pack=\(textures)",
        "--set", "dump_textures=false",
        "--set", "hd_hud=\(!check && model == "anime")",
      ] + (check ? ["--no-audio", "--max-frames", "1"] : ["--window"] + options)
    var env = ProcessInfo.processInfo.environment
    env["DREAM_SINGLE_THREAD"] = "1"
    env["DREAM_AUDIO_BACKPRESSURE"] = "1"
    env["VK_DRIVER_FILES"] = Self.home.appendingPathComponent("MoltenVK_icd.json").path
    env["SDL_VULKAN_LIBRARY"] =
      Bundle.main.privateFrameworksURL!.appendingPathComponent("libvulkan.1.dylib").path
    let defaults = UserDefaults.standard
    env["FLOIGAN_MSAA"] = defaults.string(forKey: "aa") ?? "1"
    env["FLOIGAN_AF"] = defaults.string(forKey: "af") ?? "1"
    switch defaults.object(forKey: "scale") as? Int {
    case 0: env["FLOIGAN_RENDER_HEIGHT"] = "2160"
    case 7: env["FLOIGAN_RENDER_HEIGHT"] = "800"
    default: env["FLOIGAN_RENDER_HEIGHT"] = nil
    }
    job.environment = env
    do {
      try Self.files.createDirectory(at: logs, withIntermediateDirectories: true)
      job.currentDirectoryURL = logs.deletingLastPathComponent()
      if !check {
        if !cards.exists && UserDefaults.standard.url(forKey: "saveFile") == nil {
          try Self.files.createDirectory(at: Self.saves, withIntermediateDirectories: true)
          try Cards.create(cards.card)
        }
        try chooseSave(cards.card)
        try cards.backup("Auto")
        try input.save(Self.bindings)
        job.arguments =
          (job.arguments ?? []) + ["--bindings", Self.bindings.path, "--vmu", cards.card.path, "--no-create-vmu", "--set", "auto_select_save=true"]
        if defaults.object(forKey: "showFilePicker") as? Bool ?? true {
          var args = ["--set", "file_picker=true", "--texture-overlay", Self.home.appendingPathComponent("SaveArt").path]
          let files = (try? Self.files.contentsOfDirectory(at: Self.saves,
            includingPropertiesForKeys: [.isSymbolicLinkKey], options: [.skipsHiddenFiles])) ?? []
          for file in files.sorted(by: { $0.lastPathComponent < $1.lastPathComponent })
            where file.pathExtension.lowercased() == "sav" && file.standardizedFileURL != cards.card {
            guard (try? file.resourceValues(forKeys: [.isSymbolicLinkKey]).isSymbolicLink) == false,
              Self.files.isWritableFile(atPath: file.path) else { continue }
            let candidate = Cards(root: Self.saveRoot, working: Self.working, selected: file)
            guard (try? candidate.read(file)) != nil else { continue }
            try candidate.backup("Auto")
            args += ["--save-option", file.path]
          }
          job.arguments = (job.arguments ?? []) + args
        } else {
          job.arguments = (job.arguments ?? []) + ["--set", "file_picker=false"]
        }
        refreshCards()
      }
      let log = logs.appendingPathComponent(check ? "disc.log" : "game.log")
      try Data().write(to: log, options: .atomic)
      let stream = try FileHandle(forWritingTo: log)
      defer { try? stream.close() }
      job.standardOutput = stream
      job.standardError = stream
      job.terminationHandler = { [weak self] task in
        DispatchQueue.main.async {
          guard let self else { return }
          self.process = nil
          self.monitoring?.invalidate()
          self.busy = false
          self.playing = false
          if check {
            let report = (try? String(contentsOf: log, encoding: .utf8)) ?? ""
            self.valid = task.terminationStatus == 0 && report.contains("stop: frame limit")
            if self.valid {
              self.status = "Verified  ·  USA  ·  " + disc.pathExtension.uppercased()
              UserDefaults.standard.set(disc.path, forKey: "disc")
              self.refresh()
            } else {
              self.status = "Check US version and track files"
              self.transcript = report
            }
          } else {
            self.input = Self.loadInput()
            self.refreshCards()
            self.refresh()
            NSApp.activate(ignoringOtherApps: true)
            if task.terminationStatus != 0 {
              self.tab = .logs
              self.errorMessage = "The game closed unexpectedly. Check the latest log for details."
            }
          }
        }
      }
      try job.run()
      process = job
      if check {
        busy = true
      } else {
        playing = true
        refresh()
        monitoring = Timer.scheduledTimer(withTimeInterval: 1, repeats: true) { [weak self] _ in
          if self?.tab == .logs { self?.refresh() }
        }
      }
    } catch {
      if check { status = "Could not check the disc" }
      errorMessage = error.localizedDescription
    }
  }
}
