# 🐧 Linux support is in testing

**Development build · Linux preview 3** adds **Report a bug** to the AppImage. The terminal edition offers option 5 or the `report` command. Both open a public GitHub form without attaching files. Choose a Steam installation, create a verified save ZIP or export an experimental MMV profile. The terminal edition remains available.

**Setup tools only.** No game launch, automatic restore, Full Daybreak profile conversion or multiplayer testing. Real Proton installations, Steam Deck and distribution compatibility still need community testing. [Windows v2.3.0](https://github.com/Hakagi/Daybreak-Companion/releases/tag/v2.3.0) is separate.

## Desktop · x86_64 Linux

Download **DaybreakCompanion-x86_64.AppImage** under Assets. In file properties, allow execution as a program, then double-click. No separate Python installation required. Use a recent Linux desktop with X11 or XWayland. Built on Ubuntu 24.04. Older systems may lack required system libraries.

To check the download, place **SHA256SUMS.txt** beside the AppImage and run these commands in that folder:

```sh
sha256sum --ignore-missing -c SHA256SUMS.txt
chmod +x DaybreakCompanion-x86_64.AppImage
./DaybreakCompanion-x86_64.AppImage
```

Check that the AppImage reports OK before running it. If FUSE is unavailable, try `./DaybreakCompanion-x86_64.AppImage --appimage-extract-and-run`. Run as your normal user.

## Terminal fallback

Download **DaybreakCompanion-linux-preview.pyz** and use Python 3.11+ with zlib. Run `python3 DaybreakCompanion-linux-preview.pyz` for the menu or add `--help`. No pip packages required.

## What to test

- **Discovery** checks native Steam, Flatpak Steam, libraryfolders.vdf and standard Proton prefixes for app 2622380. Add a library, game folder or nightreign.exe for unusual locations. Only the same library's default steamuser save path is paired automatically. Custom prefixes and linked folders may require manual selection.
- **Backup** requires a closed game. Select the Nightreign folder under AppData/Roaming, check the path and pick a separate local directory on a Linux filesystem supporting hard links. The ZIP includes all accounts there. The tool checks archive integrity, refuses symlinks and never restores files. Keep an independent copy of important saves.
- **Export** creates a new experimental MMV-style native ME3 v1 profile outside the mod directory. Choose the mod folder containing regulation.bin and a trusted nrsc.dll. The original profile's extra DLLs and save overrides are skipped. Relative paths depend on the export location. Export checks filenames and nonempty files only. Review the profile before use. No DLL is executed by this tool.

## Testing and feedback

Tests use temporary sample files. To rebuild from the repository root in a clean directory:

```sh
python3 -m unittest discover -s linux
python3 linux/build.py
# Desktop build additionally needs PyInstaller, squashfs-tools, Xvfb, xauth and curl.
bash linux/appimage.sh
```

[Report a Linux issue](https://github.com/Hakagi/Daybreak-Companion/issues/new?template=linux.yml) with your distro, Python version, Steam install type, step and expected vs actual result. Redact usernames, Steam IDs and paths. Never upload saves, passwords or game files.

The program stores no preferences or telemetry. Delete the AppImage or .pyz to remove it. Backups and exported profiles remain where you chose to save them.
