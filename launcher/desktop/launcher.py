"""Shared Floigan Bros. desktop launcher."""

import json
import os
import subprocess
import sys
import traceback
from pathlib import Path

import runtime as rt
import hd

if rt.WIN:
    qt = rt.HERE / "PyQt6/Qt6"
    if qt.exists():
        dll_dir = os.add_dll_directory(str(qt / "bin"))
        os.environ["QT_PLUGIN_PATH"] = str(qt / "plugins")

from PyQt6.QtCore import QLockFile, QSize, Qt, QThread, QTimer, QUrl, pyqtSignal
from PyQt6.QtGui import QColor, QDesktopServices, QIcon, QPainter, QPen, QPixmap
from PyQt6.QtWidgets import (
    QApplication,
    QComboBox,
    QFileDialog,
    QFrame,
    QHBoxLayout,
    QLabel,
    QMessageBox,
    QPlainTextEdit,
    QPushButton,
    QScrollArea,
    QSlider,
    QStackedWidget,
    QVBoxLayout,
    QWidget,
)

CSS = """
QWidget {color:#f3f6ff; font-size:14px; font-weight:500; background:transparent;}
#window {background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #153664,stop:.55 #0d2243,stop:1 #091a33);}
#panel {background:#162e51; border-radius:15px; border:1px solid #30496c;}
#heading {color:#afc3df; font-size:11px; font-weight:800; letter-spacing:1.6px;}
#hint {color:#acc1de; font-size:12px;}
#verified {color:#54deb8;font-size:12px;font-weight:600;}
#rule {background:#30496c;}
QPushButton {border:none;background:#28466e;padding:7px 11px;border-radius:8px;font-size:13px;font-weight:600;}
QPushButton:hover {background:#345986;}
QPushButton:pressed {background:#102647;}
QPushButton:focus,QComboBox:focus {border:1px solid #ffcf45;}
QPushButton:disabled {color:#869dbe;}
QPushButton#profile:checked {background:#ffcf45;color:#0c1e39;}
QComboBox:disabled {color:#879ab3;}
QPushButton#tab {background:transparent;color:#aec1de;border-radius:0;padding:0;border-bottom:3px solid #2a4669;}
QPushButton#tab:focus {border:0;border-bottom:3px solid #7b95b6;}
QPushButton#tab:checked {color:#ffcf45;border-bottom-color:#ffcf45;}
QPushButton#tab:hover {color:white;}
QPushButton#launch {background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #ffe77a,stop:1 #ffbd24);color:#0c1e39;font-size:19px;font-weight:800;border-radius:13px;border-bottom:3px solid #c87a15;}
QPushButton#launch:hover {background:#ffdf72;}
QPushButton#launch:pressed {background:#efac23;}
QPushButton#launch:disabled {background:#506789;color:#c3d3ec;border:none;}
QComboBox {color:#ffcf45; padding:4px 8px; border:1px solid transparent; font-weight:600;}
QComboBox:hover {background:#28466e;border-radius:6px;}
QComboBox::drop-down {width:18px;border:none;}
QComboBox QAbstractItemView {background:#152e50; selection-background-color:#335680;color:white;padding:5px;}
QSlider::groove:horizontal {height:5px;background:#546782;border-radius:2px;}
QSlider::sub-page:horizontal {background:#ffcf45;border-radius:2px;}
QSlider::handle:horizontal {width:17px;background:white;margin:-6px 0;border-radius:8px;}
QScrollArea,QPlainTextEdit {border:none;}
QPlainTextEdit {background:#081a30; padding:12px; font-size:12px; border-radius:12px;}
QScrollBar:vertical {width:7px;background:transparent;}
QScrollBar::handle:vertical {background:#456084; border-radius:3px; min-height:25px;}
QScrollBar::add-line:vertical,QScrollBar::sub-line:vertical {height:0;}
QMessageBox {background:#132c50;}
"""
CONFIG = rt.DATA / "desktop.json"
TABS = {"Game": 0, "Video": 1, "Graphics": 6, "Extras": 2, "Saves": 3, "Controls": 4, "Logs": 5}
TAB_NAMES = tuple(TABS)
PRESETS = {
    "Original": (1, "4:3", 1, 1),
    "Deck": (7, "16:10", 1, 4),
    "Balanced": (2, "16:9", 2, 4),
    "Quality": (3, "16:9", 4, 8),
    "4K Ultra": (0, "16:9", 4, 16),
}


def icon(i, active):
    pix = QPixmap(40, 40)
    pix.fill(Qt.GlobalColor.transparent)
    p = QPainter(pix)
    p.setRenderHint(QPainter.RenderHint.Antialiasing)
    p.setPen(QPen(QColor("#ffcf45" if active else "#aec1de"), 3))
    if i == 0:
        p.drawRoundedRect(2, 9, 36, 23, 10, 10)
        p.drawLine(8, 20, 16, 20)
        p.drawLine(12, 16, 12, 24)
        p.drawEllipse(24, 20, 2, 2)
        p.drawEllipse(29, 15, 2, 2)
    if i == 1:
        p.drawRoundedRect(3, 5, 34, 23, 3, 3)
        p.drawLine(20, 28, 20, 34)
        p.drawLine(12, 34, 28, 34)
    if i == 2:
        for x, y in [(15, 9), (28, 20), (11, 31)]:
            p.drawLine(3, y, x - 4, y)
            p.drawLine(x + 4, y, 37, y)
            p.drawEllipse(x - 4, y - 4, 8, 8)
    if i == 3:
        p.drawRoundedRect(4, 7, 32, 25, 5, 5)
        p.drawLine(4, 21, 36, 21)
        p.drawLine(25, 26, 30, 26)
    if i == 4:
        p.drawRoundedRect(2, 8, 36, 24, 3, 3)
        for y in [14, 20]:
            for x in range(8, 34, 6):
                p.drawPoint(x, y)
        p.drawLine(12, 26, 28, 26)
    if i == 5:
        p.drawRoundedRect(3, 6, 34, 28, 3, 3)
        p.drawLine(9, 14, 15, 20)
        p.drawLine(15, 20, 9, 26)
        p.drawLine(20, 26, 29, 26)
    if i == 7:
        for y in (11, 21, 31):
            for x in (4, 20):
                p.drawLine(x, y, x + 8, y - 5)
                p.drawLine(x + 8, y - 5, x + 16, y)
    if i == 8:
        for x, y in ((4, 13), (12, 4), (28, 8), (36, 16)):
            p.drawLine(20, 33, x, y)
        p.drawLine(6, 34, 34, 34)
    if i == 9:
        for x, y in [(20, 4), (4, 12), (20, 20), (36, 12)]:
            p.drawLine(x, y, x, y + 16)
        for y in (4, 20):
            for x in (4, 36):
                p.drawLine(20, y, x, y + 8)
                p.drawLine(x, y + 8, 20, y + 16)
    if i == 6:
        p.drawEllipse(12, 12, 16, 16)
        for dx, dy in [(1,0), (0,1), (-1,0), (0,-1), (1,1), (-1,1), (1,-1), (-1,-1)]:
            k = 9 if dx and dy else 13
            p.drawLine(20+k*dx, 20+k*dy, 20+(k+4)*dx, 20+(k+4)*dy)
    p.end()
    return QIcon(pix)


class Switch(QPushButton):
    def __init__(self, value, callback):
        super().__init__()
        self.setCheckable(True)
        self.setChecked(value)
        self.setFixedSize(38, 23)
        self.toggled.connect(callback)

    def paintEvent(self, event):
        p = QPainter(self)
        p.setRenderHint(QPainter.RenderHint.Antialiasing)
        p.setPen(QColor("#fff2b0") if self.hasFocus() else Qt.PenStyle.NoPen)
        p.setBrush(QColor("#ffcf45" if self.isChecked() else "#526888"))
        p.drawRoundedRect(1, 1, 36, 21, 10, 10)
        p.setBrush(QColor("white"))
        p.drawEllipse(18 if self.isChecked() else 3, 3, 17, 17)


def layout(parent=None, horizontal=False, space=0, margin=0):
    box = (QHBoxLayout if horizontal else QVBoxLayout)(parent)
    box.setContentsMargins(margin, 0, margin, 0)
    box.setSpacing(space)
    return box


def label(text, name=""):
    w = QLabel(text)
    w.setTextFormat(Qt.TextFormat.PlainText)
    w.setObjectName(name)
    return w


def button(text, fn):
    w = QPushButton(text)
    w.clicked.connect(lambda: fn())
    w.setCursor(Qt.CursorShape.PointingHandCursor)
    return w


class Choice(QComboBox):
    def paintEvent(self, event):
        super().paintEvent(event)
        p = QPainter(self)
        p.setRenderHint(QPainter.RenderHint.Antialiasing)
        p.setPen(QPen(QColor("#ffcf45"), 1.6))
        x, y = self.width() - 11, self.height() // 2
        p.drawLine(x - 4, y - 2, x, y + 2)
        p.drawLine(x, y + 2, x + 4, y - 2)


def disc_image():
    image = QPixmap(86, 86)
    image.fill(Qt.GlobalColor.transparent)
    p = QPainter(image)
    p.setRenderHint(QPainter.RenderHint.Antialiasing)
    from PyQt6.QtGui import QConicalGradient

    brush = QConicalGradient(43, 43, 30)
    for i, c in enumerate(
        ["#aabbd9", "#fffdf8", "#a7d6fe", "#eeedff", "#8194b8", "#d0f2ff", "#aabbd9"]
    ):
        brush.setColorAt(i / 6, QColor(c))
    p.setPen(Qt.PenStyle.NoPen)
    p.setBrush(brush)
    p.drawEllipse(2, 2, 82, 82)
    p.setBrush(QColor("#466082"))
    p.drawEllipse(31, 31, 24, 24)
    p.setBrush(QColor("#152c50"))
    p.drawEllipse(36, 36, 14, 14)
    p.end()
    image.setDevicePixelRatio(2)
    return image


def select(options, value, fn):
    w = Choice()
    for k, v in options.items():
        w.addItem(v, k)
    w.setCurrentIndex(max(0, w.findData(value)))
    w.currentIndexChanged.connect(lambda _: fn(w.currentData()))
    return w


class Job(QThread):
    result = pyqtSignal(str, str)

    def __init__(self, cfg, disc, verify):
        super().__init__()
        self.cfg, self.disc, self.verify = cfg.copy(), disc, verify

    def run(self):
        try:
            path = rt.prepare(self.disc) if self.verify else self.disc
            args, env = rt.command(self.cfg, path, self.verify)
            log = rt.DATA / ("disc.log" if self.verify else "game.log")
            with log.open("wb") as stream:
                code = subprocess.call(
                    args,
                    cwd=rt.DATA,
                    env=env,
                    stdout=stream,
                    stderr=subprocess.STDOUT,
                    creationflags=subprocess.CREATE_NO_WINDOW if rt.WIN else 0,
                )
            if self.verify and (code or b"stop: frame limit" not in log.read_bytes()):
                raise ValueError(
                    "Check the US disc revision and track files. See Logs for details."
                )
            if code:
                raise ValueError(
                    f"The game exited with code {code}. See Logs for details."
                )
            self.result.emit(str(path), "")
        except Exception as exc:
            self.result.emit("", str(exc))


class TextureInstall(QThread):
    progress = pyqtSignal(int)
    error = ""
    installed = False

    def __init__(self, parent, source):
        super().__init__(parent)
        self.source = source

    def run(self):
        try:
            self.installed = hd.install(rt.DATA / "HD", self.progress.emit, self.isInterruptionRequested, self.source)
        except Exception as exc:
            self.error = str(exc)


class Window(QWidget):
    def __init__(self):
        super().__init__()
        self.setObjectName("window")
        self.setStyleSheet(CSS)
        self.setWindowTitle("Floigan Bros. Episode 1 — Recompiled")
        if not rt.MAC:
            self.setWindowIcon(QIcon(str(rt.RES / "icon.png")))
        self.resize(
            640,
            min(700, QApplication.primaryScreen().availableGeometry().height() - 50),
        )
        self.setMinimumSize(620, 490)
        self.cfg = rt.DEFAULTS.copy()
        if CONFIG.exists():
            try:
                for k, v in json.loads(CONFIG.read_text(encoding="utf-8")).items():
                    if k in self.cfg and type(v) == type(self.cfg[k]):
                        self.cfg[k] = v
            except (OSError, ValueError, AttributeError):
                pass
        for k in ("dynamic_shadows", "ssao"):
            if self.cfg[k] not in ("off", "low", "high"):
                self.cfg[k] = "high"
        if any(self.cfg[k] != v for k, v in rt.EFFECTS.items()):
            self.cfg["custom_graphics"] = True
        self.job = self.disc = self.download = None
        self.log = rt.DATA / "game.log"
        outer = layout(self, margin=32)
        outer.setContentsMargins(32, 10, 32, 23)
        logo = label("")
        logo.setAlignment(Qt.AlignmentFlag.AlignCenter)
        pix = QPixmap(str(rt.RES / ("Wordmark.png" if rt.MAC else "logo.png")))
        pix = pix.scaledToWidth(544, Qt.TransformationMode.SmoothTransformation)
        pix.setDevicePixelRatio(2)
        logo.setPixmap(pix)
        outer.addWidget(logo)
        bar = layout(horizontal=True)
        self.tabs = []
        for i, name in enumerate(TABS):
            b = button(name, lambda i=i: self.tab(i))
            b.setObjectName("tab")
            b.setCheckable(True)
            b.setFixedHeight(45)
            b.setIconSize(QSize(17, 17))
            self.tabs.append(b)
            bar.addWidget(b, 13 if name in ("Graphics", "Controls") else 10)
        outer.addLayout(bar)
        self.stack = QStackedWidget()
        outer.addWidget(self.stack, 1)
        for name in TABS:
            scroll = QScrollArea()
            scroll.setWidgetResizable(True)
            page = QWidget()
            self.body = layout(page)
            getattr(self, "page_" + name.lower())()
            if name != "Logs":
                self.body.addStretch()
            scroll.setWidget(page)
            self.stack.addWidget(scroll)
        self.launch = button("Choose Disc", self.start)
        self.launch.setObjectName("launch")
        self.launch.setFixedHeight(58)
        outer.addSpacing(12)
        outer.addWidget(self.launch)
        self.tab(0)
        self.timer = QTimer(self)
        self.timer.timeout.connect(self.logs)
        self.timer.start(1200)
        if self.cfg["disc"] and Path(self.cfg["disc"]).is_file():
            self.run(Path(self.cfg["disc"]), True)

    def tab(self, n):
        for i, b in enumerate(self.tabs):
            b.setChecked(i == n)
            b.setIcon(icon(TABS[TAB_NAMES[i]], i == n))
        self.stack.setCurrentIndex(n)
        self.logs()

    def heading(self, text):
        self.body.addSpacing(19)
        self.body.addWidget(label(text, "heading"))
        self.body.addSpacing(10)

    def panel(self, height=43):
        w = QFrame()
        w.setObjectName("panel")
        self.group = layout(w, margin=16)
        self.height = height
        self.body.addWidget(w)

    def row(self, text, *widgets):
        if self.group.count():
            line = QFrame()
            line.setObjectName("rule")
            line.setFixedHeight(1)
            self.group.addWidget(line)
        box = QWidget()
        box.setFixedHeight(self.height)
        row = layout(box, True, 9)
        if text:
            glyph = {
                "Resolution": 1,
                "Frame interpolation": 2,
                "Fullscreen": 1,
                "Master volume": 2,
                "Free camera": 0,
                "Gamepad icons": 0,
                "HUD Placement": 1,
                "Aspect ratio": 1,
                "FPS counter": 2,
                "MSAA": 2,
                "Anisotropic filtering": 2,
                "HD textures · 4×": 3,
                "Dynamic shadows": 6,
                "Ambient occlusion (SSAO)": 2,
                "Enhanced lighting": 6,
                "Model smoothing": 9,
                "Animated grass": 8,
                "Enhanced water": 7,
                "Recompiled logo": 1,
                "Skip intro logos": 5,
            }.get(text)
            if glyph is not None:
                marker = label("")
                marker.setPixmap(icon(glyph, False).pixmap(18, 18))
                row.addWidget(marker)
            row.addWidget(label(text), 1)
        for w in widgets:
            w.setAccessibleName(text or w.accessibleName())
            row.addWidget(w)
        self.group.addWidget(box)

    def show_graphics_key(self):
        binding = self.cfg["keyboard.graphics"] or self.cfg["keyboard.graphics.2"]
        key = binding.removeprefix("key:")
        self.graphics_key.setText(
            f"{key}  ·  Switch between Original and your settings in game."
            if key else "Assign a Graphics shortcut in Controls."
        )

    def update_value(self, key, value):
        self.cfg[key] = value
        if key in rt.EFFECTS:
            self.cfg["custom_graphics"] = True
            self.sync_profile()
        if key.startswith("keyboard.graphics") and hasattr(self, "graphics_key"):
            self.show_graphics_key()
        rt.atomic(CONFIG, json.dumps(self.cfg, indent=2).encode())

    def toggle(self, key):
        w = Switch(self.cfg[key], lambda x: self.update_value(key, x))
        self.widgets[key] = w
        return w

    def choice(self, key, values):
        w = select(values, self.cfg[key], lambda x: self.update_value(key, x))
        self.widgets[key] = w
        return w

    def slider(self, key, maximum=100):
        w = QSlider(Qt.Orientation.Horizontal)
        w.setRange(0, maximum)
        w.setFixedWidth(150)
        w.setValue(self.cfg[key])
        readout = label(str(w.value()) + "%")
        readout.setFixedWidth(43)
        w.valueChanged.connect(
            lambda x: (readout.setText(str(x) + "%"), self.update_value(key, x))
        )
        self.widgets[key] = w
        return w, readout

    def resolution(self):
        w = self.choice("scale", {})
        self.scales.append(w)
        self.sync_res()
        return w

    def sync_res(self):
        a, b = map(int, self.cfg["aspect"].split(":"))
        for w in self.scales:
            w.blockSignals(True)
            w.clear()
            for n in [1, 7, 2, 3, 4, 0, 5, 6]:
                h = {0: 2160, 7: 800}.get(n, n * 480)
                w.addItem(f"{round(h * a / b)} × {h}", n)
            w.setCurrentIndex(w.findData(self.cfg["scale"]))
            w.blockSignals(False)

    def page_game(self):
        self.widgets = {}
        self.scales = []
        self.heading("GAME DISC")
        self.panel(76)
        info = QWidget()
        v = layout(info, space=3)
        v.addWidget(label("Floigan Bros. Episode 1"))
        self.status = label("Choose a US disc image", "hint")
        v.addWidget(self.status)
        self.browse = button("Browse", self.choose)
        disc = label("")
        disc.setPixmap(disc_image())
        self.browse.setFixedWidth(92)
        info.setFixedHeight(46)
        disc.setFixedWidth(44)
        self.row("", disc, info, self.browse)
        self.heading("DISPLAY & AUDIO")
        self.panel(52)
        self.row("Resolution", self.resolution())
        self.row(
            "Frame interpolation",
            self.choice("fps", {"60": "Off", "auto": "Automatic", "120": "On"}),
        )
        self.row("Fullscreen", self.toggle("fullscreen"))
        self.row("Master volume", *self.slider("volume"))
        self.body.addSpacing(12)
        bar = layout(horizontal=True)
        bar.addWidget(label("Settings apply on launch.", "hint"), 1)
        bar.addWidget(button("Reset defaults", self.reset))
        self.body.addLayout(bar)

    def reset(self):
        self.cfg["textures"] = "off"
        self.apply_profile("Enhanced")
        self.update_value("saved_effects", {})
        for key, w in self.widgets.items():
            value = rt.DEFAULTS[key]
            if isinstance(w, QComboBox):
                w.setCurrentIndex(w.findData(value))
            elif isinstance(w, QSlider):
                w.setValue(value)
            else:
                w.setChecked(value)

    def preset(self, name):
        if name == "Deck" and sys.platform.startswith("linux"):
            self.widgets["fullscreen"].setChecked(True)
        for k, v in zip(("scale", "aspect", "aa", "af"), PRESETS[name]):
            w = self.widgets[k]
            w.setCurrentIndex(w.findData(v))

    def page_video(self):
        self.heading("QUICK PRESETS")
        bar = layout(horizontal=True, space=6)
        for name in PRESETS:
            bar.addWidget(button(name, lambda name=name: self.preset(name)), 1)
        self.body.addLayout(bar)
        self.heading("RENDERING")
        self.panel()
        aspect = self.choice("aspect", {x: x for x in ["4:3", "16:10", "16:9", "21:9"]})
        aspect.currentIndexChanged.connect(self.sync_res)
        self.row("Aspect ratio", aspect)
        self.row("Resolution", self.resolution())
        for w in self.scales:
            w.currentIndexChanged.connect(self.sync_res)
        self.row(
            "HUD Placement",
            self.choice("hud_layout", {"center": "Original", "edges": "Widescreen"}),
        )
        self.row("FPS counter", self.toggle("counter"))
        self.row("MSAA", self.choice("aa", {1: "Off", 2: "2×", 4: "4×"}))
        self.row(
            "Anisotropic filtering",
            self.choice("af", {1: "Off", 2: "2×", 4: "4×", 8: "8×", 16: "16×"}),
        )
        self.body.addSpacing(14)
        self.body.addWidget(
            label("Deck uses 1280 × 800. Widescreen menus stay centered.", "hint")
        )

    def page_graphics(self):
        self.heading("GRAPHICS PRESET")
        self.profiles = {}
        bar = layout(horizontal=True, space=7)
        for name in ("Original", "Enhanced", "Custom"):
            w = button(name, lambda name=name: self.apply_profile(name))
            w.setObjectName("profile")
            w.setCheckable(True)
            self.profiles[name] = w
            bar.addWidget(w, 1)
        self.body.addLayout(bar)
        self.heading("SCENE EFFECTS")
        self.panel(36)
        self.effect_panel = self.group.parentWidget()
        levels = {"off": "Off", "low": "Low", "high": "High"}
        self.row("Dynamic shadows", self.choice("dynamic_shadows", levels))
        self.row("Ambient occlusion (SSAO)", self.choice("ssao", levels))
        self.row("Enhanced lighting", self.toggle("enhanced_lighting"))
        self.row("Model smoothing", self.toggle("global_smoothing"))
        self.row("Animated grass", self.toggle("animated_grass"))
        self.row("Enhanced water", self.toggle("enhanced_water"))
        self.body.addSpacing(10)
        self.get_hd = button("Download HD · 223 MB", self.download_hd)
        self.import_hd = button("Import ZIP", self.pick_hd)
        self.import_hd.setToolTip("Install Floigan-HD-4x.zip from this device")
        self.import_hd.setVisible(not rt.has_hd())
        self.get_hd.setVisible(not rt.has_hd())
        self.panel(36)
        self.row(
            "HD textures · 4×",
            self.choice(
                "textures",
                {
                    "off": "Original",
                    "anime": "HD 4×",
                    **{k: title for k, title in (("video", "Custom 1"), ("plus", "Custom 2"))
                       if any((rt.DATA / "HD" / k).glob("*.png"))},
                },
            ),
        )
        self.widgets["textures"].model().item(1).setEnabled(rt.has_hd())
        if self.widgets["textures"].currentData() != self.cfg["textures"] or (
            not rt.has_hd() and self.cfg["textures"] == "anime"
        ):
            self.widgets["textures"].setCurrentIndex(0)
            self.cfg["textures"] = "off"
        self.row("", self.get_hd, self.import_hd, button("Open HD folder", lambda: self.open_folder(rt.DATA / "HD")))
        self.body.addSpacing(10)
        self.graphics_key = label("", "hint")
        self.body.addWidget(self.graphics_key)
        self.show_graphics_key()
        self.sync_profile()

    def sync_profile(self):
        active = self.cfg["enhanced_graphics"]
        name = "Custom" if self.cfg["custom_graphics"] else "Enhanced"
        for title, w in self.profiles.items():
            w.setChecked(title == (name if active else "Original"))
        self.effect_panel.setEnabled(active)
        for key in (*rt.EFFECTS, "textures"):
            w = self.widgets[key]
            w.setEnabled(active)
            w.blockSignals(True)
            if isinstance(w, Choice):
                w.setCurrentIndex(w.findData(self.cfg[key] if active else "off"))
            else:
                w.setChecked(active and self.cfg[key])
            w.blockSignals(False)

    def apply_profile(self, name):
        # Original bypasses the selected effects at launch. Leave their values
        # intact so F6 can restore them even when starting in Original.
        if name == "Enhanced":
            if self.cfg["custom_graphics"]:
                self.cfg["saved_effects"] = {k: self.cfg[k] for k in rt.EFFECTS}
            self.cfg.update(rt.EFFECTS)
            self.cfg["custom_graphics"] = False
        elif name == "Custom":
            if not self.cfg["custom_graphics"]:
                saved = self.cfg["saved_effects"]
                for key, default in rt.EFFECTS.items():
                    value = saved.get(key, default)
                    if type(value) is type(default) and (
                        isinstance(value, bool) or value in ("off", "low", "high")
                    ):
                        self.cfg[key] = value
            self.cfg["custom_graphics"] = True
        self.update_value("enhanced_graphics", name != "Original")
        self.sync_profile()

    def page_extras(self):
        self.heading("GAMEPLAY")
        self.panel()
        self.row("Recompiled logo", self.toggle("recompiled_logo"))
        self.row("Free camera", self.toggle("orbit_camera"))
        self.row(
            "Gamepad icons",
            self.choice(
                "button_prompts",
                {"dc": "Dreamcast", "xbox": "Xbox", "ps": "PlayStation"},
            ),
        )
        self.row("Skip intro logos", self.toggle("skip_intro"))
        self.heading("CAMERA CONTROLS")
        self.panel()
        self.row("Orbit and tilt", button("Remap in Controls", lambda: self.tab(TAB_NAMES.index("Controls"))))

    def pick_hd(self):
        path, _ = QFileDialog.getOpenFileName(
            self, "Import Floigan-HD-4x.zip", "", "HD texture pack (*.zip *.ZIP)"
        )
        if path:
            self.download_hd(path)

    def download_hd(self, source=None):
        if self.download:
            self.download.requestInterruption()
            self.get_hd.setEnabled(False)
            return
        self.download = TextureInstall(self, source)
        self.import_hd.setEnabled(False)
        self.launch.setEnabled(False)
        self.get_hd.setText("Cancel · 0%")
        self.download.progress.connect(self.download_progress)
        self.download.finished.connect(self.download_done)
        self.download.start()

    def download_progress(self, value):
        self.get_hd.setText(f"Cancel · {value}%")

    def download_done(self):
        job, self.download = self.download, None
        job.deleteLater()
        self.launch.setEnabled(not self.job)
        self.get_hd.setEnabled(True)
        self.import_hd.setEnabled(True)
        self.get_hd.setText("Download HD · 223 MB")
        if job.installed:
            self.get_hd.hide()
            self.import_hd.hide()
            combo = self.widgets["textures"]
            combo.model().item(1).setEnabled(True)
            self.cfg["textures"] = "anime"
            self.update_value("enhanced_graphics", True)
            self.sync_profile()
        elif job.error:
            self.error(job.error)

    def open_folder(self, folder):
        folder.mkdir(parents=True, exist_ok=True)
        QDesktopServices.openUrl(QUrl.fromLocalFile(str(folder)))

    def page_saves(self):
        self.heading("ACTIVE SAVE")
        self.panel(48)
        self.save_name = label("")
        self.row(
            "",
            self.save_name,
            button("New…", lambda: self.pick_save(True)),
            button("Choose…", lambda: self.pick_save(False)),
        )
        self.row("Choose a save file at startup", self.toggle("file_picker"))
        self.row("Unlock all 12 months of DLC", self.toggle("monthly_dlc"))
        self.row("Install DLC into a copy", button("Import DLC…", self.import_dlc))
        self.heading("BACKUPS")
        self.panel()
        self.row("Back up before each game", label("Automatic", "verified"))
        self.row(
            "",
            button("Back up now", self.backup),
            button("Restore…", self.restore),
            button("Open saves", lambda: self.open_folder(rt.SAVES)),
        )
        self.body.addSpacing(15)
        self.notice = label(
            "Restoring creates a safety copy of the active file.", "hint"
        )
        self.body.addWidget(self.notice)
        self.show_save()

    def show_save(self):
        path = rt.card(self.cfg)
        self.save_name.setText(
            self.fontMetrics().elidedText(path.name, Qt.TextElideMode.ElideMiddle, 215)
        )
        self.save_name.setToolTip(str(path))

    def error(self, exc):
        QMessageBox.warning(self, "Floigan Bros.", str(exc))

    def pick_save(self, new):
        try:
            if new:
                dest = QFileDialog.getSaveFileName(
                    self, "Create save", str(rt.SAVES / "New.sav"), "Save (*.sav)"
                )[0]
                if not dest:
                    return
                rt.create(Path(dest))
            else:
                dest = QFileDialog.getOpenFileName(
                    self, "Select save", str(rt.SAVES), "Saves (*.sav *.bin *.vmu)"
                )[0]
                if not dest:
                    return
                rt.read_card(Path(dest))
                if not os.access(dest, os.W_OK):
                    raise ValueError("Choose a writable save file.")
            self.update_value("save", dest)
            self.show_save()
        except (OSError, ValueError) as exc:
            self.error(exc)

    def import_dlc(self):
        src = QFileDialog.getOpenFileName(
            self, "Select monthly DLC", "", "DLC (*.vmi *.vms)"
        )[0]
        if not src:
            return
        try:
            active = rt.card(self.cfg)
            data = rt.with_dlc(Path(src), active)
            out = QFileDialog.getSaveFileName(
                self,
                "Save a copy",
                str(rt.SAVES / (active.stem + " DLC.sav")),
                "Save (*.sav)",
            )[0]
            if out:
                with Path(out).open("xb") as f:
                    f.write(data)
                self.update_value("save", out)
                self.show_save()
        except (OSError, ValueError) as exc:
            self.error(exc)

    def backup(self):
        try:
            rt.backup(rt.card(self.cfg), "Manual")
            self.notice.setText("Backup created.")
        except (OSError, ValueError) as exc:
            self.error(exc)

    def restore(self):
        active = rt.card(self.cfg)
        source = QFileDialog.getOpenFileName(
            self, "Restore backup", str(rt.backups(active)), "Backup (*.bin)"
        )[0]
        if not source:
            return
        try:
            data = rt.read_card(Path(source))
            if (
                QMessageBox.question(
                    self, "Restore backup", f"Restore {active.name} from this backup?"
                )
                != QMessageBox.StandardButton.Yes
            ):
                return
            if active.exists():
                rt.backup(active, "Safety")
            rt.atomic(active, data)
            self.notice.setText("Backup restored.")
        except (OSError, ValueError) as exc:
            self.error(exc)

    def page_controls(self):
        self.heading("INPUT")
        self.panel()
        self.row("Rumble", *self.slider("rumble"))
        self.row("Stick deadzone", *self.slider("deadzone", 90))
        self.row("Trigger ramp", self.toggle("ramp"))
        self.heading("BINDINGS")
        self.panel(40)
        self.device = select(
            {"keyboard": "Keyboard", "gamepad": "Gamepad"}, "keyboard", self.mapping
        )
        self.slot = select({"": "Primary", ".2": "Alternate"}, "", self.mapping)
        self.row("", self.device, self.slot, button("Reset", self.reset_map))
        self.mapping_rows = []
        for action in rt.ACTIONS:
            w = Choice()
            w.currentIndexChanged.connect(
                lambda _, a=action, w=w: self.update_value(
                    self.map_key(a), w.currentData()
                )
            )
            self.mapping_rows.append(w)
            self.row(action.replace("_", " ").title(), w)
        self.mapping()

    def map_key(self, action):
        return self.device.currentData() + "." + action + self.slot.currentData()

    def reset_map(self):
        for a in rt.ACTIONS:
            key = self.map_key(a)
            self.cfg[key] = rt.DEFAULTS[key]
        self.show_graphics_key()
        self.update_value("ramp", self.cfg["ramp"])
        self.mapping()

    def mapping(self, *args):
        choices = {"": "Unbound"}
        if self.device.currentData() == "keyboard":
            keys = list("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789,./[]-=;'") + [
                "F" + str(i) for i in range(3, 13)
            ]
            keys += "Up Down Left Right Space Return Tab Backspace Home End PageUp PageDown Delete".split()
            keys += [
                s + " " + k for s in ("Left", "Right") for k in ("Shift", "Ctrl", "Alt")
            ]
            choices.update({"key:" + k: k for k in keys})
        else:
            choices.update(
                {
                    "button:" + k: k
                    for k in rt.BUTTONS
                    + "back leftshoulder rightshoulder leftstick rightstick misc1 paddle1 paddle2 paddle3 paddle4".split()
                }
            )
            choices.update({"axis:" + k: k for k in rt.AXES})
        for action, w in zip(rt.ACTIONS, self.mapping_rows):
            w.blockSignals(True)
            w.clear()
            for k, v in choices.items():
                w.addItem(v, k)
            w.setCurrentIndex(w.findData(self.cfg[self.map_key(action)]))
            w.blockSignals(False)

    def page_logs(self):
        self.heading("LATEST SESSION")
        self.viewer = QPlainTextEdit()
        self.viewer.setReadOnly(True)
        self.body.addWidget(self.viewer, 1)
        self.body.addSpacing(12)
        self.body.addWidget(
            button("Open data folder", lambda: self.open_folder(rt.DATA))
        )

    def logs(self):
        if self.stack.currentIndex() != TAB_NAMES.index("Logs"):
            return
        try:
            with self.log.open("rb") as f:
                f.seek(max(0, self.log.stat().st_size - 48000))
                text = f.read().decode(errors="replace")
        except OSError:
            text = "No session recorded yet."
        if text != self.viewer.toPlainText():
            self.viewer.setPlainText(text)
            self.viewer.verticalScrollBar().setValue(
                self.viewer.verticalScrollBar().maximum()
            )

    def start(self):
        if self.disc:
            self.run(self.disc, False)
        else:
            self.choose()

    def choose(self):
        path = QFileDialog.getOpenFileName(
            self,
            "Choose a US disc image",
            self.cfg["disc"],
            "Dreamcast (*.gdi *.chd *.cue *.cdi)",
        )[0]
        if path:
            self.run(Path(path), True)

    def run(self, path, verify):
        if self.job:
            return
        self.launch.setEnabled(False)
        self.launch.setText("Checking disc…" if verify else "Game running")
        for n in range(TAB_NAMES.index("Logs")):
            self.stack.widget(n).setEnabled(False)
        if verify:
            self.disc = None
            self.status.setText("Verifying disc…")
        self.log = rt.DATA / ("disc.log" if verify else "game.log")
        self.job = Job(self.cfg, path, verify)
        self.job.result.connect(self.done)
        self.job.start()

    def done(self, result, error):
        job = self.job
        job.wait()
        self.job = None
        if job.verify:
            if result:
                self.disc = Path(result)
                self.update_value("disc", str(job.disc))
                self.status.setText(
                    "Verified  ·  USA  ·  " + job.disc.suffix[1:].upper()
                )
                self.status.setStyleSheet("color:#55dfbb")
                self.status.setToolTip(str(job.disc))
                self.log = rt.DATA / "game.log"
            else:
                self.status.setStyleSheet("color:#ffb08c")
                self.status.setText("Disc check failed")
        self.launch.setText("▶  Launch Game" if self.disc else "Choose Disc")
        self.launch.setEnabled(not self.download)
        for n in range(TAB_NAMES.index("Logs")):
            self.stack.widget(n).setEnabled(True)
        if error:
            self.tab(TAB_NAMES.index("Logs"))
            self.error(error)

    def closeEvent(self, event):
        if self.download:
            self.download.requestInterruption()
            self.download.finished.connect(self.close)
            event.ignore()
        elif self.job:
            event.ignore()
            self.showMinimized()


def main():
    rt.SAVES.mkdir(parents=True, exist_ok=True)
    app = QApplication(sys.argv)
    app.setStyle("Fusion")
    lock = QLockFile(str(rt.DATA / "desktop.lock"))
    if not lock.tryLock(100):
        QMessageBox.information(None, "Floigan Bros.", "The launcher is already open.")
        return 1
    window = Window()
    window.show()
    if sys.platform.startswith("linux") and "--no-pad" not in sys.argv:
        import pad_navigation
        pad_navigation.install(window)
    if preview := os.getenv("FLOIGAN_PREVIEW"):

        def capture():
            if window.job:
                QTimer.singleShot(100, capture)
                return
            folder = Path(preview)
            folder.mkdir(parents=True, exist_ok=True)
            for i, name in enumerate(TABS):
                window.tab(i)
                app.processEvents()
                window.grab().save(str(folder / (name + ".png")))
            app.quit()

        QTimer.singleShot(250, capture)
    return app.exec()


if __name__ == "__main__":
    try:
        sys.exit(main())
    except Exception:
        (rt.DATA / "launcher.log").write_text(traceback.format_exc(), encoding="utf-8")
        raise
