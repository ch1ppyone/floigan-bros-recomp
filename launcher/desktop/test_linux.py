"""Run with QT_QPA_PLATFORM=offscreen or under xvfb-run on Linux."""
import sys
import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch


@unittest.skipUnless(sys.platform.startswith("linux"), "Linux Qt launcher")
class LinuxLauncher(unittest.TestCase):
    def setUp(self):
        import launcher
        import pad_navigation
        import runtime
        directory = tempfile.TemporaryDirectory(prefix="Floigan test ")
        self.addCleanup(directory.cleanup)
        data = Path(directory.name)
        for override in (
            patch.multiple(runtime, DATA=data, SAVES=data / "Saves",
                           RES=Path(__file__).resolve().parents[2] / "docs/images"),
            patch.object(launcher, "CONFIG", data / "desktop.json"),
        ):
            override.start()
            self.addCleanup(override.stop)
        runtime.SAVES.mkdir()
        self.app = launcher.QApplication.instance() or launcher.QApplication([])
        self.window = launcher.Window()
        self.window.show()
        self.window.activateWindow()
        self.app.processEvents()
        self.addCleanup(self.window.close)
        self.pad = pad_navigation

    def press(self, button):
        self.pad.navigate(self.window, button)
        self.app.processEvents()

    def test_deck_profile(self):
        import launcher
        import runtime
        from PyQt6.QtWidgets import QPushButton
        self.press(self.pad.RB)
        self.assertEqual(self.window.stack.currentIndex(), 1)
        for _ in range(60):
            target = self.app.focusWidget()
            if isinstance(target, QPushButton) and target.text() == "Deck":
                break
            self.press(self.pad.DOWN)
        else:
            self.fail("Deck preset is unreachable")
        self.press(self.pad.SOUTH)
        self.window.close()
        restored = launcher.Window()
        self.addCleanup(restored.close)
        cfg = restored.cfg
        self.assertEqual((cfg["aspect"], cfg["aa"], cfg["af"]), ("16:10", 1, 4))
        args, env = runtime.command(cfg, Path("/tmp/US game.gdi"))
        self.assertIn("fullscreen=true", args)
        self.assertEqual(args[args.index("--aspect")+1], "16:10")
        self.assertEqual(env["FLOIGAN_RENDER_HEIGHT"], "800")

    def test_navigation(self):
        from PyQt6.QtWidgets import QDialog
        self.press(self.pad.LB)
        self.assertEqual(self.window.stack.currentIndex(), len(self.window.tabs)-1)
        self.press(self.pad.EAST)
        self.assertEqual(self.window.stack.currentIndex(), 0)
        with patch.object(self.window, "choose") as choose:
            dialog = QDialog(self.window)
            dialog.open()
            self.app.processEvents()
            self.press(self.pad.START)
            choose.assert_not_called()
            self.press(self.pad.EAST)
            self.assertFalse(dialog.isVisible())
            self.press(self.pad.START)
            choose.assert_called_once()


if __name__ == "__main__":
    unittest.main()
