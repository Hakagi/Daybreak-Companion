"""Local, user-initiated Nightreign backups for Linux. No restore or deletion."""
import os
import secrets
import shutil
import stat
from datetime import datetime, timezone
from pathlib import Path
from zipfile import ZipFile, ZIP_DEFLATED

_DIR = os.O_DIRECTORY | os.O_NOFOLLOW | os.O_RDONLY


def _identity(info):
    return info.st_dev, info.st_ino


def _stamp(info):
    return _identity(info), info.st_size, info.st_mtime_ns, info.st_ctime_ns


def _directory(path, *, avoid=None):
    """Open each component without following links, even during creation."""
    fd = os.open('/', _DIR)
    try:
        for part in path.parts[1:]:
            if avoid is not None:
                try:
                    os.mkdir(part, 0o700, dir_fd=fd)
                except FileExistsError:
                    pass
            new = os.open(part, _DIR, dir_fd=fd)
            os.close(fd)
            fd = new
            if _identity(os.fstat(fd)) == avoid:
                raise ValueError("Backups must be outside the save folder.")
        return fd
    except BaseException:
        os.close(fd)
        raise


def _scan(fd, prefix, entries, seen):
    folder = os.fstat(fd)
    if _identity(folder) in seen:
        raise ValueError("Repeated directory in save tree.")
    seen.add(_identity(folder))
    entries[prefix] = _stamp(folder)
    for name in sorted(os.listdir(fd)):
        if '\\' in name or any(ord(c) < 32 for c in name):
            raise ValueError("Unsafe archive entry name.")
        name.encode("utf-8")
        entry = prefix + name
        info = os.stat(name, dir_fd=fd, follow_symlinks=False)
        if stat.S_ISDIR(info.st_mode):
            child = os.open(name, _DIR, dir_fd=fd)
            try:
                yield from _scan(child, entry + '/', entries, seen)
            finally:
                os.close(child)
        elif stat.S_ISREG(info.st_mode):
            entries[entry] = _stamp(info)
            yield fd, name, entry, info
        else:
            raise ValueError("Symlinks and special files are unsafe in the save folder.")


def _write(source, stream):
    before = {}
    with ZipFile(stream, 'w', compression=ZIP_DEFLATED) as archive:
        for parent, name, entry, original in _scan(source, 'Nightreign/', before, set()):
            fd = os.open(name, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK, dir_fd=parent)
            with os.fdopen(fd, 'rb') as src:
                if _stamp(os.fstat(fd)) != _stamp(original):
                    raise OSError("Save changed before copying. Close the game and retry.")
                with archive.open(entry, 'w', force_zip64=True) as dest:
                    shutil.copyfileobj(src, dest, length=1024 * 1024)
                if _stamp(os.fstat(fd)) != _stamp(original):
                    raise OSError("Save changed while copying. Close the game and retry.")
        if not archive.namelist():
            raise ValueError("No files in the Nightreign folder.")
    stream.flush()
    os.fsync(stream.fileno())
    with ZipFile(stream) as archive:
        if archive.testzip() is not None:
            raise OSError("Backup failed its integrity check.")
    after = {}
    for _ in _scan(source, 'Nightreign/', after, set()):
        pass
    if before != after:
        raise OSError("Save folder changed during backup. Close the game and retry.")


def backup(saves: Path, destination: Path) -> Path:
    """Create a private, CRC-checked ZIP and return its path. Close the game first."""
    saves = Path(saves).expanduser().absolute()
    destination = Path(destination).expanduser().absolute()
    if '..' in saves.parts or '..' in destination.parts:
        raise ValueError("Use paths without '..'.")
    if saves.name.casefold() != 'nightreign':
        raise ValueError("Select the Nightreign save directory.")
    if destination.is_relative_to(saves):
        raise ValueError("Backups must be outside the save folder.")
    source = _directory(saves)
    try:
        out = _directory(destination, avoid=_identity(os.fstat(source)))
        try:
            stamp = datetime.now(timezone.utc).strftime('%Y%m%dT%H%M%SZ')
            final = f'Nightreign-{stamp}-{secrets.token_hex(6)}.zip'
            temp = '.' + final + '.partial'
            fd = os.open(temp, os.O_CREAT | os.O_EXCL | os.O_RDWR, 0o600, dir_fd=out)
            try:
                with os.fdopen(fd, 'w+b') as stream:
                    _write(source, stream)
                # A hard link publishes a complete file without replacing any existing path.
                os.link(temp, final, src_dir_fd=out, dst_dir_fd=out, follow_symlinks=False)
            finally:
                os.unlink(temp, dir_fd=out)
            return destination / final
        finally:
            os.close(out)
    finally:
        os.close(source)
