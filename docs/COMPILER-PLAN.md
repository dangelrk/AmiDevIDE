# Plan: Compiler in AmiDevIDE austauschbar machen (Qt und MUI)

Stand 01.01.2027, Fassung 2, von einem Subagenten am Code geprüft, Befunde
eingearbeitet. Noch nichts umgesetzt.

**Nach der Freigabe zuerst, und nur das:** Zweig `vamos-toolchain` von `main`
anlegen, diesen Plan als `docs/COMPILER-PLAN.md` dort committen. Mit den
Etappen beginnt Claude erst auf Zuruf.

## Context

Die Quellen von vasm und vlink gibt es seit 25.11.2026 nur noch per Mail. Neue
Nutzer können C, Assembler und ACE BASIC deshalb nicht mehr automatisch
einrichten. Fertige Amiga-Programme liegen aber im Aminet, und `vamos` führt
sie auf dem PC aus. Außerdem sollen weitere Compiler folgen (PCQ Pascal, DICE,
gcc ...). Heute ist jeder Compiler einzeln verdrahtet.

**Ziel:** vbcc/vasm/vlink, ACE BASIC und E-VO laufen auch als Aminet-Programme.
Ein weiterer Compiler ist danach ein Tabelleneintrag plus ein C-Modul.
Einstellungen, Prüfungen und Meldungen ergeben sich aus der Tabelle.

**Entscheidungen des Nutzers**
- Beide Wege bleiben: **nativ zuerst**, sonst Aminet über vamos, je Compiler umstellbar.
- Compiler sind **fest eingebaut**, keine Beschreibungsdatei für Nutzer.
- Jeder Compiler muss **auch auf dem Amiga** laufen.
- Die globalen Einstellungen werden neu gruppiert.
- Alles in einem eigenen Zweig, nichts auf `main`.

## Was die Tests unter Windows ergaben (vamos 0.11.0)

| | über vamos |
|---|---|
| vbcc 0.9hP2, vasm 1.9, vlink 0.17 | laufen; 6 große Dateien mit `-O=1`: Assemblercode gleich dem nativen |
| E-VO 3.10.0 | läuft |
| ACE BASIC 3.0.1 (`dev/basic/ace-basic.lha`) | nur mit Ergänzung; 76 Programme bytegleich |

- **Offenes Hauptrisiko, C mit `-O2`:** Das ist die Vorgabe neuer Projekte,
  `vc` macht daraus `-O=1023`. `aide_makegen.c` war damit nach 180 s nicht
  fertig (nativ 1,6 s), `aide_search.c` brauchte 1,7 s. Die früher genannten
  5 bis 11 s je großer Datei gelten nur für `-O=1`.
- ACE braucht `AllocRemember()`/`FreeRemember()` und ein aktives Fenster aus der
  `intuition.library`. Beides fehlt in vamos.
- `vc` startet unter vamos seine Programme, scheitert dann aber am Löschbefehl
  (`rm`/`delete`), und Kindprozesse bekommen nur 4096 Byte Stack.
- Jeder Aufruf kostet rund 0,5 s. Nicht getestet: Mac, Linux, NDK/MUI-Projekte,
  Build aus der IDE.

## 1. Aufbau

Alles in `ide/core/` (C99, ohne Qt und MUI), keine GUI-Zwischenschicht.

**Sprache** (`AideLanguageDef`, neu `aide_language.c`): Kennung in der `.aproj`,
Name, Dateiendungen, Standard-Compiler.

**Compiler** (`AideCompilerDef`, neu `aide_compiler.c`), Tabelle mit:
- Kennung (`vbcc`, `ace`, `evo`), Name, Sprachen, Aminet-Pfad
- Programme und Ordner für drei Fälle: nativ, Aminet auf dem PC, Amiga
- Fähigkeiten als Bits, nur für Felder, die heute ausgegraut werden
- Funktionen: Makefile erzeugen, Meldungen lesen, Stack-Objekt ja/nein
- vamos-Bedarf: CPU, RAM, Stack, Assigns

C und ASM gehören zu `vbcc`. vasm und vlink sind Programme des jeweiligen
Compilers, keine eigene Tabelle; ACE bringt im Aminet-Archiv seine eigenen mit.

**Ausführung** (neu `aide_runner.c`): `native` oder `vamos`. Nur hier entsteht
die vamos-Befehlszeile (heute in `aide_makegen_evo.c:362`). Unabhängig vom
`AideMakeDialect`: Das Rezept läuft in der POSIX-Shell, die Werkzeuge bekommen
Amiga-Pfade.

**Auflösung** (`aide_compiler_resolve()`): Weg, Pfade und was fehlt.
- Automatisch: nativ, wenn **vollständig**; sonst Aminet, wenn vollständig und vamos da.
- Programme eines Compilers kommen immer aus einem Weg.
- Build-Meldung, Einstellungen und „Installation prüfen“ nutzen dieselbe Liste
  fehlender Teile (Muster: `aide_sdk_check()`).

**Toolchain-Erkennung:** `looksLikeToolchain()` verlangt heute `bin/vc`,
`looksLikeAce()` `sdk/ACE`. Beide müssen den Aminet-Aufbau anerkennen, sonst
löscht `migrateStaleSettings()` gültige Einstellungen.

## 2. Projektdatei

- `language` bleibt. Neu ist `compilerId` auf oberster Ebene, nur geschrieben,
  wenn er vom Standard der Sprache abweicht. Vorhandene Dateien bleiben bytegleich.
- Nativ oder vamos steht **nie** in der `.aproj`, ebenso kein Pfad.
- Ein Projekt hat genau einen Compiler.
- Eine unbekannte Sprache wird heute still zu C (`aide_project.c:87`) und geht
  beim Speichern verloren, in Qt wie in MUI. `AideProject` merkt sich künftig den
  Rohtext von Sprache und `compilerId`, auch in `ProjectAide.cpp`. Die IDE
  meldet Unbekanntes, baut nicht und schreibt es unverändert zurück.
- Grenze: Eine **ältere** MUI-IDE löscht `compilerId`, weil sie ohne Rohtext
  speichert (`aide_project.c:668`). Ins Handbuch.
- Auswahllisten hängen an Enum-Nummern (`ProjectSettingsDialog.cpp:82`,
  `settingswindow.c:274`); umstellen auf Kennungen.

## 3. Die drei Compiler über vamos

**Pfade:** wie im AmigaDOS-Dialekt relativ zum Projekt, mit `proj:` als
aktuellem Verzeichnis. So passt auch `$@`, das sonst als `D:/...` ein Volume
`D:` wäre. Eigene Volumes bekommen Compiler, SDKs, Zusatzordner außerhalb des
Projekts und eigener Startup-Code. `../` wird in Amiga-Schreibweise übersetzt.
Hostpfade in freien Zusatzoptionen kann die IDE nicht umrechnen, sie warnt.
`+` und `?` in Pfaden haben in vamos-Volumes Sonderbedeutung: melden.

**Meldungen:** Volumes zurück auf echte Pfade, für alle Compiler. Heute
geschieht das nur für E-VO (`BuildManager::reportEvoIssues`).

**vbcc:** Das Makefile ruft `vbccm68k` und `vasm` **direkt** auf, ohne `vc` und
`vc.cfg`. Das umgeht Löschbefehl und Stackgrenze und kostet einen Start mehr.
Die Optionen werden gegen `vc -v` abgeglichen. Erweist sich `-O=1023` als
unbrauchbar, gilt auf diesem Weg eine niedrigere Stufe, und die IDE sagt das
bei jedem Build deutlich. Das entscheidet der Nutzer nach Etappe 1.

**ACE:** Unterschieden wird „gepatcht“ oder „wie ausgeliefert“, nicht mehr PC
oder Amiga. Wie ausgeliefert: kein `yap -g`, kein `ace -0`, `OPTION 2-` für
68000. BASIC-Meldungen nennen dann nicht die Originalzeile; die IDE sagt das.
Die vamos-Lücke schließt ein Startskript, das nur ergänzt, was fehlt (Vorlage:
`D:\Dev\_winbuild\evo-test\am\vamos_ace.py`). Das Python dafür steht in der
`#!`-Zeile von `vamos` bzw. `vamos.exe`; Probe mit `import amitools`, sonst
Einstellung „Python für vamos“. Ziel ist die Aufnahme in amitools; einen
Beitrag dort gibt es nur nach Freigabe des Nutzers.

**E-VO:** nutzt den gemeinsamen Runner, sonst unverändert. Es bleibt der
einzige Amiga-E-Compiler.

## 4. Einstellungen

**Global, Qt:** links Kategorien, rechts die Seite.

| Kategorie | Inhalt |
|---|---|
| Allgemein | Toolchain-Ordner, make |
| Editor | Thema, Schrift, Tabulator |
| Compiler | Liste mit Status; je Compiler: Weg (Automatisch / Nativ / Aminet über vamos), Ordner, Version, was fehlt, Aminet-Pfad |
| Werkzeuge | vamos (mit Python), amivcs, amivcs-gui |
| SDKs | wie heute |
| Emulator | FS-UAE, Shared-Ordner |

**Global, MUI:** Register „Allgemein“, „Compiler“, „Werkzeuge“, „SDK-Pfade“. Auf
„Compiler“ wählt ein Cycle den Compiler, darunter Ordner und Status. Kein
Weg-Umschalter, auf dem Amiga läuft alles direkt. Muss auf 640x256 passen.

**Projekt, beide:** Zeile „Compiler“ unter „Sprache“, nur sichtbar bei mehreren
Compilern für die Sprache. Ausgegraut wird nach den Fähigkeiten der Tabelle.

**Schlüssel:** stehen in der Tabelle, daher keine Migration. `toolchain/aceRoot`,
`toolchain/evoRoot`, `ENVARC:AmigaIDE/aceroot` und `evoroot` bleiben. Neue
heißen `<id>Root`, der Weg `toolchain/<id>Mode`.

## 5. Etappen

Jede Etappe baut, besteht alle Tests und ist mindestens ein Commit im Zweig.
Passende Änderungen an AGENTS.md und Doku gehören in dieselbe Etappe.

1. **Vorprüfung, ohne Produktcode.** C mit `-O=1023`: hängt es oder ist es nur
   langsam, welche Stufe ist brauchbar? NDK- und MUI-Projekt, Stack, Leerzeichen
   und Umlaute im Pfad, Python bei pip, pipx und uv. Ergebnisse in diesen Plan.
   **Danach entscheidet der Nutzer, ob C über vamos so weitergeht.**
2. **Tabellen** ohne sichtbare Änderung; Golden-Dateien bytegleich. Dazu
   unbekannte Sprache erhalten und ein vorhandener Fehler: `abs_path()`
   (`aide_makegen.c:16`) hält `D:/inc` für relativ.
3. **Runner, Auflösung, Erkennung;** `<id>Mode` wird gelesen; E-VO zieht um.
4. **Einrichtung ohne native Werkzeuge:** Quellen `vbcc_bin`, `ace_bin` in
   `sources.toml` (mit Prüfsumme), Ziel `acd-aminet-tools` nach
   `toolchain/amiga/<id>`. Heute hängt `acd-config` über ACE und SQLite an den
   vasm/vlink-Quellen. `acd-doctor` meldet fehlende native Programme nicht mehr
   als Fehler, wenn der andere Weg vollständig ist.
5. **vbcc/vasm/vlink über vamos.**
6. **ACE BASIC über vamos.**
7. **Qt-Dialoge.**
8. **MUI-Dialoge** und „Installation prüfen“.
9. **Abschluss:** `install.sh`, Installer-Texte, INSTALL, WINDOWS, beide
   Amiga-Guides; Prüfung auf Mac (Nutzer) und, wenn möglich, Linux.
10. **Probe mit PCQ Pascal**, erst nach eigener Freigabe.

## 6. Einen Compiler hinzufügen (danach)

1. Vorprüfung: läuft auf dem Amiga; läuft nativ oder unter vamos; Lizenz.
2. Eintrag in der Compiler-Tabelle, bei neuer Sprache auch dort.
3. `aide_makegen_<id>.c`, bei eigenem Format `aide_<id>diag.c`; in `sources.mk`.
4. Bei neuer Sprache: Hervorhebung, Symbole, Vorlage.
5. Quelle in `sources.toml`, Golden-Dateien, echter Build-Test.

| Kandidat | Stand (ungeprüft) |
|---|---|
| PCQ Pascal 2.1 | Aminet `dev/lang/PCQ21A` und `PCQ21B`; neue Sprache |
| DICE 3.16 | zweiter C-Compiler; Bezugsquelle und Lizenz klären |
| gcc | Amiga: alte Fassung, braucht vermutlich ixemul, unter vamos fraglich. PC: nativer Cross-Compiler. Der Aufbau erlaubt beides getrennt |

## 7. Wichtige Dateien

- **Kern:** `aide_makegen.c` (auch `aide_makegen_needs_stack_object()`),
  `aide_makegen_evo.c`, `aide_project.c`, `aide_toolchain.c`, `aide_diag.c`,
  `aide_templates_data.c` samt `tools/gen_templates.py`, `sources.mk`
- **Qt:** `SettingsDialog`, `AppSettings`, `BuildManager`,
  `ProjectSettingsDialog`, `ProjectAide`; verstreute Sprachabfragen in
  `MainWindow.cpp` (Dateifilter, ACE-Hilfe, Bibliotheken, Include-Pfade),
  `AddFileDialog`, `HighlighterFactory`, `SymbolIndexer`, Projektbaum
- **MUI:** `prefswindow.c`, `checkwindow.c`, `settingswindow.c`,
  `symbolindex.c`, `mainwindow.c` (u. a. `do_build`, Zeilen 758, 1363, 2484, 2932)
- **Bootstrap:** `CMakeLists.txt`, `sources.toml`, `acd_evo.py` als Vorlage, `acd_doctor.py`
- **Wiederverwenden:** `aide_sdk_check()`, `checkwindow_find_program()`,
  `AppSettings::vamosProgram()`, `aide_str_append_path()`, `tests/vamos_runs.h`
- **AGENTS.md anpassen:** „The host runs the patched ACE“, „vc needs `$VBCC`“,
  Absatz zu E-VO (Runner) und zu `migrateStaleSettings()`

## 8. Risiken

- **Tempo bei C** (siehe oben). `make -j` hilft nur bei mehreren Dateien und
  nicht bei E-VO, dessen Meldungen die Datei aus der vorigen Zeile beziehen.
- **vamos ändert sich:** Mindestversion prüfen und in der IDE nennen.
- **Ältere vasm/vlink im Aminet:** Version in den Einstellungen zeigen.
- **Linux auf ARM:** kein fertiges vamos-Paket.

## 9. Prüfung

- `cmake --build build`, `ctest`, `acd-doctor`, `amigaide-m68k`.
- Vorhandene Golden-Dateien bytegleich; neue für vbcc und ACE über vamos.
- Neue Tests: Auflösung (nur nativ, nur Aminet, beides, halb); `compilerId` und
  unbekannte Sprache hin und zurück, auch über den Speicherweg der MUI-IDE;
  Pfade mit Leerzeichen und Laufwerk; Meldungen zurück auf Projektpfade;
  ACE-Ordner im Aminet-Aufbau übersteht die Migration; jeder Compiler hat einen
  Amiga-Eintrag.
- `tst_templates` baut jede Vorlage auf beiden Wegen.
- Fremdnutzer-Lauf: frischer Klon, nur Aminet und vamos, ohne vasm/vlink-Quellen.
- MUI-Dialoge in FS-UAE oder am Amiga durch den Nutzer.
