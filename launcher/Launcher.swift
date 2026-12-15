import SwiftUI

extension Color {
  init(_ rgb: Int) {
    self.init(
      red: Double(rgb >> 16) / 255, green: Double((rgb >> 8) & 255) / 255,
      blue: Double(rgb & 255) / 255)
  }
}
private let gold = Color(0xffcf45)
private let secondary = Color(0xa6b8d5)
private let panel = Color(0x162e51)
private let navy = Color(0x0c1e39)

struct ActionStyle: ButtonStyle {
  func makeBody(configuration: Configuration) -> some View {
    configuration.label.brightness(configuration.isPressed ? -0.13 : 0)
      .scaleEffect(configuration.isPressed ? 0.985 : 1)
  }
}

struct Launcher: View {
  @ObservedObject var session: Session
  @AppStorage("scale") var scale = 2
  @AppStorage("monthlyDLC") var monthlyDLC = false
  @AppStorage("showFilePicker") var showFilePicker = true
  @AppStorage("showFPS") var showFPS = false
  @AppStorage("fps") var fps = "auto"
  @AppStorage("full") var full = false
  @AppStorage("volume") var volume = 80.0
  @AppStorage("rumble") var rumble = 100.0

  @AppStorage("hdTextures") var hdTextures = "off"
  @AppStorage("enhancedGraphics") var enhancedGraphics = true
  @AppStorage("globalSmoothing") var globalSmoothing = true
  @AppStorage("recompiledLogo") var recompiledLogo = true
  @AppStorage("orbitCamera") var orbitCamera = true
  @AppStorage("buttonPrompts") var buttonPrompts = "dc"
  @AppStorage("skipIntro") var skipIntro = true
  @AppStorage("hudLayout") var hudLayout = "edges"
  @AppStorage("aspect") var aspect = "4:3"
  @AppStorage("aa") var aa = "1"
  @AppStorage("af") var af = "1"
  @State var padMode = false
  @State var second = false
  var resolutions: [(String, String)] {
    let ratio = ["21:9": 21.0/9, "16:9": 16.0/9, "16:10": 1.6][aspect] ?? 4.0/3
    return [1, 7, 2, 3, 4, 0, 5, 6].map { n in
      let h = n == 0 ? 2160 : n == 7 ? 800 : n * 480
      let w = Int((Double(h) * ratio).rounded())
      return (String(n), (n == 0 && aspect == "16:9" ? "4K  ·  " : "") + "\(w) × \(h)")
    }
  }
  var options: [String] {
    let logo = Session.home.appendingPathComponent("TitleLogo", isDirectory: true)
    let showLogo = recompiledLogo && Session.files.isReadableFile(
      atPath: logo.appendingPathComponent("64x64_vq4444mm_8a88fcb5bc212855.png").path)
    return [
      "--aspect", aspect, "--scale", String(scale == 0 ? 4 : scale == 7 ? 2 : scale), "--set", "fps=\(fps)", "--set",
      "fullscreen=\(full)", "--set", "hud_layout=\(hudLayout)",
      "--set", "orbit_camera=\(orbitCamera)", "--set", "button_prompts=\(buttonPrompts)",
      "--set", "monthly_dlc=\(monthlyDLC)",
      "--set", "skip_intro=\(skipIntro)",
      "--set", "enhanced_graphics=\(enhancedGraphics)",
      "--set", "global_smoothing=\(globalSmoothing)",
      "--set", "recompiled_logo=\(showLogo)",
      "--volume", String(Int(volume)), "--rumble", String(Int(rumble)),
    ] + (showLogo ? ["--texture-overlay", logo.path] : []) + (showFPS ? ["--fps"] : [])
  }
  var body: some View {
    HStack(spacing: 0) {
      VStack(alignment: .leading, spacing: 0) {
        Image(nsImage: NSImage(contentsOf: Session.home.appendingPathComponent("Wordmark.png"))!)
          .resizable().scaledToFit().frame(height: 110).frame(maxWidth: .infinity)
          .padding(.top, 12).accessibilityLabel("Floigan Bros. Episode 1 Recompiled")
        HStack(spacing: 0) {
          ForEach(Tab.allCases, id: \.self) { tab in
            Button {
              session.tab = tab
              if tab == .logs && session.valid { session.refresh() }
            } label: {
              HStack(spacing: 5) {
                Image(systemName: tab.icon)
                Text(tab.rawValue).lineLimit(1).minimumScaleFactor(0.85)
              }.font(.system(size: 13, weight: .bold))
                .foregroundStyle(session.tab == tab ? gold : secondary)
                .frame(maxWidth: .infinity).frame(height: 43).contentShape(Rectangle())
                .overlay(alignment: .bottom) {
                  if session.tab == tab { Capsule().fill(gold).frame(height: 3) }
                }
            }
          }
        }.overlay(alignment: .bottom) { line }
        Group {
          switch session.tab {
          case .game: game
          case .video: video
          case .extras: extras
          case .saves: saves.disabled(session.playing)
          case .controls: controls.disabled(session.playing)
          case .logs: logs
          }
        }
        Spacer(minLength: 10)
        Button {
          if session.valid { session.run(options: options) } else { session.choose() }
        } label: {
          HStack(spacing: 11) {
            Image(
              systemName: session.playing
                ? "gamecontroller.fill" : session.valid ? "play.fill" : "folder.fill")
            Text(
              session.playing
                ? "Game running"
                : session.busy ? "Checking disc…" : session.valid ? "Launch Game" : "Choose Disc")
          }.font(.system(size: 19, weight: .heavy, design: .rounded)).foregroundStyle(navy)
            .frame(maxWidth: .infinity).frame(height: 58)
            .background(
              LinearGradient(
                colors: [Color(0xffdf62), Color(0xffbc28)], startPoint: .top, endPoint: .bottom),
              in: RoundedRectangle(cornerRadius: 13)
            )
            .compositingGroup().shadow(color: Color(0xc87a15), radius: 0, y: 3)
        }.keyboardShortcut(.defaultAction).disabled(session.playing || session.busy)
          .padding(.bottom, 26)
      }.padding(.horizontal, 34).frame(width: 564, height: 700)
        .background(
          LinearGradient(
            colors: [Color(0x153664), Color(0x0d2243), Color(0x091a33)], startPoint: .top,
            endPoint: .bottom))
    }.foregroundStyle(.white).tint(gold).buttonStyle(ActionStyle()).preferredColorScheme(.dark)
      .ignoresSafeArea()
      .alert(
        "Floigan Bros.",
        isPresented: Binding(
          get: { session.errorMessage != nil }, set: { _ in session.errorMessage = nil })
      ) {
        Button("OK") { session.errorMessage = nil }
      } message: {
        Text(session.errorMessage ?? "")
      }
  }

  var line: some View { Rectangle().fill(.white.opacity(0.11)).frame(height: 1) }
  func heading(_ title: String) -> some View {
    Text(title).font(.system(size: 11, weight: .heavy)).tracking(1.7)
      .foregroundStyle(secondary).padding(.top, 21).padding(.bottom, 11)
  }
  func box<Content: View>(@ViewBuilder _ content: () -> Content) -> some View {
    VStack(spacing: 0, content: content).padding(.horizontal, 17)
      .background(panel, in: RoundedRectangle(cornerRadius: 15))
      .overlay(RoundedRectangle(cornerRadius: 15).stroke(.white.opacity(0.1)))
  }
  func row<Content: View>(_ symbol: String, _ label: String, @ViewBuilder _ content: () -> Content)
    -> some View
  {
    HStack(spacing: 11) {
      Image(systemName: symbol).frame(width: 22).foregroundStyle(secondary).font(.system(size: 16))
      Text(label).font(.system(size: 14, weight: .medium))
      Spacer(minLength: 6)
      content()
    }.frame(height: session.tab == .extras ? 37 : session.tab == .video ? 43 : 53)
  }
  func slider(_ value: Binding<Double>) -> some View {
    HStack(spacing: 10) {
      Slider(value: value, in: 0...100).frame(width: 146)
      Text("\(Int(value.wrappedValue))%").monospacedDigit().frame(width: 42, alignment: .trailing)
    }
  }
  func pick(_ title: String, _ entries: [(String, String)], _ selected: Binding<String>)
    -> some View
  {
    Menu {
      ForEach(entries, id: \.0) { entry in
        Button {
          selected.wrappedValue = entry.0
        } label: {
          if selected.wrappedValue == entry.0 {
            Label(entry.1, systemImage: "checkmark")
          } else {
            Text(entry.1)
          }
        }
      }
    } label: {
      HStack {
        Text(entries.first { $0.0 == selected.wrappedValue }?.1 ?? title)
        Spacer()
        Image(systemName: "chevron.down").font(.system(size: 10, weight: .bold)).foregroundStyle(
          secondary)
      }.padding(.horizontal, 11).frame(width: 183, height: 33)
        .background(navy, in: RoundedRectangle(cornerRadius: 7))
    }.menuStyle(.borderlessButton).menuIndicator(.hidden).fixedSize().accessibilityLabel(title)
  }

  var game: some View {
    VStack(alignment: .leading, spacing: 0) {
      heading("GAME DISC")
      box {
        HStack(spacing: 14) {
          ZStack {
            Circle().fill(
              AngularGradient(
                colors: [
                  .white, Color(0x95bbea), Color(0xebe4ff), Color(0x83a6d9), Color(0xffe6bc),
                  .white,
                ], center: .center))
            Circle().stroke(.white.opacity(0.6)).padding(4)
            Circle().fill(panel).frame(width: 13, height: 13).overlay(
              Circle().stroke(.white.opacity(0.6), lineWidth: 3))
          }.frame(width: 44, height: 44)
          VStack(alignment: .leading, spacing: 6) {
            Text(
              session.valid
                ? "Floigan Bros. Episode 1" : session.disc?.lastPathComponent ?? "No image selected"
            )
            .font(.system(size: 15, weight: .bold)).lineLimit(1).truncationMode(.middle)
            HStack(spacing: 5) {
              Image(systemName: session.valid ? "checkmark.circle.fill" : "opticaldisc")
              Text(session.status).lineLimit(1).minimumScaleFactor(0.8)
            }.font(.system(size: 12, weight: .medium)).foregroundStyle(
              session.valid ? Color(0x68e4b7) : secondary)
          }.help(session.disc?.path ?? "GDI, CHD, CUE or CDI")
          Spacer(minLength: 0)
          Button(action: session.choose) {
            Label("Browse", systemImage: "folder").font(.system(size: 13, weight: .semibold))
              .padding(.horizontal, 12).frame(height: 34)
              .background(Color(0x28466d), in: RoundedRectangle(cornerRadius: 8))
          }.disabled(session.playing || session.busy)
        }.frame(height: 82)
      }
      heading("DISPLAY & AUDIO")
      box {
        row("display", "Resolution") {
          pick(
            "Resolution", resolutions,
            Binding(get: { String(scale) }, set: { scale = Int($0) ?? 2 }))
        }
        line
        row("square.stack.3d.up", "Frame interpolation") {
          pick("Interpolation", [("60", "Off"), ("auto", "Automatic"), ("120", "On")], $fps)
        }
        line
        row("arrow.up.left.and.arrow.down.right", "Fullscreen") {
          Toggle("Fullscreen", isOn: $full).labelsHidden().toggleStyle(.switch).controlSize(.small)
        }
        line
        row(volume == 0 ? "speaker.slash" : "speaker.wave.2", "Master volume") { slider($volume) }
      }
      HStack {
        Text("Settings apply on launch.").foregroundStyle(secondary)
        Spacer()
        Button("Reset defaults") {
          preset(2, "4:3", "1", "1")
          hdTextures = "off"
          enhancedGraphics = true
          globalSmoothing = true
          recompiledLogo = true
          orbitCamera = true
          buttonPrompts = "dc"
          skipIntro = true
          monthlyDLC = false
          hudLayout = "edges"
          showFPS = false
          fps = "auto"
          full = false
          volume = 80
        }
        .foregroundStyle(Color(0x9fcaff))
      }.font(.system(size: 12, weight: .medium)).padding(.top, 15)
    }
  }

  func preset(_ n: Int, _ ratio: String, _ samples: String, _ filtering: String) {
    scale = n
    aspect = ratio
    aa = samples
    af = filtering
  }
  var video: some View {
    VStack(alignment: .leading, spacing: 0) {
      heading("QUICK PRESETS")
      HStack(spacing: 8) {
        ForEach(["Original", "Deck", "Balanced", "Quality", "4K Ultra"], id: \.self) { name in
          Button {
            switch name {
            case "Original": preset(1, "4:3", "1", "1")
            case "Deck": preset(7, "16:10", "1", "4")
            case "Balanced": preset(2, "16:9", "2", "4")
            case "Quality": preset(3, "16:9", "4", "8")
            default: preset(0, "16:9", "4", "16")
            }
          } label: {
            Text(name).font(.system(size: 13, weight: .bold)).frame(maxWidth: .infinity).frame(
              height: 38
            ).background(Color(0x28466d), in: RoundedRectangle(cornerRadius: 9))
          }
        }
      }
      heading("RENDERING")
      box {
        row("rectangle.expand.vertical", "Aspect ratio") {
          pick("Aspect ratio", ["4:3", "16:10", "16:9", "21:9"].map { ($0, $0) }, $aspect)
        }
        line
        row("display", "Resolution") {
          pick(
            "Resolution", resolutions,
            Binding(get: { String(scale) }, set: { scale = Int($0) ?? 2 }))
        }
        line
        row("rectangle.inset.filled", "HUD Placement") {
          pick("HUD Placement", [("center", "Original"), ("edges", "Widescreen")], $hudLayout)
        }
        line
        row("speedometer", "FPS counter") {
          Text(session.shortcut("fps_counter")).foregroundStyle(secondary).font(.system(size: 12))
          Toggle("FPS counter", isOn: $showFPS).labelsHidden().toggleStyle(.switch).controlSize(.small)
        }
        line
        row("triangle", "MSAA") { pick("MSAA", [("1", "Off"), ("2", "2×"), ("4", "4×")], $aa) }
        line
        row("square.stack.3d.down.right", "Anisotropic filtering") {
          pick(
            "Filtering", [("1", "Off"), ("2", "2×"), ("4", "4×"), ("8", "8×"), ("16", "16×")], $af)
        }
      }
      Text("Deck uses 1280 × 800. Widescreen menus stay centered.")
        .foregroundStyle(secondary).fixedSize(horizontal: false, vertical: true).padding(.top, 16)
    }
  }

  var extras: some View {
    VStack(alignment: .leading, spacing: 0) {
      heading("GAMEPLAY")
      box {
        row("photo.stack", "HD textures · 4×") {
          pick("Texture pack", Session.textureChoices, $hdTextures)
        }
        line
        row("sun.max", "Enhanced graphics") {
          Text(session.shortcut("graphics")).font(.system(size: 12, weight: .medium)).foregroundStyle(secondary)
          Toggle("Enhanced graphics", isOn: $enhancedGraphics).labelsHidden()
            .toggleStyle(.switch).controlSize(.small)
        }.help("Toggle scene lighting, shadows, ambient occlusion, animated grass and water.")
        line
        row("cube", "Global smoothing") {
          Text(session.shortcut("smoothing")).font(.system(size: 12, weight: .medium)).foregroundStyle(secondary)
          Toggle("Global smoothing", isOn: $globalSmoothing).labelsHidden()
            .toggleStyle(.switch).controlSize(.small)
        }.help("Smooth curved 3D surfaces. Change the shortcut in Controls.")
        line
        row("rectangle.on.rectangle", "Recompiled logo") {
          Toggle("Recompiled logo", isOn: $recompiledLogo).labelsHidden()
            .toggleStyle(.switch).controlSize(.small)
        }.help("Show the Recompiled logo on the title screen and main menu.")
        line
        row("camera", "Free camera") {
          Toggle("Free camera", isOn: $orbitCamera).labelsHidden()
            .toggleStyle(.switch).controlSize(.small)
        }
        line
        row("gamecontroller", "Gamepad icons") {
          pick(
            "Gamepad icons", [("dc", "Dreamcast"), ("xbox", "Xbox"), ("ps", "PlayStation")],
            $buttonPrompts)
        }
        line
        row("forward.end", "Skip intro logos") {
          Toggle("Skip intro logos", isOn: $skipIntro).labelsHidden()
            .toggleStyle(.switch).controlSize(.small)
        }
      }
      heading("CAMERA CONTROLS")
      box {
        row("move.3d", "Orbit and tilt") { Text("Remap in Controls").foregroundStyle(gold) }
        line
        row("scope", "Recenter") { Text(session.shortcut("recenter")).foregroundStyle(gold) }
      }
      HStack {
        Text("Changes apply on the next launch.").foregroundStyle(secondary)
        Spacer()
        let preview = Session.hd.appendingPathComponent("compare.html")
        if Session.files.fileExists(atPath: preview.path) {
          Button("Compare textures") { NSWorkspace.shared.open(preview) }.foregroundStyle(gold)
        }
      }.font(.system(size: 12, weight: .medium)).padding(.top, 14)
    }
  }

  var saves: some View {
    VStack(alignment: .leading, spacing: 0) {
      heading("ACTIVE SAVE")
      box {
        row("doc.fill", session.saveName) {
          Button("Choose…") { session.selectSave(create: false) }.foregroundStyle(gold)
          Button("New…") { session.selectSave(create: true) }.foregroundStyle(gold)
        }.lineLimit(1).truncationMode(.middle).help(session.cards.card.path)
        line
        HStack(spacing: 16) {
          Button("Show in Finder") {
            NSWorkspace.shared.activateFileViewerSelecting([session.cards.card])
          }.disabled(!session.hasCard)
          if Session.legacy.exists && session.cards.card != Session.legacy.card {
            Button("Original save") { session.manage { try session.chooseSave(Session.legacy.card) } }
          }
          Spacer()
          Button("Back up now") { session.manage { try session.cards.backup("Manual") } }
            .disabled(!session.hasCard)
        }.foregroundStyle(gold).frame(height: 44)
      }
      heading("BACKUPS")
      ScrollView {
        if session.backups.isEmpty {
          Text("No backups yet").foregroundStyle(secondary).padding(.top, 55)
        }
        ForEach(session.backups, id: \.self) { file in
          HStack {
            Text(String(file.deletingPathExtension().lastPathComponent.dropLast(7)))
              .monospacedDigit()
            Spacer()
            Button("Restore") { session.restoreCard(file) }.foregroundStyle(gold)
            Button {
              NSWorkspace.shared.activateFileViewerSelecting([file])
            } label: {
              Image(systemName: "folder")
            }
          }.padding(.horizontal, 15).frame(height: 40)
          line
        }
      }.frame(maxWidth: .infinity).frame(height: 112).background(
        panel, in: RoundedRectangle(cornerRadius: 12))
      HStack {
        Toggle("Unlock all 12 months of DLC", isOn: $monthlyDLC)
          .toggleStyle(.switch).controlSize(.small)
        Spacer()
        Text("No files required").foregroundStyle(secondary)
      }.padding(.top, 14)
        .help("Applies to every save on launch. Turn off to use the months stored in the save.")
      HStack {
        Toggle("Choose a save file at startup", isOn: $showFilePicker)
          .toggleStyle(.switch).controlSize(.small)
        Spacer()
        Button("Import DLC…") { session.importMonthlyDLC() }
          .foregroundStyle(gold).disabled(!session.hasCard)
          .help("Create a copy with all 12 monthly downloads")
      }.padding(.top, 12)
    }.font(.system(size: 13))
  }

  func bindingMenu(_ i: Int) -> some View {
    let key = (padMode ? "gamepad." : "keyboard.") + InputMap.actions[i] + (second ? ".2" : "")
    let value = session.input.values[key] ?? ""
    func set(_ newValue: String) {
      session.input.values[key] = newValue
      session.saveInput()
    }
    return Menu {
      Button("Unbound") { set("") }
      if padMode {
        ForEach(InputMap.buttons, id: \.self) { button in
          Button(button.uppercased()) { set("button:" + button) }
        }
        Divider()
        ForEach(InputMap.axes, id: \.self) { axis in
          Button(axis.uppercased()) { set("axis:" + axis) }
        }
      } else {
        ForEach(InputMap.keys, id: \.self) { code in Button(code) { set("key:" + code) } }
      }
    } label: {
      HStack {
        Text(
          value.isEmpty ? "Unbound" : String(value.split(separator: ":").last ?? "").uppercased())
        Spacer()
        Image(systemName: "chevron.down").font(.system(size: 10))
      }.padding(.horizontal, 9).lineLimit(1).minimumScaleFactor(0.75).frame(width: 121, height: 28).background(
        navy, in: RoundedRectangle(cornerRadius: 6))
    }.menuStyle(.borderlessButton).menuIndicator(.hidden).fixedSize()
  }
  var controls: some View {
    VStack(alignment: .leading, spacing: 0) {
      HStack {
        Image(systemName: "gamecontroller")
        Text(session.controllers).lineLimit(1)
        Spacer()
        Button("Reset controls") {
          session.input = InputMap()
          session.saveInput()
        }.foregroundStyle(gold)
      }.frame(height: 37).foregroundStyle(secondary)
      HStack {
        Picker("Device", selection: $padMode) {
          Text("Keyboard").tag(false)
          Text("Gamepad").tag(true)
        }
        Picker("Slot", selection: $second) {
          Text("Primary").tag(false)
          Text("Alternate").tag(true)
        }
      }.labelsHidden().pickerStyle(.segmented).padding(.bottom, 10)
      LazyVGrid(columns: [GridItem(.flexible()), GridItem(.flexible())], spacing: 3) {
        ForEach(InputMap.actions.indices, id: \.self) { i in
          HStack {
            Text(InputMap.labels[i])
            Spacer()
            bindingMenu(i)
          }.padding(.horizontal, 10)
        }
      }.padding(.vertical, 7).background(panel, in: RoundedRectangle(cornerRadius: 13))
      HStack {
        Text("Rumble")
        slider($rumble)
        Spacer()
        Text("Dead zone")
        Picker(
          "",
          selection: Binding(
            get: { session.input.deadzone },
            set: {
              session.input.deadzone = $0
              session.saveInput()
            })
        ) {
          ForEach(Array(stride(from: 0, through: 90, by: 5)), id: \.self) { n in
            Text("\(n)%").tag(n)
          }
        }.labelsHidden().frame(width: 76)
      }.padding(.top, 11)
    }.font(.system(size: 12, weight: .medium))
  }
  var logs: some View {
    VStack(alignment: .leading, spacing: 0) {
      heading("LATEST SESSION")
      ScrollView {
        Text(session.transcript.isEmpty ? "No session logged yet." : session.transcript)
          .font(.system(size: 12, design: .monospaced)).textSelection(.enabled).frame(
            maxWidth: .infinity, alignment: .leading
          ).padding(14)
      }.frame(height: 340).background(navy, in: RoundedRectangle(cornerRadius: 12))
      Button {
        NSWorkspace.shared.open(session.logs)
      } label: {
        Label("Open Logs Folder", systemImage: "folder").foregroundStyle(gold)
      }.padding(.top, 17)
    }
  }
}
