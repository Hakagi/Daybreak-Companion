"""Daybreak Companion Linux preview. Offline, no game launch."""
import argparse
import report_bug
import json
from pathlib import Path
import sys
from zipfile import BadZipFile

if sys.version_info < (3, 11) or not sys.platform.startswith("linux"):
    sys.exit("Use Python 3.11 or newer on Linux.")
from discovery import discover
from backup import backup
from profile_export import export

VERSION = "3.0.0-linux.preview.3"


def show(rows):
    if not rows:
        print("No game found. Add the game folder or nightreign.exe manually.")
    for i, row in enumerate(rows, 1):
        print(f"\n[{i}] {ascii(row['game'])}")
        for name in ("prefix", "saves"):
            print(f"    {name.title()}: {ascii(row[name]) if row[name] else 'Not detected'}")


def ask(label):
    value = input(label + " > ").strip()
    if not value:
        raise ValueError("No path entered.")
    return Path(value).expanduser()


def menu():
    print("DAYBREAK COMPANION  /  Linux preview 3\nSetup tools only. Game launch and multiplayer are untested.")
    extra = []
    rows = discover(Path.home(), extra)
    show(rows)
    while True:
        print("\n1  Add game or Steam library    2  Back up saves")
        print("3  Export MMV profile           4  Rescan    5  Report a bug    Q  Quit")
        action = input("> ").strip().lower()
        try:
            if action in ("q", "quit"):
                return
            if action == "5":
                report()
            elif action in ("1", "4"):
                if action == "1":
                    path = ask("Steam library, game folder or nightreign.exe")
                    if not path.exists():
                        raise ValueError("Path does not exist.")
                    extra.append(path)
                rows = discover(Path.home(), extra)
                show(rows)
            elif action == "2":
                print("Close the game first. A ZIP includes all accounts in this save folder.")
                choice = input("Game number or Enter to specify the save directory > ").strip()
                if choice:
                    index = int(choice)
                    if not 1 <= index <= len(rows) or not rows[index-1]["saves"]:
                        raise ValueError("No matching saves. Use manual selection.")
                    source = Path(rows[index-1]["saves"])
                else:
                    source = ask("Nightreign save directory")
                out = ask("Backup destination folder")
                print(f"Copy {ascii(str(source))} to a new ZIP in {ascii(str(out))}")
                if input("Continue? [y/N] ").strip().lower() == "y":
                    print("Backup verified:", ascii(str(backup(source, out))))
            elif action == "3":
                print("Experimental MMV only. Skips extra DLLs and the original save override.")
                folder = ask("Mod folder containing regulation.bin")
                dll = ask("Trusted nrsc.dll file")
                path = ask("New .me3 path outside the mod folder")
                print("Profile written:", ascii(str(export(folder, dll, path))))
            else:
                print("Choose 1, 2, 3, 4, 5 or Q.")
        except (ValueError, OSError, RuntimeError, BadZipFile) as exc:
            print("Action stopped:", ascii(str(exc)))


def report():
    print("Public issue form. Redact personal details before posting.")
    print(report_bug.URL)
    report_bug.open_form()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--version", action="version", version=VERSION)
    sub = parser.add_subparsers(dest="cmd")
    sub.add_parser("report", help="Open the Linux issue form in your browser")
    scan = sub.add_parser("scan", help="Read-only Steam and Proton discovery")
    scan.add_argument("paths", nargs="*", type=Path)
    scan.add_argument("--json", action="store_true", help="Includes local paths. Keep private.")
    for cmd, fields, help_text in [
        ("backup", ["saves", "destination"], "Close the game first. Create a new local ZIP."),
        ("export", ["folder", "dll", "output"], "Write a new experimental MMV .me3 profile.")]:
        child = sub.add_parser(cmd, help=help_text)
        for field in fields:
            child.add_argument(field, type=Path)
    args = parser.parse_args()
    if args.cmd == "report":
        report()
    elif args.cmd == "scan":
        rows = discover(Path.home(), args.paths)
        if args.json:
            print(json.dumps(rows, indent=2))
        else:
            show(rows)
    elif args.cmd == "backup":
        print(ascii(str(backup(args.saves, args.destination))))
    elif args.cmd == "export":
        print(ascii(str(export(args.folder, args.dll, args.output))))
    elif sys.stdin.isatty():
        menu()
    else:
        parser.print_help()


if __name__ == "__main__":
    try:
        main()
    except (KeyboardInterrupt, EOFError):
        sys.exit(130)
    except (ValueError, OSError, RuntimeError, BadZipFile) as exc:
        sys.exit("Stopped: " + ascii(str(exc)))
