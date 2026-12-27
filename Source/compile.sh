#!/bin/sh
set -eu
python3 embed.py
gcc -Wall -Wextra -mabi=ms -maccumulate-outgoing-args -fshort-wchar -ffreestanding -fno-builtin -Os -fpie -mno-red-zone -fno-asynchronous-unwind-tables -fno-stack-protector -fno-ident -fcf-protection=none -fno-jump-tables -fno-merge-constants -S main.c -o main.s
grep -E '^[[:space:]]*\.section' main.s | sort -u
sed -E 's/^[[:space:]]*\.section[[:space:]]+\.rodata.*/.section .rdata,"a"/' main.s > win.s
gcc -c win.s -o win.o
python3 - <<'PY'
import re, subprocess
used=set(x.split()[-1] for x in subprocess.check_output(['nm','-u','win.o']).decode().splitlines())
apis={f:d for d,f in re.findall(r'^API\((\w+),[^,]+,(\w+),',open('win.h').read(),re.M)}
print("Unknown symbols:", used-apis.keys())
open('imports.def','w').write("IMPORTS\n"+''.join('  '+apis[k]+'.'+k+'\n' for k in sorted(used)))
PY
linkapp() { ld -mi386pep --subsystem windows:6.01 --stack 8388608,4194304 --no-insert-timestamp --dynamicbase --nxcompat --high-entropy-va -e entry -s win.o imports.def "$@" -o DaybreakCompanion.exe; }
linkapp
python3 resource.py
gcc -c resource.s -o resource.o
linkapp resource.o
objdump -p DaybreakCompanion.exe | grep -q 'Resource Directory'
