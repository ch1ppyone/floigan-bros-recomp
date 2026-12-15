"""Offline regression tests for the shared HD installer."""
import hashlib
import tempfile
import unittest
import zipfile
from pathlib import Path
from unittest.mock import patch

import hd


class ImportZip(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name) / "HD"
        self.pack = Path(tmp.name) / "Local pack.zip"
        with zipfile.ZipFile(self.pack, "w") as archive:
            archive.writestr("a.png", b"first")
            archive.writestr("b.png", b"second")
        self.data = self.pack.read_bytes()
        for override in (
            patch.multiple(hd, SIZE=len(self.data), SHA256=hashlib.sha256(self.data).hexdigest()),
            patch.object(hd.urllib.request, "urlopen", side_effect=AssertionError("network")),
        ):
            override.start()
            self.addCleanup(override.stop)

    def install(self, threshold=101):
        self.percent = 0

        def update(value):
            self.percent = value

        return hd.install(self.root, update, lambda: self.percent >= threshold, self.pack)

    def test_import_preserves_source_and_existing_pack(self):
        self.assertTrue(self.install())
        self.assertEqual(self.pack.read_bytes(), self.data)
        target = self.root / hd.FOLDER / "a.png"
        self.assertEqual(target.read_bytes(), b"first")
        with self.assertRaises(ValueError):
            self.install()
        self.assertEqual(target.read_bytes(), b"first")

    def test_wrong_hash_and_size(self):
        for bad in (self.data[:-1], self.data + b"!", b"!" + self.data[1:]):
            self.pack.write_bytes(bad)
            with self.assertRaises(ValueError):
                self.install()
            self.assertEqual(list(self.root.iterdir()), [])

    def test_cancel_read_or_extraction(self):
        for threshold in (0, 90, 95):
            self.assertFalse(self.install(threshold))
            self.assertEqual(list(self.root.iterdir()), [])
