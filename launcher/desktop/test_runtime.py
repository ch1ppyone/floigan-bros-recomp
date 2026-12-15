import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import runtime as rt


class DesktopTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.data = Path(tmp.name)
        paths = patch.multiple(rt, RES=self.data / "resources", DATA=self.data, SAVES=self.data / "Saves")
        paths.start()
        self.addCleanup(paths.stop)
        rt.SAVES.mkdir()
        self.cfg = rt.DEFAULTS.copy()
        self.disc = self.data / "Game with spaces.gdi"

    def test_verify_never_creates_a_save(self):
        args, _ = rt.command(self.cfg, self.disc, True)
        self.assertIn(str(self.disc), args)
        self.assertNotIn("--window", args)
        self.assertEqual(list(rt.SAVES.iterdir()), [])

    def test_save_and_backup(self):
        path = rt.card(self.cfg)
        rt.create(path)
        with self.assertRaises(FileExistsError):
            rt.create(path)
        rt.backup(path)
        rt.backup(path)
        self.assertEqual(len(list(rt.backups(path).glob("*.bin"))), 1)
        data = rt.read_card(path)
        rt.atomic(path, b"x" + data[1:])
        rt.backup(path)
        self.assertEqual(len(list(rt.backups(path).glob("*.bin"))), 2)
        with self.assertRaises(ValueError):
            rt.with_dlc(path, path)

    def test_deck_profile_and_slots(self):
        other = rt.SAVES / "Slot 2.sav"
        rt.create(other)
        invalid = rt.SAVES / "bad.sav"
        invalid.write_bytes(b"bad")
        self.cfg.update(scale=7, aspect="16:10", monthly_dlc=True, counter=True)
        args, env = rt.command(self.cfg, self.disc)
        self.assertEqual(env["FLOIGAN_RENDER_HEIGHT"], "800")
        self.assertEqual(args[args.index("--aspect") + 1], "16:10")
        self.assertIn("--fps", args)
        self.assertIn("monthly_dlc=true", args)
        self.assertIn(str(other), args)
        self.assertNotIn(str(invalid), args)
        self.assertEqual(args.count("--texture-overlay"), 2)
        self.cfg.update(file_picker=False, recompiled_logo=False, scale=2)
        args, env = rt.command(self.cfg, self.disc)
        self.assertNotIn("--texture-overlay", args)
        self.assertNotIn("--save-option", args)
        self.assertNotIn("FLOIGAN_RENDER_HEIGHT", env)

    def test_missing_pack_or_selected_save(self):
        self.cfg["textures"] = "anime"
        with self.assertRaises(ValueError):
            rt.command(self.cfg, self.disc)
        self.cfg.update(textures="off", save=str(self.data / "lost.sav"))
        with self.assertRaises(ValueError):
            rt.command(self.cfg, self.disc)
        self.assertFalse(rt.card(self.cfg).exists())

    def test_downloaded_pack_and_user_override(self):
        self.cfg["textures"] = "anime"
        for name in (rt.hd.FOLDER, "anime"):
            path = rt.DATA / "HD" / name
            path.mkdir(parents=True)
            (path / "test.png").touch()
            args, _ = rt.command(self.cfg, self.disc)
            self.assertIn("texture_pack=" + str(path), args)
            self.assertIn("hd_hud=true", args)
            self.assertIn("mods=", args)
        self.cfg["textures"] = "off"
        self.assertIn("texture_pack=off", rt.command(self.cfg, self.disc)[0])

    def test_graphics_modes(self):
        self.assertIn("graphics = key:F6", rt.bindings(self.cfg).decode())
        for enabled in (True, False):
            self.cfg["enhanced_graphics"] = enabled
            args, _ = rt.command(self.cfg, self.disc)
            self.assertIn("enhanced_graphics=" + str(enabled).lower(), args)

    def test_independent_effects(self):
        self.cfg.update(dynamic_shadows="low", ssao="off", enhanced_lighting=False,
                        animated_grass=False, enhanced_water=True, global_smoothing=False)
        for enabled in (True, False):
            self.cfg["enhanced_graphics"] = enabled
            args, _ = rt.command(self.cfg, self.disc)
            for key in rt.EFFECTS:
                self.assertEqual(args.count(key + "=" + str(self.cfg[key]).lower()), 1)

    def test_binding_slots(self):
        self.cfg["keyboard.recenter.2"] = "key:C"
        self.cfg["gamepad.start"] = "button:back"
        text = rt.bindings(self.cfg).decode()
        self.assertIn("recenter.2 = key:C", text)
        self.assertIn("start = button:back", text)
        self.assertIn("look_up = axis:righty-", text)


if __name__ == "__main__":
    unittest.main()
