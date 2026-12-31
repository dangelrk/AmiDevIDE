# Installing AmiDevIDE on Windows

*[Deutsche Fassung](WINDOWS.md)*

Step by step for Windows 10/11 (64 bit). You need neither Qt nor another
compiler beforehand, and only the parts you want to use:

| I want to … | Steps |
|---|---|
| view and edit projects | 1 |
| program in **Amiga E** (E-VO) | 1, 2, 3 |
| program in **C, assembler or ACE BASIC** | 1, 2, 4 |

The folders are examples. Use paths **without spaces**.

## 1. The IDE

Download `AmiDevIDE-Setup-<version>.exe` from the
[release page](https://github.com/dangelrk/AmiDevIDE/releases/latest) and run
it. The setup is not signed, so Windows may warn: *More info › Run anyway*. No
administrator rights are needed.

## 2. Helper programs

In the Command Prompt or PowerShell:

```
winget install Git.Git
winget install Python.Python.3.13
winget install 7zip.7zip
winget install BrechtSanders.WinLibs.POSIX.UCRT
```

- **Git** brings `rm`, `mv` and `mkdir`, which every build needs.
- **WinLibs** contains `make`, and for the toolchain `gcc`, `cmake` and
  `ninja`. Not needed if you have Qt with MinGW.
- **Python** and **7-Zip** run vamos and unpack LHA archives.

Then close and reopen your windows, the IDE as well.

**AmiDevIDE 0.10 only:** this version does not find `make` and Git's programs
by itself (newer ones do). So, once:

- Add `C:\Program Files\Git\usr\bin` to your `PATH` (Start, "Edit environment
  variables for your account", *Path*, *New*) and restart the IDE.
- In the IDE, choose `mingw32-make.exe` under *Options › Global Settings › make
  program*. `where mingw32-make` shows where it is.

## 3. Amiga E with E-VO

E-VO is an Amiga program; `vamos` runs it on Windows. The toolchain of step 4
is not needed for it.

1. Install vamos:

   ```
   python -m pip install --user pipx
   python -m pipx install "amitools[vamos]"
   ```

   It goes to `%USERPROFILE%\.local\bin`, where the IDE looks by itself.
2. Download [evo.lha](https://aminet.net/dev/e/evo.lha) and unpack it with
   7-Zip to `C:\Amiga\EVO`, which then contains `Bin\EVO` and `Modules`.
3. In the IDE, choose `C:\Amiga\EVO` under *Options › Global Settings › E-VO
   root*.
4. Try it: *New Project from Template… › Minimal Amiga E program (E-VO)*, then
   *Build*. The message "No toolchain at …" does not matter here.

## 4. Toolchain for C, assembler and ACE BASIC

vbcc, vasm, vlink and the SDKs cannot be included in the setup. They are built
from source once, which takes some minutes.

1. **Get vasm and vlink.** Since November 2026 the author no longer offers the
   sources for public download but sends them by email on request. The address
   is on the pages of
   [vasm](http://sun.hasenbraten.de/vasm/index.php?view=srcrel) and
   [vlink](http://sun.hasenbraten.de/vlink/index.php?view=srcrel). The script
   downloads everything else.
2. Open **Git Bash** (Start menu) and get AmiDevIDE:

   ```sh
   git clone https://github.com/dangelrk/AmiDevIDE.git /c/Amiga/AmiDevIDE
   cd /c/Amiga/AmiDevIDE
   mkdir -p var/downloads
   ```
3. Put `vasm.tar.gz` and `vlink.tar.gz`, unchanged, into
   `C:\Amiga\AmiDevIDE\var\downloads`.
4. Build, in the same Git Bash:

   ```sh
   export PATH="$(ls -d "$(cygpath -u "$LOCALAPPDATA")"/Microsoft/WinGet/Packages/BrechtSanders.WinLibs*/mingw64/bin | tail -1):/c/Program Files/7-Zip:$PATH"
   gcc --version && cmake --version && python --version     # all three must answer
   cmake -B build -G Ninja
   cmake --build build --target acd-toolchain
   cmake --build build --target acd-doctor
   ```

   It must end with `toolchain is usable`. Missing optional parts (Roadshow,
   Kickstart, FS-UAE) are not an error.
5. In the IDE, choose `C:\Amiga\AmiDevIDE\toolchain` under *Options › Global
   Settings › Toolchain root*.
6. Try it: *New Project from Template…*, a C template, then *Build*.

If you set up E-VO in step 3, leave it as it is. Alternatively
`cmake --build build --target acd-evo` puts it into the toolchain; *E-VO root*
then stays empty.

## If something does not work

| Message | What to do |
|---|---|
| `make was not found`, or just "Build failed" | install WinLibs (step 2) or set *make program* |
| `rm … not found`, `CreateProcess(NULL, rm …) failed` | Git for Windows is missing; with 0.10 extend the `PATH` (step 2) |
| `vamos … was not found` | step 3.1, then restart the IDE |
| `python` opens the Microsoft Store | Settings › Apps › App execution aliases: turn off `python.exe` and `python3.exe` |
| `vasm: not offered for public download` | the archives are missing in `var/downloads` (steps 4.1 and 4.3) |
| `No LHA extractor found` | 7-Zip is not in the `PATH`, see the `export` line in step 4.4 |

Running programs in the emulator and building the IDE itself from source:
[INSTALL.md](../INSTALL.md) (German), sections 7 and 3.

## What this was tested with

Windows 11, WinLibs GCC 16.2, Python 3.13, E-VO 3.10.0, amitools 0.11.0, vasm
2.0f, vlink 0.18a and the vbcc sources of 10 January 2026. The packages of
step 2 were downloaded directly for this, not through `winget`.
