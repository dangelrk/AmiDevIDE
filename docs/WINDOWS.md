# AmiDevIDE unter Windows installieren

*[English version](WINDOWS_en.md)*

Schritt für Schritt für Windows 10/11 (64 Bit). Qt oder ein anderer Compiler
muss nicht vorhanden sein. Du brauchst nur die Teile, die du benutzen willst:

| Ich möchte … | Schritte |
|---|---|
| Projekte ansehen und bearbeiten | 1 |
| in **Amiga E** programmieren (E-VO) | 1, 2, 3 |
| in **C, Assembler oder ACE BASIC** programmieren | 1, 2, 4 |

Die Ordner sind Beispiele. Nimm Pfade **ohne Leerzeichen**.

## 1. Die IDE

`AmiDevIDE-Setup-<version>.exe` von der
[Release-Seite](https://github.com/dangelrk/AmiDevIDE/releases/latest) laden
und starten. Das Setup ist nicht signiert, Windows warnt eventuell: *Weitere
Informationen › Trotzdem ausführen*. Adminrechte sind nicht nötig.

## 2. Hilfsprogramme

In der Eingabeaufforderung oder PowerShell:

```
winget install Git.Git
winget install Python.Python.3.13
winget install 7zip.7zip
winget install BrechtSanders.WinLibs.POSIX.UCRT
```

- **Git** bringt `rm`, `mv` und `mkdir` mit, die jeder Build braucht.
- **WinLibs** enthält `make`, für die Toolchain auch `gcc`, `cmake` und `ninja`.
  Wer Qt mit MinGW installiert hat, braucht es nicht.
- **Python** und **7-Zip** führen vamos aus und entpacken LHA-Archive.

Danach die Fenster schließen und neu öffnen, auch die IDE.

**Nur bei AmiDevIDE 0.10:** Diese Version findet `make` und die Programme von
Git nicht selbst (neuere schon). Deshalb einmalig:

- `C:\Program Files\Git\usr\bin` in den `PATH` aufnehmen (Start, „Umgebungsvariablen
  für dieses Konto bearbeiten“, *Path*, *Neu*) und die IDE neu starten.
- In der IDE unter *Options › Global Settings › make program* die Datei
  `mingw32-make.exe` wählen. `where mingw32-make` zeigt, wo sie liegt.

## 3. Amiga E mit E-VO

E-VO ist ein Amiga-Programm; `vamos` führt es unter Windows aus. Eine
Toolchain (Schritt 4) ist dafür nicht nötig.

1. vamos installieren:

   ```
   python -m pip install --user pipx
   python -m pipx install "amitools[vamos]"
   ```

   Es landet in `%USERPROFILE%\.local\bin`, dort sucht die IDE von selbst.
2. [evo.lha](https://aminet.net/dev/e/evo.lha) laden und mit 7-Zip nach
   `C:\Amiga\EVO` entpacken. Darin liegen dann `Bin\EVO` und `Modules`.
3. In der IDE unter *Options › Global Settings › E-VO root* den Ordner
   `C:\Amiga\EVO` wählen.
4. Ausprobieren: *New Project from Template… › Minimal Amiga E program (E-VO)*,
   dann *Build*. Der Hinweis „No toolchain at …“ stört dabei nicht.

## 4. Toolchain für C, Assembler und ACE BASIC

vbcc, vasm, vlink und die SDKs dürfen dem Setup nicht beiliegen. Sie werden
einmal aus den Quellen gebaut, das dauert einige Minuten.

1. **vasm und vlink besorgen.** Der Autor bietet die Quellen seit November
   2026 nicht mehr öffentlich an, schickt sie aber auf Anfrage per Mail. Die
   Adresse steht auf den Seiten zu
   [vasm](http://sun.hasenbraten.de/vasm/index.php?view=srcrel) und
   [vlink](http://sun.hasenbraten.de/vlink/index.php?view=srcrel). Alles
   andere lädt das Skript selbst.
2. Die **Git-Bash** öffnen (Startmenü) und AmiDevIDE holen:

   ```sh
   git clone https://github.com/dangelrk/AmiDevIDE.git /c/Amiga/AmiDevIDE
   cd /c/Amiga/AmiDevIDE
   mkdir -p var/downloads
   ```
3. `vasm.tar.gz` und `vlink.tar.gz` unverändert nach
   `C:\Amiga\AmiDevIDE\var\downloads` legen.
4. In derselben Git-Bash bauen:

   ```sh
   export PATH="$(ls -d "$(cygpath -u "$LOCALAPPDATA")"/Microsoft/WinGet/Packages/BrechtSanders.WinLibs*/mingw64/bin | tail -1):/c/Program Files/7-Zip:$PATH"
   gcc --version && cmake --version && python --version     # alle drei müssen antworten
   cmake -B build -G Ninja
   cmake --build build --target acd-toolchain
   cmake --build build --target acd-doctor
   ```

   Am Ende muss `toolchain is usable` stehen. Fehlende optionale Teile
   (Roadshow, Kickstart, FS-UAE) sind kein Fehler.
5. In der IDE unter *Options › Global Settings › Toolchain root* den Ordner
   `C:\Amiga\AmiDevIDE\toolchain` wählen.
6. Ausprobieren: *New Project from Template…*, eine C-Vorlage, dann *Build*.

Kam E-VO schon in Schritt 3 dazu, bleibt es dabei. Alternativ legt
`cmake --build build --target acd-evo` es in die Toolchain; *E-VO root* bleibt
dann leer.

## Wenn etwas nicht geht

| Meldung | Abhilfe |
|---|---|
| `make was not found` oder nur „Build failed“ | WinLibs installieren (Schritt 2) oder *make program* eintragen |
| `rm … not found`, `CreateProcess(NULL, rm …) failed` | Git for Windows fehlt; bei 0.10 den `PATH` ergänzen (Schritt 2) |
| `vamos … was not found` | Schritt 3.1, danach die IDE neu starten |
| `python` öffnet den Microsoft Store | Einstellungen › Apps › App-Ausführungsaliase: `python.exe` und `python3.exe` ausschalten |
| `vasm: not offered for public download` | die Archive fehlen in `var/downloads` (Schritt 4.1 und 4.3) |
| `No LHA extractor found` | 7-Zip fehlt im `PATH`, siehe die `export`-Zeile in Schritt 4.4 |

Programme im Emulator starten: [INSTALL.md, Abschnitt 7](../INSTALL.md).
Die IDE selbst aus den Quellen bauen: [INSTALL.md, Abschnitt 3](../INSTALL.md).

## Womit das getestet ist

Windows 11, WinLibs GCC 16.2, Python 3.13, E-VO 3.10.0, amitools 0.11.0,
vasm 2.0f, vlink 0.18a und die vbcc-Quellen vom 10.01.2026. Die Pakete aus
Schritt 2 wurden dafür direkt geladen, nicht über `winget`.
