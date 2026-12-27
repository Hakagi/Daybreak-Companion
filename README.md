# Daybreak Companion

**Launch Daybreak for Elden Ring Nightreign with your existing Seamless Co-op setup.**

Daybreak Companion is an unofficial Windows x64 launcher. It creates a separate Mod Engine 3 (ME3) profile so you can keep your original Daybreak launcher intact.

## How it works

- **Full Daybreak** replaces the recognized Server Redirector entry in the generated profile with your existing Seamless Co-op setup. It keeps Daybreak’s other DLLs, mod packages and save setting.
- **MMV method** loads the mod folder with Seamless and skips Daybreak’s extra DLLs. Some features may be missing, and you may see a different save.

Choose the same mode as your friends. If the wrong character appears, close the game and check the selected profile.

**v2.3 is an unsigned test build.** Automated tests use simulated Windows file access on Linux. Windows gameplay and multiplayer still need independent testing.

## Getting started

1. Download the portable ZIP from [Releases](https://github.com/Hakagi/Daybreak-Companion/releases/latest) and extract it into a separate folder.
2. Back up your saves. Verify your existing co-op setup first.
3. Open `DaybreakCompanion.exe` and follow the setup wizard. If you have multiple installations, use **Select** to choose the `nightreign.exe` you normally use for co-op.
4. Choose a mode and click **Compare setup** to share a comparison code with friends.
5. Click **Play co-op**. After the initial confirmation, you can launch your saved setup with one click. Verify the Daybreak title screen and join an expedition together to confirm multiplayer works.

You supply the game, any required DLC and trusted mods. No game files or third-party mods are included.

[English instructions](Readme.txt) · [Deutsche Kurzanleitung](Kurzanleitung.txt) · [Build and test](Source/Build.txt) · [MIT license](LICENSE.txt)

## Features

- Search multiple drives, check files and compare setups with friends.
- Manage launch profiles, back up saves and review loaded modules.
- Choose English, German, Arabic or Sorani Kurdish.

For bug reports, include the app version and reproduction steps. Review exported reports first. Keep passwords, saves and personal file paths private.
