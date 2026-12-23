#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 Ronny Krueger
# Baut den Windows-Installer build/release/AmiDevIDE-Setup-<version>.exe.
# In der Git-Bash, nach "cmake --build build" (INSTALL.md), mit dem Qt- und
# MinGW-bin im PATH.
#   ISCC        Inno-Setup-Compiler (Vorgabe: C:\Program Files\Inno Setup)
#   QT_LICENSE  Lizenztexte von Qt (Vorgabe: C:\Qt\Licenses\LICENSE)
set -eu
cd "$(dirname "$0")/../.."
ISCC=${ISCC:-"/c/Program Files/Inno Setup/ISCC.exe"}
QT_LICENSE=${QT_LICENSE:-/c/Qt/Licenses/LICENSE}
VERSION=$(sed -n 's/^#define AMIGAIDE_VERSION_STRING *"\([^"]*\)".*/\1/p' ide/core/include/aide/aide_version.h)
[ -n "$VERSION" ] || { echo "Version nicht gefunden" >&2; exit 1; }
[ -f "$ISCC" ] || { echo "ISCC nicht gefunden: $ISCC" >&2; exit 1; }
MINGW=$(dirname "$(dirname "$(command -v g++)")")

S=build/setup
rm -rf "$S"
mkdir -p "$S/gui" "$S/licenses" build/release
cp build/ide/amigaide.exe "$S/gui/"
cp ide/qt/icons/amigaide.ico "$S/"
cp LICENSE "$S/licenses/LICENSE.txt"
cp THIRD_PARTY_NOTICES.md "$S/licenses/THIRD-PARTY-NOTICES.txt"
cp "$QT_LICENSE" "$S/licenses/Qt-LICENSE.txt"
cp "$MINGW/licenses/gcc/COPYING3" "$S/licenses/GCC-COPYING3.txt"
cp "$MINGW/licenses/gcc/COPYING.RUNTIME" "$S/licenses/GCC-COPYING.RUNTIME.txt"
# Widgets zeichnen ohne OpenGL/Direct3D-Compiler: spart etwa 25 MB
windeployqt --release --no-translations --no-opengl-sw --no-system-d3d-compiler \
    "$S/gui/amigaide.exe" >/dev/null

"$ISCC" -q "-dAppVer=$VERSION" "-dStage=$(cygpath -w "$PWD/$S")" \
    "-o$(cygpath -w "$PWD/build/release")" "$(cygpath -w "$PWD/install/windows/AmiDevIDE.iss")"
ls -l "build/release/AmiDevIDE-Setup-$VERSION.exe"
