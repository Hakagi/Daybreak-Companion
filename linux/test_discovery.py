import tempfile
import unittest
from pathlib import Path

if __package__:
    from .discovery import discover
else:
    from discovery import discover


class SteamDiscovery(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.home = Path(tmp.name)
        self.steam = self.home / ".local/share/Steam"
        self.apps = self.steam / "steamapps"
        self.game = self.apps / "common/ELDEN RING NIGHTREIGN/Game/nightreign.exe"
        self.prefix = self.apps / "compatdata/2622380/pfx"
        self.saves = self.prefix / "drive_c/users/steamuser/AppData/Roaming/Nightreign"

    def write(self, path, text=""):
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)

    def test_missing_and_first_launch(self):
        self.assertEqual(discover(self.home, []), [])
        self.write(self.game)
        self.assertEqual(discover(self.home, []), [
            dict(game=str(self.game), prefix="", saves="")])
        self.assertFalse(self.prefix.exists())

    def test_steam_alias_and_prefix(self):
        self.write(self.game)
        self.saves.mkdir(parents=True)
        (self.home / ".steam").mkdir()
        (self.home / ".steam/root").symlink_to(self.steam)
        self.assertEqual(discover(self.home, [self.game, self.apps]), [
            dict(game=str(self.game), prefix=str(self.prefix), saves=str(self.saves))])

    def test_flatpak_vdf_custom_manifest(self):
        flat = self.home / ".var/app/com.valvesoftware.Steam/.local/share/Steam"
        lib = self.home / "External Drive/Spiele ä"
        self.write(flat / "steamapps/libraryfolders.vdf",
                   f'"libraryfolders" {{ "1" {{ "path"\t"{lib}" }} }}')
        self.write(lib / "steamapps/appmanifest_2622380.acf", '"installdir" "Custom"')
        game = lib / "steamapps/common/Custom/game/NIGHTREIGN.EXE"
        self.write(game)
        self.saves.mkdir(parents=True)
        self.assertEqual(discover(self.home, []), [dict(game=str(game), prefix="", saves="")])

    def test_manual_nested_install(self):
        folder = self.home / "random"
        game = folder / "Elden Ring Nightreign/elden ring nighteign/nightreign.exe"
        self.write(game)
        self.assertEqual(discover(self.home, [folder, game])[0]["game"], str(game))
        self.assertEqual(len(discover(self.home, [folder, game])), 1)

    def test_old_library_and_invalid_manifest(self):
        lib = self.home / "Library"
        self.write(self.steam / "config/libraryfolders.vdf", f'"1" "{lib}"')
        self.write(lib / "steamapps/appmanifest_2622380.acf", '"installdir" "../Escape"')
        self.write(lib / "steamapps/Escape/nightreign.exe")
        self.assertFalse(discover(self.home, []))
        game = lib / "steamapps/common/ELDEN RING NIGHTREIGN/nightreign.exe"
        self.write(game)
        self.assertEqual(discover(self.home, [lib / "steamapps"])[0]["game"], str(game))

    def test_symlink_save_not_suggested(self):
        self.write(self.game)
        self.saves.parent.mkdir(parents=True)
        self.saves.symlink_to(self.home)
        self.assertEqual(discover(self.home, [])[0]["saves"], "")


if __name__ == "__main__":
    unittest.main()
