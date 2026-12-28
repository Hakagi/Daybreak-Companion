import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import tomllib
import unittest
import zipfile


class Preview(unittest.TestCase):
    def test_packaged(self):
        with tempfile.TemporaryDirectory() as tmp:
            home = Path(tmp).resolve()
            script = Path(__file__).resolve().with_name("build.py")
            subprocess.run([sys.executable, script], cwd=home, check=True)
            app = home / "DaybreakCompanion-linux-preview.pyz"

            def run(*args, success=True):
                result = subprocess.run([sys.executable, "-B", app, *args], cwd=home,
                                        env=dict(os.environ, HOME=str(home)), capture_output=True, text=True)
                self.assertEqual(result.returncode == 0, success, result.stderr)
                return result.stdout

            self.assertEqual(json.loads(run("scan", "--json")), [])
            apps = home / ".local/share/Steam/steamapps"
            game = apps / "common/ELDEN RING NIGHTREIGN/Game/nightreign.exe"
            saves = apps / "compatdata/2622380/pfx/drive_c/users/steamuser/AppData/Roaming/Nightreign"
            saves.mkdir(parents=True)
            game.parent.mkdir(parents=True)
            game.touch()
            (saves / "sample").write_bytes(b"unchanged")
            row, = json.loads(run("scan", "--json"))
            self.assertEqual(Path(row["saves"]), saves)
            run("backup", row["saves"], home / "copies")
            with zipfile.ZipFile(next((home / "copies").glob("*.zip"))) as z:
                self.assertEqual(z.read("Nightreign/sample"), b"unchanged")
            mod = home / "Daybreak mod"
            mod.mkdir()
            dll = game.with_name("nrsc.dll")
            dll.write_bytes(b"dummy")
            (mod / "regulation.bin").write_bytes(b"sample")
            output = home / "preview.me3"
            run("export", mod, dll, output)
            original = output.read_text()
            self.assertFalse(tomllib.loads(original)["start_online"])
            run("export", mod, dll, output, success=False)
            self.assertEqual(output.read_text(), original)
            self.assertEqual((saves / "sample").read_bytes(), b"unchanged")
