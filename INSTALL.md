# Installation — AmiDevIDE

> Alles, was nicht aus dem Code dieses Repositorys oder einer geprüften
> Download-Adresse abgeleitet werden konnte, ist mit **(ungeprüft)** markiert.
> Stand der geprüften URLs: September 2026.

AmiDevIDE ist eine AmigaOS/m68k-Entwicklungsumgebung: vbcc (C), vasm,
vlink, ACE BASIC, die zugehörigen SDKs, eine IDE (Qt 6 auf dem Host, MUI
nativ auf dem Amiga) und ein FS-UAE-Runner.

**Dieses Repository enthält keine Software Dritter.** Compiler, Assembler,
Linker, NDK, MUI, MCCs, ACE BASIC, Kickstart-ROMs und Workbench-Images werden
entweder vom Bootstrap aus den offiziellen Quellen geladen oder müssen von dir
selbst beschafft werden. Diese Anleitung sagt für jedes Teil: *was*, *woher*,
*wohin* und *in welcher Form*.

| Host | Status |
|---|---|
| macOS | vollständig verifiziert, inkl. Bootstrap aus leerem Baum |
| Linux | baut alles aus dem Quelltext, **nicht end-to-end getestet** |
| Windows (Qt/MinGW) | Qt-IDE, Tests und Toolchain-Bootstrap (offline aus `var/downloads/`) verifiziert; `acd-doctor` sauber |
| AmigaOS 3.x nativ | nur die Compile-Regeln sind (auf dem Host) geprüft; Link, `makedir`/`delete` und die Assigns brauchen einen echten Amiga |

Auf Linux und Windows ist `acd-doctor` (siehe unten) das Werkzeug, um
herauszufinden, ob etwas fehlt.

---

## 1. Überblick: was woher kommt

| Komponente | Version (Lock) | Quelle | Wie es ins System kommt | Ziel |
|---|---|---|---|---|
| vasm | 2.0f | `http://sun.hasenbraten.de/vasm/index.php?view=srcrel` (Archiv beim Autor per Mail anfragen, seit 11/2026 kein öffentlicher Download) | **manuell** nach `var/downloads/vasm.tar.gz`, dann automatisch, aus Quelltext gebaut | `toolchain/bin/vasmm68k_mot`, `vobjdump` |
| vlink | 0.18a | `http://sun.hasenbraten.de/vlink/index.php?view=srcrel` (Archiv beim Autor per Mail anfragen, seit 11/2026 kein öffentlicher Download) | **manuell** nach `var/downloads/vlink.tar.gz`, dann automatisch, aus Quelltext gebaut | `toolchain/bin/vlink` |
| vbcc | Stand 10.01.2026 (0.9i pre) oder 0.9hP2, wenn vorhanden | `http://www.ibaug.de/vbcc/vbcc.tar.gz` | automatisch, aus Quelltext gebaut | `toolchain/bin/{vc,vbccm68k,vprof,dtgen}` |
| vbcc-Target m68k-amigaos | 2022-05-22 | `https://aminet.net/dev/c/vbcc_target_m68k-amiga.lha` | automatisch, entpackt (vorgebaute m68k-Runtime) | `toolchain/targets/m68k-amigaos/{include,lib}` |
| NDK 3.2 (Release 4) | R4 | `https://aminet.net/dev/misc/NDK3.2.lha` | automatisch, entpackt | `toolchain/sdk/NDK_3.2/` |
| MUI 3.8 Developer | 3.8 | `https://aminet.net/dev/mui/mui38dev.lha` | automatisch, entpackt | `toolchain/sdk/MUI_3.8/` |
| ACE BASIC | 3.0.1 (fest) | `https://github.com/mdbergmann/ACEBasic/archive/refs/tags/3.0.1.tar.gz` | automatisch, entpackt nach `var/src/acebasic/`, mit `compilers/acebasic/patches/` gepatcht, aus Quelltext gebaut (§4) | `toolchain/bin/{ace,yap,bas}`, `toolchain/sdk/ACE/` |
| MCC NList | 0.128 | `https://github.com/amiga-mui/nlist/releases/download/0.128/MCC_NList-0.128.lha` | automatisch, entpackt (nur `Developer/C/include`, `Developer/Autodocs`) | `toolchain/sdk/MCC/` |
| MCC TextEditor | 15.56 | `https://github.com/amiga-mui/texteditor/releases/download/15.56/MCC_TextEditor-15.56.lha` | automatisch, entpackt, mit NList zusammengeführt | `toolchain/sdk/MCC/` |
| ReqTools Developer | 2.9 | `https://aminet.net/util/libs/ReqToolsDev.lha` | automatisch, entpackt (`include`, `fd`, `doc`) | `toolchain/sdk/reqtools/` |
| regex.library (Ranieri) | 5.1 | `https://aminet.net/util/libs/regex_ranieri.lha` | automatisch, entpackt (`SASCinclude` → `include`, `fd`, `Docs`) | `toolchain/sdk/regex/` |
| AmiSSL v6 SDK | 6.2 | `https://aminet.net/util/libs/AmiSSL-v6-SDK.lha` | automatisch, entpackt (`Developer/` ohne Beispiele und OS4-Libs) | `toolchain/sdk/AmiSSL-v6/` |
| vbcc PosixLib | 3.0 | `https://aminet.net/dev/c/vbcc_PosixLib.lha` | automatisch, entpackt (`include`, `AmigaOS3/posix.lib`) | `toolchain/sdk/PosixLib/` |
| SQLite 3 (Amiga) | 3.34.0.a | `https://aminet.net/biz/dbase/sqlite-3.34.0.a-amiga.lha` | automatisch geladen und von `acd-sqlite` mit vbcc gebaut (die beiliegende `libsqlite3.a` ist mit gcc gebaut und wird nicht verwendet); braucht `tclsh` | `toolchain/sdk/SQLite3/` (`include/sqlite3.h`, `lib/sqlite3.lib`) |
| Roadshow SDK | 1.8 | `https://www.amigafuture.de/app.php/dlext/details?df_id=3658` (Download-Formular) | **manuell** nach `var/downloads/` legen, dann automatisch entpackt; fehlt es, nur eine Warnung (§5) | `toolchain/sdk/Roadshow/` |
| E-VO (Amiga E), optional | 3.10.0 | `https://aminet.net/dev/e/evo.lha` | nur mit dem eigenen Ziel `acd-evo`, entpackt (§4a) | `toolchain/sdk/EVO/` |
| vamos (amitools), optional | – | `pipx install 'amitools[vamos]'` | **manuell**, führt E-VO auf dem Host aus (§4a) | Benutzerinstallation |
| Kickstart-ROM, Workbench-HDF | – | **nur du selbst** (z. B. Amiga Forever) | **manuell** (§7) | `var/emu/...` |
| FS-UAE | – | `https://fs-uae.net/download/` | manuell, optional | Systeminstallation |
| Qt 6 | 6.12.1 auf macOS verifiziert | `https://www.qt.io/download-qt-installer-oss` oder Paketmanager | manuell, nur für die IDE | beliebig, per `CMAKE_PREFIX_PATH` |

Versionen und SHA-256 der automatisch geladenen Archive stehen in
`bootstrap/sources.lock.json`. Die Quelldefinitionen stehen in
`bootstrap/sources.toml`.

### Lizenzen der geladenen Teile (Kurzfassung)

- **vbcc** (© Volker Barthelmann), **vasm** (© Volker Barthelmann, Frank
  Wille), **vlink** (© Frank Wille): Archive dürfen *unverändert*
  weitergegeben und *nicht-kommerziell* genutzt werden; kommerzielle Nutzung
  ist erlaubt, wenn Ziel m68k/AmigaOS ist. Sonst schriftliche Zustimmung
  nötig. (Wortlaut in `doc/vbcc.texi`, `doc/vasm.texi`, `vlink.texi` der
  Quellarchive.)
- **NDK 3.2**: © Hyperion Entertainment CVBA, über Aminet verteilt.
- **MUI 3.8 Developer**: © 1992–97 Stefan Stuntz; frei weitergebbar, solange
  die Copyrights erhalten bleiben, nicht gewinnorientiert verkaufbar.
- **MCC NList, MCC TextEditor**: LGPL 2.1 (amiga-mui-Projekt).
- **ReqTools 2.9**: © 1991–94 Nico François, 1995–97 Magnus Holmgren;
  frei weitergebbar.
- **ACE BASIC**: GPL (Original 1998 GPL v2 von David Benn; das aktuelle
  Upstream-Repository `mdbergmann/ACEBasic` enthält seit 06/2026 eine GPL-v3-`LICENSE`).
- **Kickstart/Workbench**: urheberrechtlich geschützt, **niemals** weitergeben.

Deshalb liegt nichts davon im Repository und `toolchain/` sowie `var/` sind
in `.gitignore` eingetragen.

---

## 2. Verzeichnislayout (was der Bootstrap erzeugt)

```
AmiDevIDE/
├── bootstrap/            Python-Skripte (im Repo)
├── templates/            Vorlagen für generierte Dateien (im Repo)
├── ide/                  IDE-Quelltext (im Repo)
├── compilers/acebasic/   nur die ACE-Patches (im Repo), siehe §4
├── emulator/             FS-UAE-Runner (im Repo)
│
├── var/                  GENERIERT, gitignored   (überschreibbar: ACD_VAR)
│   ├── downloads/        Original-Archive, unverändert (nicht entpacken!)
│   │   ├── vasm.tar.gz
│   │   ├── vlink.tar.gz
│   │   ├── vbcc.tar.gz
│   │   ├── vbcc_target_m68k-amigaos.lha
│   │   ├── NDK3.2.lha
│   │   ├── mui38dev.lha
│   │   └── ACEBasic-3.0.1.tar.gz
│   ├── src/{vbcc,vasm,vlink}/   entpackte Quellen, hier wird gebaut
│   ├── src/acebasic/     ACE 3.0.1 + Patches, als Git-Repository (Tag `upstream`)
│   ├── stage/            Zwischenablage beim Entpacken
│   └── emu/
│       ├── kickstarts/   amiga-os-310-a1200.rom   (DU lieferst)
│       ├── hdf/          workbench-311.hdf        (DU lieferst)
│       └── adf/          *.adf, optional          (DU lieferst)
│
└── toolchain/            GENERIERT, gitignored — das ist $VBCC  (überschreibbar: ACD_TOOLCHAIN)
    ├── bin/              vc vbccm68k vasmm68k_mot vlink vobjdump vprof dtgen
    │                     ace yap bas   amigaide (+ AmigaIDE.app auf macOS)
    ├── config/           aos68k aos68km aos68kr vc.config ace68k
    ├── targets/m68k-amigaos/{include,lib}
    ├── sdk/
    │   ├── NDK_3.2/      Include_H Include_I lib FD SFD Autodocs …
    │   ├── MUI_3.8/      Developer/{C/Include,FD,Autodocs,…}
    │   ├── ACE/          lib bmaps include icons submods quickref.txt
    │   ├── MCC/          Developer/{C/include/mui,Autodocs/MCC}   (NList + TextEditor)
    │   ├── reqtools/     include fd doc
    │   └── Roadshow/ SQLite3/ PosixLib/   (Roadshow: Archiv von Hand, §5; SQLite3: acd-sqlite)
    ├── fs-uae/development.fs-uae
    ├── project-template/ Makefile*
    ├── shared/           wird in FS-UAE als SHARED: gemountet
    ├── setenv.sh
    └── setenv.ps1
```

Beide Wurzeln lassen sich per CMake verschieben:
`-DACD_TOOLCHAIN_PREFIX=/pfad` und `-DACD_VAR_DIR=/pfad`
(bzw. Umgebungsvariablen `ACD_TOOLCHAIN` / `ACD_VAR` beim direkten Aufruf der
Python-Skripte).

---

## 3. Host-Voraussetzungen

Gemeinsam für alle Hosts (aus `CMakeLists.txt` und `bootstrap/` abgeleitet):

| Werkzeug | Mindestversion | Wofür |
|---|---|---|
| Python | **3.11** (wegen `tomllib`; CMake prüft `Python3 3.11`) | Bootstrap |
| CMake | **3.21** | Superbuild |
| C-Compiler (`cc`, `gcc` oder `clang`) | C99 | vbcc, vasm, vlink, ACE |
| GNU make (`gmake` oder `make`) | – | alle Makefiles |
| LHA-Entpacker: `lha`, `lhasa`, `7z`, `7zz` **oder** `pip3 install lhafile` | – | `.lha`-Archive |
| `curl` oder `wget` | – | Fallback, falls Pythons TLS keine CA-Liste hat |
| `git` | – | Clone; **Pflicht** für das Einspielen der ACE-Patches (`git am`) |
| `tclsh` (Tcl 8.5+) | – | optional: erzeugt die SQLite-Amalgamation für `acd-sqlite`; fehlt es, wird SQLite3 mit einer Warnung übersprungen |
| C++20-Compiler + Qt 6 (Widgets, Concurrent, Test) | Qt 6.12.1 verifiziert | nur für die Qt-IDE und die Tests |
| FS-UAE | – | optional, zum Testen im Emulator |

### macOS (verifiziert)

```sh
xcode-select --install                 # clang, make, git (tclsh ist bei macOS dabei)
brew install cmake python@3.12 lhasa   # oder: pip3 install lhafile
pip3 install certifi                   # optional: TLS-CA für python.org-Pythons
```

Qt 6 über den Online-Installer (`https://www.qt.io/download-qt-installer-oss`),
z. B. nach `~/Qt/6.12.1/macos`, oder `brew install qt` (ungeprüft).
FS-UAE: `https://fs-uae.net/download/` → `FS-UAE.app` nach `/Applications`.

### Linux (nicht end-to-end getestet)

Debian/Ubuntu (Paketnamen ungeprüft):

```sh
sudo apt install build-essential cmake python3 git lhasa curl tcl \
                 qt6-base-dev libgl1-mesa-dev fs-uae
```

Fedora (Paketnamen ungeprüft):

```sh
sudo dnf install gcc gcc-c++ make cmake python3 git lhasa curl tcl qt6-qtbase-devel fs-uae
```

Python muss ≥ 3.11 sein (`python3 --version`). FS-UAE wird unter
`/usr/bin/fs-uae`, `/usr/local/bin/fs-uae`, `/snap/bin/fs-uae` oder im `PATH`
gesucht.

### Windows (Qt-IDE und Toolchain getestet)

**Nur benutzen, nicht die IDE selbst bauen?** Dann ist
[docs/WINDOWS.md](docs/WINDOWS.md) der kürzere Weg: Setup, Toolchain ohne Qt
und Amiga E, Schritt für Schritt.

Gebaut wird nativ mit dem Qt Online Installer und dessen MinGW; MSYS2 wird
nicht gebraucht. Unter Windows 11 mit Qt 6.12.1 und MinGW 15.1 baut die
Qt-IDE, und alle 22 Test-Suites laufen durch. Auch `acd-toolchain` läuft
durch (getestet offline mit `-DACD_OFFLINE=ON` und den Archiven in
`var/downloads/`); `acd-doctor` übersetzt und linkt damit eine
AmigaOS-Executable.

Voraussetzungen:

- **Qt** über den Qt Online Installer, mit „Qt 6.12.1 → MinGW 15.1.0 64-bit“
  sowie unter „Build Tools“ „MinGW 15.1.0 64-bit“, „CMake“ und „Ninja“
- **Python 3.11+** von python.org (getestet: 3.13). Ist `python` nicht im
  `PATH` oder landet es beim Microsoft-Store-Platzhalter, den Pfad mit
  `-DPython3_EXECUTABLE=...` angeben.
- **7-Zip** (`7z.exe`) als LHA-Entpacker, im `PATH`
- **Git for Windows**; gebaut wird in der Git-Bash

```sh
export PATH="/c/Qt/Tools/mingw1510_64/bin:/c/Qt/6.12.1/mingw_64/bin:/c/Qt/Tools/CMake_64/bin:/c/Qt/Tools/Ninja:/c/Program Files/Python313:/c/Program Files/7-Zip:$PATH"
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
      -DCMAKE_PREFIX_PATH=C:/Qt/6.12.1/mingw_64
cmake --build build
cd build && ctest
```

Für die Qt-IDE wird unter Windows statt `<regex.h>`, das es dort nicht gibt,
`ide/core/platform/aide_regex_std.cpp` (`std::regex` mit POSIX-ERE)
übersetzt.

vasm wird auf Windows mit `Makefile.Cygwin` (und leerem `TARGET`, damit die
Binaries ihre normalen Namen behalten) gebaut, vlink mit `-include io.h`
(siehe `bootstrap/acd_build_tools.py`). Weil vc unter Windows `vc.cfg` statt
`vc.config` sucht, legt `acd-config` dort beide an. ACE BASIC braucht unter
gcc Patch 0014 (`-Wformat-overflow` nur als Warnung). FS-UAE wird unter
`C:\Program Files\FS-UAE\Windows\x86-64\fs-uae.exe` (bzw. den anderen in
`emulator/acd_emu.py` gelisteten Pfaden) oder im `PATH` gesucht. Nach dem
Bauen der IDE muss `windeployqt` von Hand laufen (siehe `ide/cmake/Deploy.cmake`);
der Installer erledigt das selbst.

**Windows-Installer:** Fertig gibt es die Qt-IDE als
`AmiDevIDE-Setup-<version>.exe`, ohne Toolchain (die darf nicht weitergegeben
werden und wird wie unten beschrieben gebaut; danach in der IDE unter
*Options ▸ Settings* eintragen). Selbst bauen, nach `cmake --build build` mit
demselben `PATH`; gebraucht wird [Inno Setup 7](https://jrsoftware.org/isinfo.php):

```sh
sh install/windows/make_setup.sh      # -> build/release/AmiDevIDE-Setup-<version>.exe
```

Startmenü- und Desktop-Symbol sind wählbar. Ohne Adminrechte wird für den
aktuellen Benutzer installiert. Beim Deinstallieren bleiben Projekte,
Einstellungen und Toolchain erhalten. Alles in einem Schritt, samt Qt-IDE:
`scripts/windows/build_all.sh AmiDevIDE` aus dem Schwesterprojekt AmiCloud.

---

## 4. ACE BASIC (automatisch, mit Patches)

ACE BASIC ist GPL-Software von Dritten und liegt **nicht** in diesem
Repository. Im Repository liegen nur unsere Änderungen, als Patch-Serie unter
`compilers/acebasic/patches/`. Sie gilt für genau ein Release:

| | |
|---|---|
| Upstream | `https://github.com/mdbergmann/ACEBasic`, Tag `3.0.1` |
| Archiv | `https://github.com/mdbergmann/ACEBasic/archive/refs/tags/3.0.1.tar.gz` → `var/downloads/ACEBasic-3.0.1.tar.gz` (nicht entpacken, nicht umbenennen) |
| SHA-256 | `8a38419e35c31cf7474385384940166c4e97f2fda36c46501e5d7d40900a556f` |

Der Bootstrap erledigt alles (`acd-toolchain` bzw. `acd-ace`):

1. `acd-fetch` lädt das Archiv.
2. `acd-ace-src` prüft die SHA-256, entpackt nach `var/src/acebasic/` und
   wendet die Patches mit `git am` an. Dafür wird **`git`** gebraucht.
3. `acd-ace` baut `ace`, `yap` und `bas` für den Host und installiert sie
   nach `toolchain/`.

Das Aminet-Archiv `dev/basic/ace-basic.lha` passt **nicht**: Die Patches
brauchen genau den Baum des GitHub-Tags. Der manuelle Weg und die Arbeit an
den Patches stehen in `compilers/acebasic/README.md`, das Portieren auf ein
neues ACE-Release in `compilers/acebasic/UPDATING.md`.

Ohne ACE funktioniert alles andere (C/Assembler); nur BASIC-Projekte in der
IDE und die Tools `ace`, `yap`, `bas` fehlen dann (`acd-doctor` meldet das).

---

## 4a. Amiga E mit E-VO (optional)

Für Amiga-E-Projekte benutzt die IDE den Compiler **E-VO** von Darren Coles.
Nur E-VO wird unterstützt, keine anderen E-Compiler (EC, CreativE, ECX).

E-VO ist ein Amiga-Programm. Auf Mac, Windows und Linux führt es `vamos` aus den
[amitools](https://github.com/cnvogelg/amitools) aus. **Beides ist
freiwillig:** Ohne sie startet und arbeitet die IDE ganz normal, auch
E-Projekte lassen sich öffnen und bearbeiten. Nur der Build eines
E-Projekts geht dann nicht; er sagt, was fehlt.

### Mac, mit Quellbaum

```sh
./install.sh --evo      # richtet alles ein, dazu E-VO und vamos
```

Oder einzeln, wenn AmiDevIDE schon gebaut ist:

```sh
cmake --build build --target acd-evo      # lädt evo.lha → toolchain/sdk/EVO
brew install pipx                         # falls pipx noch fehlt
pipx install 'amitools[vamos]'            # die Anführungszeichen sind nötig (zsh)
cmake --build build --target acd-doctor   # zeigt unter „Amiga E“, ob beides da ist
```

### Mac, nur die fertige App (DMG, ab Version 0.10)

1. Im Terminal die Xcode Command Line Tools (für `make`), den Entpacker und
   vamos installieren ([Homebrew](https://brew.sh) wird vorausgesetzt):

   ```sh
   xcode-select --install
   brew install lhasa pipx
   pipx install 'amitools[vamos]'
   ```

2. E-VO laden und entpacken, zum Beispiel nach `~/Amiga/EVO`:

   ```sh
   mkdir -p ~/Amiga/EVO && cd ~/Amiga/EVO
   curl -LO https://aminet.net/dev/e/evo.lha
   lha x evo.lha
   ```

3. In der IDE unter *Options ▸ Global Settings ▸ E-VO root* diesen Ordner
   wählen. Er muss `Bin/EVO` und `Modules` enthalten.

Die übrige Toolchain (vbcc, NDK) ist für reine E-Projekte nicht nötig. Der
Hinweis „No toolchain at …“ beim Start stört dann nicht.

### Ausprobieren

*New Project from Template… ▸ Minimal Amiga E program (E-VO)*, dann *Build*.
Das Programm liegt danach in `bin/` und läuft auf dem Amiga.

### Einstellungen

Unter *Options ▸ Global Settings*:

- **E-VO root**: leer = `sdk/EVO` im Toolchain-Verzeichnis.
- **vamos program**: leer = automatisch gesucht (`toolchain/bin`, `PATH`,
  `~/.local/bin`, `/opt/homebrew/bin`, `/usr/local/bin`). Ein `pipx ensurepath`
  braucht die IDE nicht.

### Windows

Getestet mit Windows 11, Schritt für Schritt in
[docs/WINDOWS.md](docs/WINDOWS.md#3-amiga-e-mit-e-vo). `make` (auch als
`mingw32-make`) und `rm`, `mv`, `mkdir` aus Git for Windows findet die IDE ab
der Version nach 0.10 selbst.

### Linux

Wie am Mac, mit `apt install pipx`; nicht getestet.

Die Sprache steht in der `.aproj` als `"language": "evo"`. IDE-Versionen bis
0.9 kennen sie nicht und lesen das Projekt als C.

---

## 5. SDKs ohne automatischen Download (manuell)

`bootstrap/acd_install_sdk.py` installiert NDK 3.2, MUI 3.8, MCC (NList und
TextEditor) und reqtools — alles, was die MUI-IDE (`amigaide-m68k`) zum
Übersetzen braucht — sowie regex (Ranieri 5.1), das AmiSSL-v6-SDK und
PosixLib aus dem Aminet. SQLite3 baut `acd-sqlite` mit vbcc aus dem
Aminet-Archiv (die Lib im Archiv ist mit gcc gebaut und für vbcc unbrauchbar).
Gelinkt wird mit `-lsqlite3 -lmieee -lamiga`.

Das **Roadshow-SDK** gibt es nur bei Amiga Future hinter einem
Download-Formular (`https://www.amigafuture.de/app.php/dlext/details?df_id=3658`).
`Roadshow-SDK-1.8.lha` dort laden und unverändert nach `var/downloads/` legen;
der Bootstrap entpackt es dann nach `toolchain/sdk/Roadshow/`. Ohne das Archiv
gibt es nur eine Warnung; NDK 3.2 enthält unter `SANA+RoadshowTCP-IP/`
ebenfalls `netinclude`.

Die folgenden SDKs brauchst du nur, wenn du sie nutzt.
Lege sie so ab, wie in der Spalte „Erwartetes Layout“ angegeben (geprüft wird
der jeweils erste Pfad durch `acd-doctor`):

| Verzeichnis unter `toolchain/sdk/` | Erwartetes Layout | Mögliche Quelle |
|---|---|---|
| `MCC/` (weitere Klassen) | `Developer/C/include/mui/*.h`, `Developer/Autodocs/MCC/*.doc` | BetterString, TheBar usw. installiert der Bootstrap nicht; ihre `Developer/`-Bäume von GitHub `amiga-mui` hineinkopieren |

Hast du eine ältere Toolchain im alten `~/Dev/amiga`-Layout, übernimmt
`acd-seed` diese SDKs (und ROMs/HDFs) automatisch:

```sh
python3 bootstrap/acd_seed_from_legacy.py --from /pfad/zum/alten/baum [--dry-run]
```

Erwartet wird dort: `<baum>/sdk/<Name>/`, `<baum>/kickstarts/*.rom`,
`<baum>/hdf/workbench*.hdf`, `<baum>/adf/*.adf`.

### 5.1 Eigene SDKs

Jedes weitere SDK beschreibt sich selbst mit einer Datei `AmiDevSDK.json` in
seinem Verzeichnis. Alle Pfade darin sind relativ zu diesem Verzeichnis:

```json
{
  "name": "Foo Lib",
  "version": "1.2",
  "kind": "other",
  "includeDirs": ["include"],
  "asmIncludeDirs": [],
  "libDirs": ["lib"],
  "autodocDirs": ["Autodocs"],
  "autodocFiles": [],
  "sfdDirs": ["SFD"],
  "suggestedLibs": ["foo"]
}
```

Pflicht sind `name` und `version`; `kind` ist `ndk`, `mui` oder `other`
(Standard), `"."` steht für das SDK-Verzeichnis selbst. Die Qt-IDE findet
solche SDKs unter `toolchain/sdk/*/`, die MUI-IDE unter `SDK:*/`. Dasselbe
Verzeichnis funktioniert also unverändert auf beiden Seiten.

**Name und Version sind die Identität.** Ein Projekt speichert ein SDK als Id,
die beide IDEs gleich aus Name und Version bilden: klein geschrieben, alles
außer `a-z`, `0-9` und `.` wird zu `-`, also „Foo Lib“ + „1.2“ →
`foo-lib-1.2`. Verglichen wird ohne Rücksicht auf Groß- und Kleinschreibung.
Eingebaute SDKs gewinnen bei gleicher Id.

Ist genau diese Version nicht installiert, nimmt die IDE die neueste
installierte Version desselben SDKs, die mindestens so neu ist: `foo-lib-1.2`
baut mit Foo Lib 1.3, nicht mit 1.1. Verglichen wird Abschnitt für Abschnitt
als ganze Zahlen: 3.2.2 ist neuer als 3.2 und 3.2.1, 3.10 neuer als 3.2. Nur
eine ältere Version blockiert; eine andere Hauptversion (erste Zahl) baut, die
IDE warnt aber beim Öffnen des Projekts. Die Projektdatei bleibt dabei
unverändert, auch nach OK in den Projekteinstellungen. Pfade stehen nie in der
Projektdatei, nur Name und Version; eine `.aproj` funktioniert deshalb 1:1 in
beiden IDEs, sobald dort ein passendes SDK eingerichtet ist.

Eingerichtet wird ein SDK in jeder IDE für sich. In der Qt-IDE geht das auch
unter *Settings → SDKs* von Hand, mit Name und Version (die Id wird angezeigt,
nicht eingegeben); auf dem Amiga mit einer `AmiDevSDK.json` unter `SDK:`.

Nennt ein Projekt ein SDK, das in keiner passenden Version installiert ist,
melden beide IDEs das beim Öffnen und am Anfang jedes Builds. In den
Projekteinstellungen steht es mit „(not installed)“ bzw. „(nicht installiert)“
und bleibt angehakt, bis man das Häkchen entfernt.

---

## 6. Host: Schritt für Schritt

### 6.1 Klonen

```sh
git clone https://github.com/dangelrk/AmiDevIDE.git
cd AmiDevIDE
```

Pfad **ohne Leerzeichen** wählen (vc ruft seine Tools direkt, nicht über eine
Shell, auf; ein Pfad mit Leerzeichen in den generierten Configs ist
ungetestet).

### Alles in einem Schritt: `install.sh`

```sh
./install.sh                              # sucht Qt selbst
./install.sh --qt ~/Qt/6.12.1/macos       # oder mit Pfad
```

Erledigt §6.2 bis §6.8 in einem Lauf: prüft die Voraussetzungen aus §3 und
bietet an, fehlende (CMake, Python, lhasa) per Homebrew zu installieren
(`--yes` ohne Rückfrage). Es sucht Qt 6 im CMake-Cache, in `QTDIR`/
`CMAKE_PREFIX_PATH`, unter `~/Qt/6.*/macos`, in Homebrew und über `qmake` und
fragt nach dem Pfad, wenn nichts davon passt. Dann konfiguriert es mit Qt-IDE,
MUI-IDE und Tests und baut Toolchain, `acd-doctor`, Qt-IDE, `ctest` und
`amigaide-m68k`. Mit `--evo` kommen E-VO und vamos für Amiga E dazu (§4a). Bei einem Fehler nennt es die Ursache und den nächsten
Schritt; die Protokolle liegen unter `var/log/install/`. Jeder Schritt ist
wiederholbar, nach einer Korrektur also einfach erneut starten. Der Emulator
(§7) gehört nicht dazu. Verifiziert auf macOS; auf Linux läuft derselbe Ablauf,
installiert aber nichts selbst.

Die Einzelschritte:

### 6.2 Konfigurieren

```sh
cmake -B build                                            # nur Toolchain
cmake -B build -DCMAKE_PREFIX_PATH=$HOME/Qt/6.12.1/macos  # mit Qt-IDE
```

Optionen: `ACD_TOOLCHAIN_PREFIX`, `ACD_VAR_DIR`, `ACD_BUILD_IDE_QT` (ON,
schaltet sich ohne Qt 6 ab), `ACD_BUILD_IDE_AMIGA` (OFF), `ACD_BUILD_TESTS`
(ON), `ACD_OFFLINE` (OFF).

### 6.3 Toolchain bauen

```sh
cmake --build build --target acd-toolchain
```

Das führt der Reihe nach aus:

1. `acd-fetch` — lädt die zehn Archive aus §1 nach `var/downloads/`
2. `acd-tools` — baut vbcc (inkl. automatisch beantwortetem `dtgen`), vasm, vlink → `toolchain/bin/`
3. `acd-sdk` — entpackt vbcc-Target, NDK 3.2, MUI 3.8, MCC, reqtools → `toolchain/targets/`, `toolchain/sdk/`
4. `acd-ace-src` — ACE 3.0.1 prüfen, nach `var/src/acebasic/` entpacken, Patches anwenden
5. `acd-sqlite` — erzeugt aus `sqlite-3.34.0.a-amiga.lha` die Amalgamation (Host-cc + `tclsh`), patcht `os_amiga.c` für vbcc und baut `toolchain/sdk/SQLite3/{include/sqlite3.h,lib/sqlite3.lib}` (68000, Large Data); ohne `tclsh` nur eine Warnung
6. `acd-ace` — `make -f Makefile-host` und `install` in `var/src/acebasic/src/make` → `toolchain/bin/{ace,yap,bas}`, `toolchain/config/ace68k`, `toolchain/sdk/ACE/`
7. `acd-config` — erzeugt `toolchain/config/aos68k*`, `setenv.sh/.ps1`, `fs-uae/development.fs-uae`, `project-template/`

Die Einzelschritte gibt es auch direkt:

```sh
python3 bootstrap/acd_fetch.py [--offline]
python3 bootstrap/acd_build_tools.py [--force] [--only vbcc,vasm,vlink]
python3 bootstrap/acd_install_sdk.py [--force]
python3 bootstrap/acd_sqlite.py [--force]
python3 bootstrap/acd_ace.py [--force]
python3 bootstrap/acd_fetch.py --only evo && python3 bootstrap/acd_evo.py [--force]   # optional, §4a
(cd var/src/acebasic/src/make && make -f Makefile-host && make -f Makefile-host install VBCC="$PWD/../../../../toolchain")
python3 bootstrap/acd_gen_config.py [--kickstart PFAD] [--workbench PFAD]
```

### 6.4 Offline / manueller Download

Archive **unverändert und nicht entpackt** nach `var/downloads/` legen
(Dateinamen wie in §2), dann:

```sh
cmake -B build -DACD_OFFLINE=ON
cmake --build build --target acd-toolchain
```

`python3 bootstrap/acd_fetch.py --write-docs` erzeugt `docs/SOURCES.html`
mit allen Links. Neuere Versionen prüfen:
`cmake --build build --target acd-update-check`.

### 6.5 Prüfen

```sh
cmake --build build --target acd-doctor
```

Startet jedes Tool, prüft SDKs, Configs (keine `~`/`$`), Emulator, und
kompiliert ein Hello-World für m68k. Fehlende optionale Teile (seeded SDKs,
Emulator) sind Warnungen, keine Fehler.

### 6.6 Benutzen

```sh
source toolchain/setenv.sh              # PowerShell: . toolchain\setenv.ps1
vc +aos68k -c99 -cpu=68000 -O2 hello.c -o hello
file hello                              # AmigaOS loadseg()ble executable/binary
bas hello.b                             # ACE BASIC
```

`vc` braucht `$VBCC` und `$VBCC/bin` im `PATH` — ohne das meldet es
„No config file!“. `setenv.sh` setzt beides.

### 6.7 Qt-IDE und Tests

```sh
cmake --build build                     # baut amigaide
cd build && ctest                       # 17 Test-Suites
```

`tst_autodocindex` und `tst_sfdindex` lesen echte NDK-Daten und werden
übersprungen, solange die Toolchain nicht gebootstrappt ist.

Auf macOS wird `AmigaIDE.app` per `macdeployqt` gebündelt und nach
`toolchain/bin/AmigaIDE.app` kopiert; `toolchain/bin/amigaide` ist ein
Startskript dafür. Die IDE findet die Toolchain über ihren eigenen Ort.

Die Programmsymbole liegen fertig unter `ide/qt/icons/`: `.icns` (macOS),
`.ico` mit `.rc` (Windows, landet in der `.exe`), `png/` und `.desktop`
(Linux). Nach einer Änderung an der `.svg` erzeugt `tools/release/mkappicon.py`
sie neu (nur macOS, Python mit Pillow).

Startmenü-Eintrag unter Linux (`toolchain/bin` muss im `PATH` liegen):

```sh
install -Dm644 ide/qt/icons/amigaide.desktop ~/.local/share/applications/amigaide.desktop
install -Dm644 ide/qt/icons/png/amigaide-256.png ~/.local/share/icons/hicolor/256x256/apps/amigaide.png
```

### 6.8 MUI-IDE für den Amiga cross-kompilieren (optional)

Braucht NDK 3.2, MUI 3.8, `sdk/MCC` und `sdk/reqtools`; alle vier installiert
`acd-toolchain` (§6.3).

```sh
cmake -B build -DACD_BUILD_IDE_AMIGA=ON
cmake --build build --target amigaide-m68k
file ide/amiga/bin/amigaide             # AmigaOS loadseg()ble executable/binary
```

---

## 7. Emulator (FS-UAE)

Kickstart-ROMs und Workbench sind urheberrechtlich geschützt und **nicht**
enthalten. Legal z. B. über Cloanto *Amiga Forever* oder durch Auslesen des
ROMs der eigenen Hardware.

Ablage (Dateinamen werden in dieser Reihenfolge gesucht):

```
var/emu/kickstarts/  amiga-os-310-a1200.rom | amiga-os-310.rom | kick31.rom
var/emu/hdf/         workbench-311.hdf | workbench-310.hdf | workbench.hdf
var/emu/adf/         *.adf (optional)
```

Zusätzlich wird in `~/FS-UAE/Kickstarts` und `~/FS-UAE/Hard Drives` gesucht.
Oder explizit:

```sh
python3 bootstrap/acd_gen_config.py --kickstart ~/roms/kick31.rom --workbench ~/images/wb311.hdf
cmake --build build --target acd-doctor
```

Die generierte Maschine: A1200, Kickstart 3.1, 2 MB Chip + 8 MB Fast,
`DH0` = Workbench-HDF, `SHARED:` = `toolchain/shared` (Live-Verzeichnis),
serielle Ausgabe nach `toolchain/shared/serial.log`.

```sh
python3 emulator/acd_emu.py --status
python3 emulator/acd_emu.py --binary hello
python3 emulator/acd_emu.py --serial
```

---

## 8. AmigaOS nativ

### 8.1 Systemvoraussetzungen

| | |
|---|---|
| CPU | **68020 oder besser** — `ide/amiga/Makefile.amiga` baut mit `-cpu=68020` (änderbar über `CPU=68000`, ungeprüft) |
| FPU | nicht nötig (`-lmieee` → `mathieeedoubbas.library` aus `LIBS:`) |
| OS | AmigaOS 3.x; die IDE öffnet `intuition.library` v37 (≥ 2.04). Mit NDK 3.2 gebaut; getestet ist kein OS-Stand (ungeprüft: 3.1 / 3.2) |
| MUI | `muimaster.library` ≥ v19 (MUI 3.8) |
| Libraries | `reqtools.library` ≥ v38, `regex.library` ≥ v5 (Ranieri) in `LIBS:` |
| MCCs (in `MUI:Libs/mui/`) | NList (`NList`, `NListview`, `NListtree`), `TextEditor` |
| make | GNU make für Amiga, getestet: 4.4.1 (Darren Coles, Aminet `dev/c/make-4.4.1.lha`) und 3.76.1 (Digulla/Ruppert, Aminet `dev/c/make_bin.lha`). Beide suchen beim Start ein Include-Verzeichnis (`include:` bzw. `mkinclude:`); die IDE startet den Build mit `NP_WindowPtr -1`, sonst käme bei jedem Build „Datenträger einlegen“ |
| Speicher / Stack | ungeprüft; ACE-Upstream setzt `stack 65000` in seiner User-Startup |

### 8.2 Was wohin

| Paket | Quelle | Ziel |
|---|---|---|
| vbcc-Binaries m68k (0.9h patch2) | `https://aminet.net/dev/c/vbcc_bin_amigaos68k.lha` oder `http://phoenix.owl.de/vbcc/2022-03-23/vbcc_bin_amigaos68k.lha` | Verzeichnis, z. B. `Work:vbcc`, per Installer (legt Assign `vbcc:` an, ungeprüft) |
| vbcc-Target m68k-amigaos | `http://phoenix.owl.de/vbcc/2022-05-22/vbcc_target_m68k-amigaos.lha` | per Installer nach `vbcc:targets/m68k-amigaos/` |
| vasm/vlink für AmigaOS | im vbcc-bin-Archiv enthalten (ungeprüft), sonst `http://sun.hasenbraten.de/vasm/` bzw. `/vlink/` | `vbcc:bin/vasmm68k_mot`, `vbcc:bin/vlink` |
| NDK 3.2 R4 | `https://aminet.net/dev/misc/NDK3.2.lha` | `SDK:NDK_3.2/` (mit `Include_H`, `Include_I`, `lib`, `FD`, `SFD`, `Autodocs`) |
| MUI 3.8 Developer | `https://aminet.net/dev/mui/mui38dev.lha` | Inhalt von `MUI/` nach `SDK:MUI_3.8/` (→ `SDK:MUI_3.8/Developer/C/Include`) |
| MUI 3.8 User (Runtime) | `https://aminet.net/util/libs/mui38usr.lha` | per Installer, `MUI:` |
| MCCs Developer + Runtime | siehe §1 (GitHub `amiga-mui`) | Header nach `SDK:MCC/Developer/C/include/mui/`, Klassen nach `MUI:Libs/mui/` |
| regex.library 5.1 (POSIX, Alfonso Ranieri) | `https://aminet.net/util/libs/regex_ranieri.lha` (Einsprünge passen zu `ide/amiga/src/mui/aide_regex_amiga.c`) | `Libs/regex.library` nach `LIBS:`; Header nur für eigene Programme nach `SDK:regex/include/`. **Verwechslungsgefahr:** `util/libs/Regex.lha` enthält eine *andere* `regex.library` (GNU, 1.0 von 1989, 9288 Bytes, `Version` meldet `1.-1`) mit anderen Einsprüngen; mit ihr stürzte die IDE beim ersten Indizieren einer C-Datei ab (Guru `8100000F`). Seit 0.5 lehnt die IDE Versionen unter 5 beim Start mit einer Meldung ab, der Installer warnt |
| reqtools | `https://aminet.net/util/libs/ReqToolsDev.lha` (Header), `https://aminet.net/util/libs/ReqToolsUsr.lha` (Library) | Header nach `SDK:reqtools/include/`, Library nach `LIBS:` |
| GNU make | `https://aminet.net/dev/c/make-4.4.1.lha` (4.4.1, auch `https://github.com/dmcoles/gnu_make_amiga/releases`) oder `https://aminet.net/dev/c/make_bin.lha` (3.76.1); beide ohne ixemul | `make` nach `C:` oder in einen Pfad im `PATH` |
| ACE BASIC 3.0.1 (Original, **ungepatcht**) | `https://aminet.net/dev/basic/ace-basic.lha` | z. B. `Work:ACE`, mit den Assigns `ACE:`, `ACElib:`, `ACEinclude:`, `ACEbmaps:` (§8.3) |
| E-VO (Amiga E), optional, getestet mit 3.8.1 | `https://aminet.net/dev/e/evo.lha` | per Installer oder Ordner kopieren, z. B. `Work:EVO`; `Assign EModules: Work:EVO/Modules` und `Path Work:EVO/Bin ADD`, oder E-VO-Root in den Einstellungen (§8.5) |

Erwartetes Layout der Assigns (aus `ide/amiga/Makefile.amiga`,
`templates/project-makefiles/Makefile.amigaos`, `ide/core/src/aide_makegen.c`):

```
vbcc:bin/vc  vbcc:bin/vbccm68k  vbcc:bin/vasmm68k_mot  vbcc:bin/vlink
vbcc:config/aos68k
vbcc:targets/m68k-amigaos/include   vbcc:targets/m68k-amigaos/lib
SDK:NDK_3.2/Include_H  SDK:NDK_3.2/Include_I  SDK:NDK_3.2/lib
SDK:MUI_3.8/Developer/C/Include
SDK:MCC/Developer/C/include
SDK:regex/include
SDK:reqtools/include
(optional) SDK:Roadshow/{include,netinclude}  SDK:AmiSSL-v6/Developer/{include,lib/AmigaOS3}
           SDK:SQLite3/{include,lib}          SDK:PosixLib/include
```

**ACE auf dem Amiga ist das Original.** Die Patches aus
`compilers/acebasic/` sind nur für den Host (macOS, Linux, Windows) da; auf
dem Amiga wird nichts gepatcht. Die MUI-IDE erzeugt BASIC-Makefiles für ACE,
wie es von Aminet kommt:

- `ACE:bin/ace` und `ACE:bin/yap`; Includes mit `<…>` sucht `yap` selbst in
  `ACEinclude:`.
- Gelinkt wird gegen `ACElib:startup.lib`, `ACElib:db.lib`,
  `ACElib:amiga.lib`, bei 68000 gegen `ACElib:68000/startup.lib`,
  `ACElib:68000/db.lib`, `ACElib:amiga.lib` und `ACElib:vc.lib`.
- `vasmm68k_mot` und `vlink` kommen aus `vbcc:bin/`.
- **CPU 68000:** Das Original-`ace` kennt dafür keinen Schalter, nur
  `OPTION 2-` im Quelltext. Das Makefile stellt diese Zeile automatisch vor
  den vorverarbeiteten Text (`Echo` und `Join`); der Quelltext und die
  `.aproj` bleiben unverändert (ungeprüft auf echter Hardware).
- **Fehlerzeilen:** Das Original-`yap` kennt kein `-g`. `ace` meldet Fehler
  deshalb mit der Zeilennummer im vorverarbeiteten Text, ohne Dateinamen. Die
  IDE zeigt sie an, kann sie aber keiner Quelldatei zuordnen.

Dieselbe `.aproj` baut auf dem Host mit dem gepatchten ACE; welches Verhalten
gilt, entscheidet allein das von der IDE erzeugte Makefile.

### 8.3 S:User-Startup

Beispiel (Pfade an dein System anpassen; `vbcc:`-Zeilen legt ggf. schon der
vbcc-Installer an — dann nicht doppelt eintragen):

```
;BEGIN AmiDevIDE
Assign vbcc: Work:vbcc
Path vbcc:bin ADD
Assign SDK: Work:SDK
Assign ACE: Work:ACE
Assign ACElib: ACE:lib
Assign ACEbmaps: ACE:bmaps
Assign ACEinclude: ACE:include
Path ACE:bin ADD
Stack 65536
;END AmiDevIDE
```

Zu den vbcc-eigenen Assigns (`vincludeos3:`, `vlibos3:` o. ä., auf die
`vbcc:config/aos68k` verweist): ungeprüft — der vbcc-Installer trägt sie ein.
Das Template `Makefile.amigaos` setzt außerdem `VBCC=vbcc:` und
`VBCCCONF=vbcc:config/aos68k` beim Aufruf.

Die Pfade `SDK:`/`vbcc:` sollten **keine Leerzeichen** enthalten.

### 8.4 AmigaIDE (MUI) nativ bauen

`ide/amiga/Makefile.amiga` setzt `ROOT = /AmigaIDE`. In AmigaDOS heißt ein
führendes `/` „Elternverzeichnis“. Daher:

1. Den Inhalt von `ide/` auf den Amiga kopieren, in ein Verzeichnis **namens
   `AmigaIDE`**, z. B. `Work:AmigaIDE` (mit `core/`, `amiga/`).
2. In der Shell:

   ```
   CD Work:AmigaIDE
   make -f amiga/Makefile.amiga app
   ```

   Sicherer (ungeprüft) ist, `ROOT` explizit zu setzen:
   `make -f amiga/Makefile.amiga ROOT=Work:AmigaIDE app`

Ziele: `core-objects` (nur Kern, ohne Link), `app` (→ `amiga/bin/amigaide`),
`clean`. Nur die Compile-Regeln sind geprüft; Link, `makedir`/`delete` und
die Assigns sind auf echter Hardware **ungeprüft**.

Alternativ auf dem Host cross-kompilieren (§6.8) und nur
`ide/amiga/bin/amigaide` auf den Amiga kopieren.

### 8.4a Fertiges Archiv (Aminet)

`cmake --build build --target amiga-release` baut die MUI-IDE und packt
sie mit Installer (`install/amiga/`, `tools/release/amiga_release.py`):

- `build/release/AmiDevIDE-<version>.lha` und `.readme` für GitHub,
- `build/release/aminet-<version>/AmiDevIDE.lha` und `.readme` für Aminet
  (Aminet will einen Namen für alle Versionen).

Im Archiv: Schublade `AmigaIDE` (Programm, Icon, `AmigaIDE.guide`),
`Install-AmiDevIDE` (Commodore-Installer), `Install-AmiDevIDE.shell`,
`Uninstall-AmiDevIDE`, `ReadMe`, `LICENSE`, `THIRD-PARTY-NOTICES`.
Das Skript prüft Version (zweiteilig, `aide_version.h`), `$VER` und Datum
des Programms, das Handbuch und das Aminet-Readme. Hochladen per FTP nach
`ftp://main.aminet.net/new/` (Benutzer `anonymous`, Passwort die
E-Mail-Adresse).

### 8.5 Einstellungen der IDE auf dem Amiga

Die MUI-IDE speichert ihre Einstellungen in `ENVARC:AmigaIDE/`:

| Variable | Standard |
|---|---|
| `AmigaIDE/make` | `make` |
| `AmigaIDE/sdkroot` | `SDK:` |
| `AmigaIDE/vbccroot` | `vbcc:` (nur vbcc, vasm, vlink) |
| `AmigaIDE/aceroot` | `ACE:` |
| `AmigaIDE/evoroot` | leer: `evo` aus dem Pfad, sonst `Bin/EVO` neben dem Ordner von `EModules:` |

Mit einem eigenen `aceroot` (z. B. `Work:ACE`) nennt das Makefile `ace`,
`yap` und die Libraries über diesen Pfad. `ACEbmaps:`, `ACEinclude:` und
`ACE:` sind in ACE fest eingebaut; fehlende setzt die IDE beim Build eines
BASIC-Projekts selbst, vorhandene ändert sie nicht.

Mit einem eigenen `evoroot` (z. B. `Work:EVO`) ruft das Makefile
`Work:EVO/Bin/EVO` auf. Fehlt `EModules:`, setzt es die IDE beim Build auf
`Work:EVO/Modules`; ein vorhandenes ändert sie nicht.

In der Qt-IDE heißt das Feld *Options ▸ Global Settings ▸ ACE BASIC root*:
ein Verzeichnis mit `bin/ace` und `sdk/ACE` (so legt es `make install` von
ACE an). Leer = im Toolchain-Verzeichnis.

---

## 8a. Versionsverwaltung (optional, AmiVCS)

Beide IDEs können Projekte mit AmiVCS versionieren. AmiVCS ist ein
eigenes Werkzeug wie vbcc oder ACE: die IDE ruft das Programm `amivcs`
(ab Version 0.6, mit `--porcelain-out`) im Projektverzeichnis auf, für
jeden Vorgang, und linkt nichts davon. Fehlt es, fehlen nur die
Versions-Ansichten.

- **Qt-IDE:** Pfad unter *Options ▸ Global Settings ▸ amivcs program*
  (Vorgabe `toolchain/bin/amivcs`, sonst `amivcs` aus dem `PATH`;
  gespeichert wird ein absoluter Pfad). Docks *Version Control* und
  *History*, Menü *VCS*, Kennzeichen S/M/N/D im Projektbaum.
- **MUI-IDE:** `ENVARC:AmigaIDE/amivcs` (Einstellungsfenster, Vorgabe
  `amivcs`). Register *Versionen* und *Verlauf*, Menü *Versionen*.
- Remote-URL, Zugangsdaten, Autor und Zeichensatz verwaltet `amivcs`
  selbst (ab AmiVCS 0.10): global `ENV:AmiVCS/config` bzw.
  `~/.amivcsconfig` (Name, E-Mail), pro Repository `.amivcs/config`
  (Remote-URL, Benutzer, auf Wunsch Passwort). *Clone* fragt die URL
  (`https://server/name`), *Push* ohne Remote ebenso; fehlen Benutzer
  oder Passwort, fragt die IDE danach (Qt: Dialog *AmiVCS Login*, MUI:
  Requester mit verdeckter Passworteingabe) und gibt sie über
  `--args-from` weiter, nie auf der Kommandozeile. *VCS ▸ Settings...*
  (Qt, eigener Dialog über `amivcs config`) bzw. *Versionen ▸
  Einstellungen...* (MUI, startet `SYS:Prefs/AmiVCSConfig`) bearbeiten
  Remote-URL, Benutzer, Name und E-Mail.
- Der Editor-Zustand (offene Dateien) liegt in `<projekt>.aproj.user`,
  nicht in der `.aproj`; die IDE bietet an, das samt `build/` und dem
  Zielverzeichnis in `.amivcsignore` einzutragen.
- Plan und Begründungen: `docs/AMIVCS-PLAN.md`.

## 9. Fehlerbilder

| Meldung | Ursache |
|---|---|
| `No config file!` von `vc` | `$VBCC` nicht gesetzt → `source toolchain/setenv.sh` |
| `cmake -B build`: „No LHA extractor found“ | kein `lha`/`lhasa`/`7z`/`7zz` im `PATH` und kein `lhafile` für CMakes Python → `brew install lhasa` bzw. `apt install lhasa`, dann `cmake` erneut. Sind die SDKs schon installiert, ist es nur eine Warnung |
| `no working LHA extractor` | `pip3 install lhafile` oder `lhasa`/`7z` installieren |
| `make: …/vc: No such file or directory` in der IDE | Toolchain verschoben; IDE-Einstellungen zeigen ins Leere (werden beim Start repariert, sonst in den Einstellungen korrigieren) |
| macOS: `Library not loaded: @rpath/QtWidgets.framework` | nacktes `amigaide`-Binary kopiert — immer über `toolchain/bin/amigaide` (Startskript) bzw. die `.app` starten |
| E-VO-Projekt: „vamos … was not found“ | vamos fehlt → `pipx install 'amitools[vamos]'` (§4a). Bearbeiten geht auch ohne |
| E-VO-Projekt: vamos wird gefunden, startet aber nicht | nach einem Python-Update durch Homebrew → `pipx reinstall amitools` |
| `acd-ace-src`: „does not match the pinned release“ | falsches oder beschädigtes ACE-Archiv in `var/downloads/` — löschen und `acd-fetch` erneut laufen lassen |
| `acd-ace-src`: „the ACE patch series does not apply“ | Patches passen nicht zum Archiv, siehe `compilers/acebasic/UPDATING.md` |
| `acd-ace-src`: „has uncommitted changes“ | in `var/src/acebasic/` wurde etwas geändert — committen und als Patch exportieren oder `python3 bootstrap/acd_ace.py --force` |
