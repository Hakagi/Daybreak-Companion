import tempfile
import tomllib
import unittest
from pathlib import Path

from profile_export import export


class ProfileExportTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.mod = self.root / 'Ä "mods" 🌙'
        self.mod.mkdir()
        self.reg = self.mod / "regulation.bin"
        self.reg.write_bytes(b"fixture")
        self.dll = self.root / "SeamlessCoop" / "nrsc.dll"
        self.dll.parent.mkdir()
        self.dll.write_bytes(b"fixture")
        self.out = self.root / "profiles" / "test.me3"
        self.out.parent.mkdir()

    def test_mmv(self):
        result = export(self.mod, self.dll, self.out)
        parsed = tomllib.loads(result.read_text(encoding="utf-8"))
        self.assertEqual(parsed["profileVersion"], "v1")
        self.assertIs(parsed["start_online"], False)
        self.assertEqual(parsed["supports"], [{"game": "nightreign"}])
        self.assertNotIn("savefile", parsed)
        self.assertIs(parsed["natives"][0]["load_early"], True)
        for key, expected in [("packages", self.mod), ("natives", self.dll)]:
            self.assertEqual(len(parsed[key]), 1)
            path = Path(parsed[key][0]["path"])
            self.assertFalse(path.is_absolute())
            self.assertEqual((result.parent / path).resolve(), expected.resolve())

    def test_no_replace(self):
        self.out.write_bytes(b"keep")
        with self.assertRaises(FileExistsError):
            export(self.mod, self.dll, self.out)
        self.assertEqual(self.out.read_bytes(), b"keep")
        self.out.unlink()
        self.out.symlink_to(self.root / "absent")
        with self.assertRaises(FileExistsError):
            export(self.mod, self.dll, self.out)
        self.assertFalse((self.root / "absent").exists())

    def test_refusals(self):
        for path in (self.mod / "bad.me3", self.root / "bad.ini"):
            with self.assertRaises(ValueError):
                export(self.mod, self.dll, path)
        with self.assertRaises(ValueError):
            export(self.mod, self.reg, self.out)
        (self.mod / "nightreign.exe").touch()
        with self.assertRaises(ValueError):
            export(self.mod, self.dll, self.out)
        (self.mod / "nightreign.exe").unlink()
        self.reg.write_bytes(b"")
        with self.assertRaises(ValueError):
            export(self.mod, self.dll, self.out)
        self.assertFalse(self.out.exists())
