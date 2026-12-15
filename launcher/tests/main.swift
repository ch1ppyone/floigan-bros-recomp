import Foundation

let dir = URL(fileURLWithPath: "workspace/gfx/tests", isDirectory: true)
let root = dir.appendingPathComponent(UUID().uuidString, isDirectory: true)
let fm = FileManager.default
try fm.createDirectory(at: root, withIntermediateDirectories: true)
let cards = Cards(root: root, working: root)
try Cards.create(cards.card)
var original = try cards.read(cards.card)
original[0] = 1
try original.write(to: cards.card)
let other = Cards(root: root, working: root, selected: root.appendingPathComponent("Other.sav"))
try Cards.create(other.card)
do {
  try Cards.create(other.card)
  fatalError("Existing save was replaced")
} catch CocoaError.fileWriteFileExists {}
try other.backup("Auto")
precondition(cards.list().isEmpty && other.list().count == 1)
try cards.backup("Auto")
try cards.backup("Auto")
precondition(cards.list().count == 1)
let saved = cards.list()[0]
original[0] = 2
try original.write(to: cards.card)
try cards.restore(saved)
let card = try cards.read(cards.card)
precondition(card[0] == 1 && cards.list().count == 2)
let input = root.appendingPathComponent("bindings.txt")
var bindings = InputMap()
bindings.values["keyboard.fps_counter"] = "key:F9"
bindings.values["gamepad.look_up"] = "axis:lefty-"
bindings.values["gamepad.recenter.2"] = "button:misc1"
bindings.values["gamepad.a"] = "axis:rightx-"
bindings.values["keyboard.a.2"] = "key:Space"
bindings.values["keyboard.start"] = ""
try bindings.save(input)
precondition(InputMap(file: input).values == bindings.values)
do {
  try cards.restore(input)
  fatalError()
} catch StorageError.invalidVMU {}
print("VMU and binding tests passed")
let helper = URL(fileURLWithPath: "Floigan Bros.app/Contents/Resources/runtime/cdirip")
let source = dir.appendingPathComponent("fixture.cdi")
let cue = try CDI.prepare(source, helper: helper, cache: root)
let reused = try CDI.prepare(source, helper: helper, cache: root)
precondition(cue.path == reused.path)
let track = try Data(
  contentsOf: cue.deletingLastPathComponent().appendingPathComponent("tdata01.bin"))
precondition(track == Data(repeating: 88, count: 2352 * 320))
print("CDI extraction and cache passed")
