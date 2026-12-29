DAYBREAK COMPANION 2.4.0  /  WINDOWS x64
Unofficial Nightreign launcher • Test build

For instructions in German, see Kurzanleitung.txt.

By Hakagi  /  Discord  Hakav  /  Help > Copy Discord handle
This is an unsigned Windows preview. Use a separate portable folder.
Keep your previous release. The two versions share local data.

What's new in 2.4
------------------
After an upgrade, the launch notes appear once. Use Setup or Help to
reopen them. Use Help > Recovery checklist to see missing or changed
paths. For a previous confirmed expedition, use Profiles > Recheck
last working setup. It validates the four stored paths and launch mode
before using them. Check the preview carefully. This cannot roll back
files, save progress, INI edits or your optional FPS selection.

Use Setup > FPS mod to choose a trusted x64 ME3-compatible FPS DLL.
This experimental integration starts disabled for each profile. No
unlocker is bundled. Set FPS in the external mod's own configuration,
keep its companion files together and use only one loader for it.
Official matchmaking is unsupported. Disable the option to omit this
extra DLL on the next launch. The original profile stays unchanged.
The game version, FPS and real multiplayer have not been tested here.

First run
---------
1. Extract this ZIP into its own folder. Keep your working launcher.
   Run DaybreakCompanion.exe as a normal user. The EXE is unsigned.
   The Source folder is for review and rebuilding. You do not need to
   run any scripts or install a programming language.

2. Start Steam and sign in. First make sure you can already invite
   a friend with your usual Nightreign and Seamless Co-op setup.
   Each player supplies their own game, required DLC and trusted mods.
   This utility does not install or change Online-Fix, Steam or the game.

3. Choose a language, then follow the wizard. You can reopen it under
   Setup → Setup wizard. Check the four paths before clicking Play co-op.

   Nightreign       nightreign.exe in your working game folder
   Daybreak         Original Daybreak .me3 beside its mod folder
   Mod Engine 3     bin\me3.exe in the complete Windows x64 package
   Seamless Co-op   SeamlessCoop\nrsc.dll beside nrsc_settings.ini

   Use Select to choose among matches or browse. Drop files, folders or
   a trusted ZIP into the app. If a file is missing, try Setup → Deep scan.
   Setup → Install ME3 offers a separate download of the official Windows
   package. Click Check files to validate the folder layout, required
   x64 binaries and selected profile before you play.

4. Choose the same mode on every PC. Keep your current mode if it works.

   Full Daybreak preserves the packages, extra DLLs and save setting in
   a supported original Daybreak v1 profile. It substitutes Seamless for
   a recognized Server Redirector entry in a separate generated file.

   The MMV method loads the selected mod folder with Seamless. You can drop
   the folder or select regulation.bin. It skips the extra Daybreak
   native DLLs and may use a different save. It does not turn Daybreak
   into a standalone copy of More Map Variations. The app can offer this
   option after a profile error or early exit. It asks before switching.

   Both modes ask ME3 to start the game with official online mode off.
   Steam stays open for co-op. The launcher sets early loading for
   nrsc.dll unless the game's dlllist.txt already lists it. The generated
   DB-Companion-*.me3 files live beside the mod folder or original profile.
   Keep your original .me3. Close the game if the wrong character appears.

5. Click Compare setup > Copy short code. Paste your DBC2 code in your group chat and
   compare it with your friends' codes. The code checks the game EXE,
   ME3 EXE, Seamless DLL, regulation.bin, selected native DLLs, detected
   OnlineFix64.dll, loading method, mode and detected party size.
   Other assets, DLC, network settings and passwords need a separate
   check. This short code is for troubleshooting, not authentication.

   For a detailed check on 2.4, choose Copy detailed code. Have your friend
   paste it under Compare setup > Compare a friend’s DBC3 code. The rows
   compare file fingerprints, mode, loading, integration and party size.
   ! indicates a difference. ? indicates missing information. Extra DLLs
   include the optional FPS mod. Matching files cannot ensure connectivity.

6. Choose Play co-op and review the paths. Leave this app open or
   minimize it. Check your title screen and invite a friend the usual
   way. Enter the same expedition together, then use Check session to
   record what you saw. These confirmations apply to that process only.

   Detected       The launcher has a file selection or a marker on disk.
   Loaded         Windows lists that module in the running game.
   Other copy     The running DLL has a different path.
   Unverified     The selected process or its modules could not be verified.
   Not seen       The module has not appeared in the process list yet.
   Confirmed      You answered Yes in the manual session check.

   The app cannot infer a working lobby from a logo or a loaded DLL.
   It never reads game memory, monitors network traffic or sends invites.

Setup and troubleshooting
-------------------------
The four components can live on four different drives. Quick scan checks
Steam libraries, nearby folders, common locations and fixed drive roots.
It follows recognized game folders into an extra nested folder even if
its name is misspelled. Click Rescan to start a fresh search. Each drive search has a
folder budget. Slow or unusual installations may need Deep scan.

If the quick scan misses a path, the app offers a deeper search. You can
also open Setup → Deep scan. Choose Fixed drives or Fixed + removable
drives. The removable option applies to that scan only. Windows can
classify external SSDs as fixed drives. Explicitly selected files and
saved paths are still checked. Mapped network drives are excluded from
automatic drive searches. Use Select → Browse for manual selection.

Up to four drives are searched in parallel. The status area shows
elapsed time, folder visits, active drive letters and the most recent
folder. Click Stop scan to keep partial results. Deep scan checks up to 48 levels
per drive, skipping directory links, hidden and system entries, protected
Windows folders and unfinished imports. Up to 40 candidates are listed
per component. Access restrictions and long paths can limit detection.

Selected means a saved or manually chosen path. Strong and Likely reflect
file and folder clues, not a guarantee of compatibility. Review marks a
weak or ambiguous match. Choose Select to inspect alternatives. The
scanner can identify renamed Daybreak .me3 profiles through their package
paths, save or mod identifiers and redirector references. An unbranded
folder with regulation.bin, chr and action can appear as a manual option.
A generic mod folder alone does not establish which mod it contains.

The app rechecks saved paths at startup. If a file moves during use, Play co-op,
Check files and Compare setup trigger another search. Existing valid
choices are kept. Review the replacement and repeat the action. The
finder never moves your game files or starts a rediscovered copy itself.

Click Import ZIP to extract an archive into a new folder under Packages.
The app keeps the extracted files separate from the game. For 7z or RAR, extract
manually and select the files. ZIP limits include 32 GiB unpacked total,
16 GiB per file, 150,000 entries, standard Windows paths and 512 MiB
free space beyond the expected extraction. Keep a separate copy of each
download. Only open trusted packages and profiles. A DLL can run code.

When you click Install ME3, the app verifies the SHA-256 checksum before
extraction. It stops if the checksum is missing or incorrect. You can always select
an existing ME3 installation. The optional import, download, release
checks and desktop shortcut use Windows PowerShell.
If PowerShell is unavailable, you can still select files manually,
create shortcuts in File Explorer and launch the game.

Click Check for updates to query GitHub and Nexus Mods. Startup checks are off by
default. Detected versions come from file metadata, package tags or
filenames. They are estimates. Older versions can trigger warnings.
An unavailable release or unknown version requires a manual check.
Settings > Check Companion updates includes the launcher. It defaults to
Hakagi/Daybreak-Companion. Newer stable Windows builds from this repository
can be installed after confirmation in a new folder next to the old build.
The ZIP must match its GitHub SHA-256 digest and the product version must
match. The new EXE is never started automatically. Switch shortcuts manually.
Custom repositories only provide version checks. Checksums verify bytes,
not software safety. The build remains unsigned.
The app also recognizes newer DaybreakCompanion-v*-win64.zip filenames
in your Downloads folder and beside the EXE. It does not open them.

Click Diagnose to check the session and look for common errors in the
latest launch log. Use Support report to copy a summary or open a local text file with
status flags, versions, advice and the last comparison code, if available.
Review the report before sharing it.
The original Launch log may contain personal paths. Keep that file private.
No automatic diagnostic upload or direct Discord connection is included.

Saves & party
-------------
Choose Saves & party > Backup schedule. Every launch is the default.
Daily per profile takes the first automatic backup each local calendar
day per profile. Ask before launch offers Yes, No or Cancel. Manual only
skips automatic backups. Use Back up now whenever you need a copy.
The schedule applies to all profiles. INI backups remain enabled. Backup
storage reports logical bytes under Backups, including unfinished copies.
When a backup is due the app copies %APPDATA%\Nightreign, if present, including
every account. It checks file sizes and stops if copying fails. Custom
save locations need a separate backup. Keep an independent copy of your
saves before trying a new setup. Keep modded saves out of official play.

Click Back up now to create a manual backup. By default, the app keeps
all backups. If you set a limit under Retention, the app removes older
automatic backups for the active profile after a new backup succeeds. Windows is asked to recycle older
copies, which can be permanently removed if recycling is unavailable.
Manual and v1 snapshots are excluded. The restore menu lists the newest
600 completed snapshots. Click Open backups to see all folders. A .partial
folder means the copy did not finish.

Restoring a backup replaces the entire Nightreign save folder for all
accounts. Exit Steam and the game completely first. The app stages a checked copy and
keeps the previous folder in %APPDATA% with a timestamp and the suffix
-Nightreign-before-restore. If a cloud conflict appears, compare the dates
and contents before choosing which save to keep.

Party size is disabled when the INI has no supported player_count.
The app leaves the scaling and save extension settings alone.
Use Party size to choose a value from 1 to 6 and confirm the change.
Your installed mods determine which sizes work. Click Edit settings to
open nrsc_settings.ini in UTF-8. The app backs up the original
before writing an edit. Profiles that use the same INI share those edits.
With the game closed, you can manually copy a saved INI back beside nrsc.dll.

Settings and sharing
--------------------
Choose English, German (Deutsch), Arabic or Sorani Kurdish under Settings →
Language. Some technical dialogs in Arabic and Kurdish still use English.
You can choose a theme, toggle the animated banner, create a desktop
shortcut, change the title or minimize the app to the system tray. Click the tray icon to restore.
Playtime is a local estimate while the app can see the selected game.

Five named profiles remember separate selections and modes. The first
profile can also read an existing v1 setup. Profiles share one save location,
the total playtime and app preferences. These stay on the current PC.

Local data is under %LOCALAPPDATA%\DaybreakCompanion, including Backups,
SettingsBackups, Packages, local preferences, reports and last-launch.txt.
Logs & history lists the 30 most recent launch events and version estimates.
For rollback, close Companion and open your previous portable version.

Settings > Uninstall Companion opens a Windows PowerShell removal preview
after Companion exits. No selects just this EXE, matching shortcut and
unchanged distribution files. Yes also includes recognized local settings,
reports, INI and save backups (including manual ones), imported packages
and unchanged generated profiles found through saved paths. Check the list.
Full cleanup applies to all profiles and copies sharing those folders.
Entire listed folders are removed. Make an independent backup elsewhere.
Removal asks Windows to recycle items. Recovery is not guaranteed.
Cancel leaves the files alone. Active saves, original external mods and
game files, external INI edits, separate downloads, modified or untracked
files and other portable copies are outside the cleanup scope.

If the EXE disappears, check your antivirus quarantine history. On Windows
open Windows Security > Protection history. Keep protection enabled. Report
the detection name, release number and source. Do not whitelist the program
or restore a flagged EXE while the cause is unknown. Never post private
paths or raw logs. Verify downloads against the published SHA-256 values.

Share this original ZIP, including the license and source. Leave your
personal settings, saves, logs and generated profiles on your own PC.
No game, mod files, third-party DLLs or accounts are bundled. This
combination is unofficial. Test the Windows launcher, update checks and a joined
expedition with your own files before a public release.

Daybreak      https://www.nexusmods.com/eldenringnightreign/mods/578
Seamless      https://www.nexusmods.com/eldenringnightreign/mods/3
Mod Engine 3  https://github.com/garyttierney/me3/releases

Report a bug opens a public GitHub form. Nothing is attached automatically.
Remove personal details before submitting.
