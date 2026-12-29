# Daybreak Companion

**Windows 2.4.0 preview · Hakagi · Discord `Hakav`**

The Windows download button below points to the previous release. This branch is for testing. Keep your original launcher and an independent save backup. The new preview is unsigned.

- **Saves & party → Backup schedule** offers every launch (default), once daily per profile, ask each time, and manual only. See Backup storage for usage. Retention is separate.
- **Compare setup** keeps DBC2 and adds DBC3 to compare components. Share a detailed code and paste the other player's code to see which settings and fingerprints differ. Unknown values need checking.
- **Setup** includes an optional FPS mod selector. You supply a trusted x64 ME3-compatible FPS DLL and configure the limit in that mod. The option is off by default. Live FPS and game compatibility have yet to be verified. Use only offline or with private Seamless sessions.
- **Help** shows release notes, recovery guidance and a copyable Discord handle. **Profiles** can revalidate the paths and mode from an expedition you confirmed. Check versions and INI settings separately.
- **Logs & history** tracks the last 30 launch events. **Support report** can copy a summary. Review it before posting.
- **Settings** can check official stable updates. Startup checks are optional. Approved updates go into a separate folder after ZIP digest and version checks. Your previous copy stays available.
- **Uninstall Companion** closes the app and opens a review window. Choose **No** to keep app data. Full removal includes recognized snapshots, including manual ones, imported packages, settings and recognized generated profiles from saved locations. Review every listed folder and back up important data elsewhere first. Active saves, external game files, original mods, edited external settings and untracked files are outside the cleanup scope.

### Download checks

If the EXE disappears, check Windows Security → Protection history or your antivirus quarantine. Leave protection on and report the exact detection, version and download source. Avoid restoring flagged files before investigation. Compare `Get-FileHash .\DaybreakCompanion.exe -Algorithm SHA256` with the release checksum. A match checks file identity only. For builds with GitHub provenance, use `gh attestation verify DaybreakCompanion.exe -R Hakagi/Daybreak-Companion`. See [the Windows build guide](Source/Build.txt) for test coverage.

**Launch Daybreak for Elden Ring Nightreign with your existing Seamless Co-op setup.**

Daybreak Companion is an unofficial Windows x64 launcher. It creates a separate Mod Engine 3 (ME3) profile so you can keep your original Daybreak launcher intact.

[![Windows v2.3.1](https://img.shields.io/badge/Windows-v2.3.1-f0ca88?style=for-the-badge)](https://github.com/Hakagi/Daybreak-Companion/releases/tag/v2.3.1) [![Linux in testing](https://img.shields.io/badge/Linux_AppImage-In_testing-9ce3d5?style=for-the-badge&logo=linux&logoColor=white)](https://github.com/Hakagi/Daybreak-Companion/releases/tag/v3.0.0-linux.preview.3)

**🐧 Linux support is in testing.** [Development build · Preview 3](https://github.com/Hakagi/Daybreak-Companion/releases/tag/v3.0.0-linux.preview.3) includes a graphical x86_64 AppImage with bundled Python and a Python 3.11+ terminal fallback for Steam and Flatpak discovery, Proton save backups and experimental MMV profile export. Allow the AppImage to run as a program, then double-click it. The preview cannot launch the game or verify multiplayer. [Linux instructions](linux/README.md). The launcher instructions below apply to Windows.

[![Latest release](https://img.shields.io/github/v/release/Hakagi/Daybreak-Companion)](https://github.com/Hakagi/Daybreak-Companion/releases)
[![Total release asset downloads](https://img.shields.io/github/downloads/Hakagi/Daybreak-Companion/total)](https://github.com/Hakagi/Daybreak-Companion/releases)
[![MIT license](https://img.shields.io/badge/license-MIT-7bd6be)](LICENSE.txt)

Choose the portable ZIP under **Assets**. This is an unsigned Windows test build.

![Daybreak Companion launch panel with file selection and session status](docs/0.png)

*Rendered previews with example paths and session statuses.* [Setup](docs/1.png) · [Saves & party](docs/2.png) · [Settings](docs/3.png)

<details>
<summary>Watch the setup walkthrough</summary>

![Run Setup wizard, check files, compare setup codes and click Play co-op](docs/guide.gif)

</details>

## Why use Companion instead of the bundled launcher?

If you already play with friends through Seamless Co-op, Companion lets you reuse that setup without editing the original Daybreak profile. You can also compare installations and back up saves before launching. If you prefer Daybreak’s bundled Server Redirector, keep using its launcher.

## How it works

- **Full Daybreak** replaces the recognized Server Redirector entry in the generated profile with your existing Seamless Co-op setup. It keeps Daybreak’s other DLLs, mod packages and save setting.
- **MMV method** loads the mod folder with Seamless and skips Daybreak’s extra DLLs. Some features may be missing, and you may see a different save.

Choose the same mode as your friends. If the wrong character appears, close the game and check the selected profile.

**v2.3.1 is an unsigned test build.** Automated tests use simulated Windows file access on Linux. Windows gameplay and multiplayer still need independent testing.

## Getting started on Windows

1. Download the portable ZIP from [Releases](https://github.com/Hakagi/Daybreak-Companion/releases/tag/v2.3.1) and extract it into a separate folder.
2. Back up your saves. Verify your existing co-op setup first.
3. Open `DaybreakCompanion.exe` and follow the setup wizard. If you have multiple installations, use **Select** to choose the `nightreign.exe` you normally use for co-op.
4. Choose a mode and click **Compare setup** to share a comparison code with friends.
5. Click **Play co-op**. After the initial confirmation, you can launch your saved setup with one click. Verify the Daybreak title screen and join an expedition together to confirm multiplayer works.

You supply the game, any required DLC and trusted mods. No game files or third-party mods are included.

[English instructions](Readme.txt) · [Deutsche Kurzanleitung](Kurzanleitung.txt) · [Build and test](Source/Build.txt) · [MIT license](LICENSE.txt)

## Storage and uninstall

Moving or manually deleting `DaybreakCompanion.exe` leaves your settings and backups on this PC. Press **Win + R**, paste either path and press **Enter**.

- **Launcher data** — `%LOCALAPPDATA%\DaybreakCompanion` contains preferences, saved profiles, save and INI backups, imported packages, reports and the latest launch log.
- **Game saves** — `%APPDATA%\Nightreign` contains your active saves. **Keep this folder when uninstalling Companion.**

Companion writes generated `DB-Companion-*.me3` profiles beside the mod folder or original profile.

### Manual removal for older versions

1. Close the game and exit Companion, including from the system tray.
2. Delete the launcher EXE and any desktop shortcut you created. You can use your original launcher again. Removing Companion leaves any INI edits in place.
3. **Optional cleanup** — Copy any backups and imported packages you want to keep elsewhere. Only remove the launcher data folder if you no longer need its contents and no other setup uses them. You can also remove unused `DB-Companion-*.me3` files. Keep the original profile.

## Before inviting friends

- Match the **mode and exact mod version** on every PC, including hotfixes. The [Daybreak files page](https://www.nexusmods.com/eldenringnightreign/mods/578?tab=files) lists More Map Variations as a separate legacy download. Choose one package. Companion’s **MMV method** is a way to load a folder. It does not convert Daybreak into the legacy mod.
- Compare your **DBC2 codes**. A match covers selected files and settings. Check DLC, other assets, network settings and any co-op password separately. Never post a password in an issue.
- Keep Companion open while the game starts. **Detected** means the file was found on disk. **Loaded** means Companion saw the module in the running game. Only a shared expedition confirms that multiplayer works.

## Troubleshooting

| What you see | What to try |
| --- | --- |
| Setup missed a nested folder | Use **Setup → Deep scan**. Include removable drives if needed, or use **Select → Browse** to pick the file directly. |
| Other copy | Close the game. Check that the selected game and Seamless DLL belong to the installation you intended to launch. |
| Unverified or Not seen | Wait for the title screen and check again. Unverified means the launcher cannot confirm the result. Not seen means the module was absent from the list it read. |
| Server Redirector loaded | Close the game and check whether another loader also starts the redirector. Relaunch with **Play co-op**. |
| Wrong character | Exit before playing further. Check the original profile, mode and save selection before restoring any backup. |

**Windows v2.3.1** — The launcher now retains a warning if it sees both the selected Seamless DLL and another copy. It also explains unavailable module checks and no longer recommends switching modes just because Server Redirector is loaded.

## Features

- Search multiple drives, check files and compare setups with friends.
- Manage launch profiles, back up saves and review loaded modules.
- Choose English, German, Arabic or Sorani Kurdish.

## Report a bug

Click **Report a bug** in Windows 2.3.1 or later or Linux preview 3, or choose a form here.

- [Windows bug report](https://github.com/Hakagi/Daybreak-Companion/issues/new?template=windows.yml)
- [Linux bug report](https://github.com/Hakagi/Daybreak-Companion/issues/new?template=linux.yml)

In the Linux terminal menu, choose **5** or run `python3 DaybreakCompanion-linux-preview.pyz report`. The app opens the form in your browser. You decide what to include and submit. No files are attached automatically.

**GitHub issues are public.** Redact usernames, account IDs and local paths. Keep passwords, saves and unedited logs private.
