"""Read-only Steam and Proton discovery for the Nightreign Linux preview."""

import os
import re
from pathlib import Path

APP_ID = "2622380"
EXE = "nightreign.exe"
STEAM_ROOTS = (
    ".local/share/Steam", ".steam/steam", ".steam/root", ".steam/debian-installation",
    ".var/app/com.valvesoftware.Steam/.local/share/Steam",
    ".var/app/com.valvesoftware.Steam/.steam/steam",
)


def _pairs(path):
    """Extract quoted KeyValues pairs from Steam's local configuration."""
    try:
        if not path.is_file():
            return
        with path.open("rb") as stream:
            text = stream.read(4 * 1024 * 1024).decode("utf-8-sig", "replace")
    except OSError:
        return
    for key, value in re.findall(r'"([^"\r\n]+)"[ \t]+"((?:[^"\\\r\n]|\\.)*)"', text):
        value = re.sub(r'\\(["\\])', r'\1', value)
        if "\0" not in value:
            yield key.casefold(), value


def _children(folder):
    try:
        return sorted(folder.iterdir(), key=lambda p: p.name)
    except OSError:
        return []


def _games(root, depth):
    """Check game folders without following recursive symlinks."""
    if root.is_file():
        if root.name.casefold() == EXE:
            yield root
        return
    for child in _children(root):
        try:
            name = child.name.casefold()
            if name == EXE and child.is_file():
                yield child
            elif depth and not child.is_symlink() and child.is_dir():
                if name == "game" or "nightreign" in name or "elden ring" in name:
                    yield from _games(child, depth - 1)
        except OSError:
            continue


def _libraries(root):
    if root.name.casefold() == "steamapps":
        root = root.parent
    yield root / "steamapps"
    for subdir in ("steamapps", "config"):
        for key, value in _pairs(root / subdir / "libraryfolders.vdf"):
            path = Path(value)
            if (key == "path" or key.isdecimal()) and path.is_absolute():
                yield path / "steamapps"


def _library_games(apps):
    common = apps / "common"
    names = {"ELDEN RING NIGHTREIGN"}
    for key, value in _pairs(apps / f"appmanifest_{APP_ID}.acf"):
        if key == "installdir" and value not in ("", ".", "..") and Path(value).name == value:
            names.add(value)
    for folder in _children(common):
        if folder.name in names or "nightreign" in folder.name.casefold():
            yield from _games(folder, 3)


def _record(game, apps):
    prefix = saves = ""
    if apps is not None:
        candidate = apps / "compatdata" / APP_ID / "pfx"
        if candidate.is_dir():
            prefix = str(candidate)
            roaming = candidate / "drive_c/users/steamuser/AppData/Roaming"
            for folder in _children(roaming):
                if folder.name.casefold() == "nightreign" and folder.is_dir() and not folder.is_symlink():
                    saves = str(folder)
                    break
    return {"game": str(game), "prefix": prefix, "saves": saves}


def discover(home: Path, extra: list[Path]) -> list[dict[str, str]]:
    """Accept Steam roots, steamapps, game directories or executables as extras.

    Only pair game and save paths from the same library. Missing paths are
    represented by empty strings. No Steam client or game is started.
    """
    roots = [home / subdir for subdir in STEAM_ROOTS]
    manual = [Path(p).expanduser().absolute() for p in extra]
    libraries = set()
    results = {}
    for root in roots + manual:
        for apps in _libraries(root):
            try:
                if not apps.is_dir() or (apps := apps.resolve()) in libraries:
                    continue
                libraries.add(apps)
                for game in _library_games(apps):
                    results.setdefault(game.resolve(), _record(game, apps))
            except (OSError, RuntimeError):
                continue
    for root in manual:
        try:
            for game in _games(root, 4):
                apps = next((p for p in game.parents if p.name.casefold() == "steamapps"), None)
                results.setdefault(game.resolve(), _record(game, apps))
        except (OSError, RuntimeError):
            continue
    return list(results.values())
