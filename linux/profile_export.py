"""Export a new local MMV-style profile for native Linux ME3. Never start ME3."""
import json
import os
from pathlib import Path
import tomllib


def _relative(path: Path, root: Path) -> str:
    value = os.path.relpath(path, root)
    if any(ord(c) < 32 or c in '\\\x7f' for c in value):
        raise ValueError("Unsupported control character or backslash in a mod path.")
    value.encode("utf-8")
    return json.dumps(value, ensure_ascii=False)


def export(folder: Path, dll: Path, output: Path) -> Path:
    """Publish a complete v1 profile without replacing any file or symlink."""
    folder = folder.expanduser().resolve(strict=True)
    dll = dll.expanduser()
    output = output.expanduser()
    root = output.parent.resolve(strict=True)
    target = root / output.name
    if target.suffix != ".me3" or target.is_relative_to(folder):
        raise ValueError("Choose a new .me3 file outside the mod folder.")
    if dll.name.casefold() != "nrsc.dll":
        raise ValueError("Choose the Seamless Co-op nrsc.dll file.")
    # Preserve the DLL name and its adjacent settings even if it is a symlink.
    dll = dll.parent.resolve(strict=True) / dll.name
    for source in (folder / "regulation.bin", dll):
        if not source.is_file() or not source.stat().st_size:
            raise ValueError(f"Missing or empty file: {source.name}")
    if (folder / "nightreign.exe").exists():
        raise ValueError("Choose the mod folder, not the game installation.")
    profile = f'''profileVersion = "v1"
start_online = false

[[supports]]
game = "nightreign"

[[packages]]
path = {_relative(folder, root)}

[[natives]]
path = {_relative(dll, root)}
load_early = true
'''
    tomllib.loads(profile)
    # Exclusive creation works on removable drives without hard-link support.
    # Only clean up a failed write if the path still points to our file.
    fd = os.open(target, os.O_WRONLY | os.O_CREAT | os.O_EXCL, 0o600)
    with os.fdopen(fd, "wb") as stream:
        identity = os.fstat(stream.fileno())
        try:
            stream.write(profile.encode("utf-8"))
            stream.flush()
            os.fsync(stream.fileno())
        except OSError:
            if os.path.samestat(identity, target.lstat()):
                target.unlink()
            raise
    return target
