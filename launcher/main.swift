import AppKit
import SwiftUI

final class Delegate: NSObject, NSApplicationDelegate {
  var window: NSWindow!
  let session = Session()
  func applicationDidFinishLaunching(_ notification: Notification) {
    let preview = ProcessInfo.processInfo.environment["FLOIGAN_PREVIEW"]
    let menu = NSMenu()
    let apple = menu.addItem(withTitle: "Floigan Bros.", action: nil, keyEquivalent: "")
    let appMenu = NSMenu()
    apple.submenu = appMenu
    appMenu.addItem(
      withTitle: "Hide Floigan Bros.", action: #selector(NSApplication.hide(_:)), keyEquivalent: "h"
    )
    appMenu.addItem(
      withTitle: "Quit Floigan Bros.", action: #selector(NSApplication.terminate(_:)),
      keyEquivalent: "q")
    NSApp.mainMenu = menu
    let view = NSHostingView(rootView: Launcher(session: session))
    window = NSWindow(
      contentRect: NSRect(x: 0, y: 0, width: 564, height: 700),
      styleMask: [.titled, .closable, .miniaturizable, .fullSizeContentView], backing: .buffered,
      defer: false)
    window.title = "Floigan Bros. Episode 1 — Recompiled"
    window.titlebarAppearsTransparent = true
    window.titleVisibility = .hidden
    window.isMovableByWindowBackground = true
    window.isReleasedWhenClosed = false
    window.contentView = view
    window.center()
    session.restore()
    if let preview {
      var tabs = Tab.allCases
      Timer.scheduledTimer(withTimeInterval: 0.45, repeats: true) { timer in
        if self.session.busy { return }
        view.layoutSubtreeIfNeeded()
        let rect = view.bounds
        let bitmap = view.bitmapImageRepForCachingDisplay(in: rect)!
        view.cacheDisplay(in: rect, to: bitmap)
        let file = URL(fileURLWithPath: preview).appendingPathComponent(
          self.session.tab.rawValue + ".png")
        try! bitmap.representation(using: .png, properties: [:])!.write(to: file)
        tabs.removeFirst()
        if let tab = tabs.first {
          self.session.tab = tab
        } else {
          timer.invalidate()
          exit(self.session.valid ? 0 : 1)
        }
      }
    } else {
      window.makeKeyAndOrderFront(nil)
      NSApp.activate(ignoringOtherApps: true)
    }
  }
  func applicationShouldTerminateAfterLastWindowClosed(_ sender: NSApplication) -> Bool { true }
}
let app = NSApplication.shared
let delegate = Delegate()
app.delegate = delegate
app.setActivationPolicy(.regular)
app.run()
