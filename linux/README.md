# 🐧 Linux support is in testing

**Daybreak Companion • Development build • Linux preview 1**

This is an experimental terminal utility. It does **not** launch Nightreign, run Windows components, restore saves or verify multiplayer. Full Daybreak profiles, actual Proton gameplay and Steam Deck compatibility remain untested. The [Windows v2.3.0 launcher](https://github.com/Hakagi/Daybreak-Companion/releases/tag/v2.3.0) is separate.

## Run on Linux

Download **DaybreakCompanion-linux-preview.pyz** and **SHA256SUMS.txt** from the release assets into the same directory. Open a terminal there. Use Python 3.11+ with zlib. No pip packages, root access or installation required.

```sh
sha256sum -c SHA256SUMS.txt && python3 DaybreakCompanion-linux-preview.pyz
```

Start with the read-only scan. The menu asks for plain paths without shell quotes. Press Q to quit. For command-line options add `--help`.

- **Discovery** checks native Steam, Flatpak Steam, libraryfolders.vdf and standard Proton prefixes for app 2622380. Add a library, game folder or nightreign.exe for unusual locations. Only the same library's default steamuser save path is paired automatically. Custom prefixes and linked folders may require manual selection.
- **Backup** requires a closed game. Select the Nightreign folder under AppData/Roaming, check the path and pick a separate local directory on a Linux filesystem supporting hard links. The ZIP includes all accounts there. The tool checks archive integrity, refuses symlinks and never restores files. Keep an independent copy of important saves.
- **Export** creates a new experimental MMV-style native ME3 v1 profile outside the mod directory. Choose the mod folder containing regulation.bin and a trusted nrsc.dll. The original profile's extra DLLs and save overrides are skipped. Relative paths depend on the export location. Export checks filenames and nonempty files only. Review the profile before use. No DLL is executed by this tool.

## Testing and feedback

Tests use temporary sample files. To rebuild from the repository root in a clean directory:

```sh
python3 -m unittest discover -s linux
python3 linux/build.py
```

[Report a Linux issue](https://github.com/Hakagi/Daybreak-Companion/issues/new) with your distro, Python version, Steam install type, step and expected vs actual result. Redact usernames, Steam IDs and paths. Never upload saves, passwords or game files.

The program stores no preferences or telemetry. Delete the .pyz to remove it. Backups and exported profiles remain where you chose to save them.
