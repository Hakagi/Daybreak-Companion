#!/usr/bin/env bash
# Run from a clean repository root, with PyInstaller, squashfs-tools and Xvfb.
set -euo pipefail
export ARCH=x86_64
test "$(uname -m)" = "$ARCH"
img=DaybreakCompanion-x86_64.AppImage
mkdir -p AppDir/usr/bin
python3 -m PyInstaller --clean --noconfirm --onedir --name daybreak linux/desktop.py
cp -a dist/daybreak AppDir/usr/bin/
cp LICENSE.txt AppDir/
cp docs/favicon.svg AppDir/daybreak.svg
ln -s daybreak.svg AppDir/.DirIcon
cat > AppDir/AppRun <<'RUN'
#!/bin/sh
here=$(dirname "$(readlink -f "$0")")
exec "$here/usr/bin/daybreak/daybreak" "$@"
RUN
chmod 755 AppDir/AppRun
cat > AppDir/daybreak.desktop <<'DESKTOP'
[Desktop Entry]
Name=Daybreak Companion (Linux Preview)
Type=Application
Exec=AppRun
Icon=daybreak
Terminal=false
Categories=Utility;Game;
DESKTOP
curl --retry 3 -fsSL https://github.com/AppImage/type2-runtime/releases/download/continuous/runtime-x86_64 -o runtime
echo "617aa77314d57c8b8e4fae9c3f0b35af7b30d5529cb69e98f64f92510ed98a46  runtime" | sha256sum -c -
mksquashfs AppDir desktop.squashfs -noappend -all-root -comp gzip -no-progress
cat runtime desktop.squashfs > "$img"
chmod +x "$img"
test "$(od -An -t x1 -j8 -N3 "$img" | tr -d ' ')" = 414902
# Use extract-and-run on hosted runners where FUSE is unavailable.
HOME="$(mktemp -d)" timeout 60 xvfb-run -a "./$img" --appimage-extract-and-run --smoke-test | grep -F 'Desktop smoke test passed'
