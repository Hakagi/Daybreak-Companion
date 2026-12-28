"""Build the portable Linux archive deterministically, without downloads."""
from pathlib import Path
from zipfile import ZipFile, ZipInfo

here = Path(__file__).resolve().parent
target = Path.cwd() / "DaybreakCompanion-linux-preview.pyz"
with ZipFile(target, "x") as z:
    for name in ("__main__.py", "backup.py", "report_bug.py", "discovery.py", "profile_export.py"):
        z.writestr(ZipInfo(name), (here / name).read_bytes())
    z.writestr(ZipInfo("LICENSE.txt"), (here.parent / "LICENSE.txt").read_bytes())
