#!/bin/sh
set -eu
python3 embed.py
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
gcc -pthread -O1 -ffunction-sections -fdata-sections -fshort-wchar -fsanitize=address,undefined -fno-omit-frame-pointer test.c -Wl,--gc-sections -o "$dir/tests"
cd "$dir"
ASAN_OPTIONS=detect_leaks=0 ./tests
python3 - <<'PY'
import tomllib, pathlib
p=next(pathlib.Path("E:/Daybreak").glob("DB-Companion-MMV-*.me3"))
full=tomllib.loads(pathlib.Path("full.me3").read_text())
mmv=tomllib.loads(p.read_text())
assert full['savefile']=='NR0000.db2' and len(full['natives'])==2
assert len(mmv['natives'])==1 and mmv['packages'][0]['path']=='E:/Daybreak/mod'
for f in ("fps-full.me3","fps-mmv.me3"):
    parsed=tomllib.loads(pathlib.Path(f).read_text())
    assert parsed["natives"][-1]=={"path":"E:/Daybreak/limit.dll"} and not parsed["start_online"]
for profile in (full,mmv):
    assert not profile['start_online'] and profile['natives'][0]['load_early']
    assert profile['natives'][0]['path'].endswith('/SeamlessCoop/nrsc.dll')
    print(profile)
PY
