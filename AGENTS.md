# AmiDevIDE — conventions and pitfalls

Read this before changing anything. Most of it is hard-won: the traps below
were each found by something breaking, and several of them fail silently.

## Layout

| | |
|---|---|
| `bootstrap/` | Python: fetch, build the tools, generate the configs |
| `templates/` | what the bootstrap instantiates — never edit the generated copy |
| `ide/core/` | portable C99. No Qt, no MUI, no platform assumptions |
| `ide/qt/` | Qt 6 frontend. Thin adapters over `core/` |
| `ide/amiga/` | MUI frontend, built with vbcc for m68k |
| `compilers/acebasic/` | ACE BASIC **patch series** only — upstream is fetched |
| `emulator/` | FS-UAE runner |
| `toolchain/`, `var/` | **generated**, gitignored. Never commit anything here |

## The architecture, in one sentence

All logic lives headless in C99 under `ide/core/`; the Qt and MUI frontends
call the same `aide_*` functions and build their widgets natively. There is
deliberately **no GUI abstraction layer** between them — don't add one.

Platform differences go through backend pairs
(`aide_fs_posix.c` ↔ `aide_fs_amiga.c`, `aide_regex_posix.c` ↔
`aide_regex_amiga.c`) chosen by the build system, plus the `AideMakeDialect`
enum. Follow that pattern rather than inventing another.

## Things that will bite you

**There is one NDK and one MUI: NDK 3.2 and MUI 3.8.** Don't add another
version of either, not in the registry, the UI or the docs.
`tst_sdkregistry` asserts that the retired ids stay out of the registry, and
`acd-doctor` flags their directories if an old toolchain still has them.

**SDK selection is one list, and every entry is optional.** `sdks.selected`
holds registry ids in include-search order. Not even the NDK is mandatory: a
program that drives the hardware directly needs no system headers.

**An SDK is its name and version, case-insensitively.** Its id comes from
`aide_sdk_make_id()` ("Foo Lib" + "1.2" -> `foo-lib-1.2`), never typed in,
and every id comparison ignores case -- that is what lets a project move
between the Qt and MUI IDEs. A project's id is served by that SDK or the
newest installed one of the same name at least that new:
`aide_sdk_list_resolve()` (Qt: `SdkRegistry::resolve()`). Use it for
everything that builds or indexes, and `find()` only for the SDK's own
identity. Only an older version blocks; a newer major version builds and
is warned about on project load (`aide_sdk_list_major_upgrades()`). The
project keeps the id it asked for, also through OK in either settings
dialog -- no paths, and no silent upgrade, ever go into an .aproj. Beyond the built-ins, an SDK describes itself
with an `AmiDevSDK.json` (paths relative to its directory), found under
`toolchain/sdk/*/` and `SDK:*/` by `aide_sdk_append_from_manifests()`. An id
the registry does not know is reported on project load and at build start,
kept in the project, and skipped when the Makefile is generated.

**A built-in SDK can live in a directory of the user's choosing**
("Work:NDK32" instead of "SDK:NDK_3.2"). `aide_sdk_list_set_root()` moves
its rootDir and every path below it, dropping leading drawers of a part
that is not there (MUI's Developer drawer copied on its own). Optional per
SDK, kept by the frontend only: QSettings `sdkRoots/<id>` (Qt,
`SdkRegistry::reload(root, overrides)`), `ENVARC:AmigaIDE/sdkroot-<id>`
(MUI, `prefs_apply_sdk_roots()`). Apply it right after
`aide_sdk_append_builtins()`, before the manifests. Never in an .aproj.

**Adding a file to `ide/core/src/` means editing `ide/core/sources.mk`,
and only that.** CMake and both Amiga Makefiles read it. This used to be
three separate lists and they had drifted: the native Amiga Makefile was
missing two ACE BASIC files for months.

**`(void)x;` does not work in code vbcc compiles.** It reports warning 153,
"statement has no effect". Leave the parameter unreferenced and say why in a
comment.

**vbcc's `dtgen` is an interactive questionnaire.** Nine questions about host
integer widths, asked before vbcc can be compiled at all. `acd_build_tools.py`
feeds it newlines to accept the defaults, then asserts the resulting `dt.h`
describes 32-bit `long` and 32-bit pointers — a wrong answer mistypes the
entire compiler silently instead of failing.

**vc needs `$VBCC` set.** It resolves `+aos68k` to `$VBCC/config/aos68k` and
execs `vbccm68k`, `vasmm68k_mot` and `vlink` by bare name through `PATH`.
Without it you get "No config file!", which reads like a broken binary.
`toolchain/setenv.sh` sets both; a Makefile that invokes vc must too.

**Never check in a config with a `~` in it.** vc execs its tools directly, not
through a shell, so `~` never expands. That is why `templates/vc-config/*.in`
exist and `acd_doctor.py` checks the generated output for stray `~` and `$`.

**No third-party code is checked in.** Not ACE, not vbcc/vasm/vlink, not
NDK/MUI headers, autodocs, libraries, manuals, ROMs or disk images. Anything
from outside goes through `bootstrap/sources.toml` and lands in the ignored
`var/` or `toolchain/`. The only exception is `ide/core/vendor/parson.*`
(MIT), listed in `THIRD_PARTY_NOTICES.md`.

**ACE BASIC is upstream 3.0.1 plus `compilers/acebasic/patches/`.**
`bootstrap/acd_ace.py` (target `acd-ace-src`) checks the archive's sha256,
unpacks it to `var/src/acebasic/`, commits it as tag `upstream` and applies
the series with `git am`. Change ACE there, commit, and export with
`git format-patch --no-signature --zero-commit -N upstream..` back into
`compilers/acebasic/patches/`. Never edit the patch files by hand, never
fork or submodule upstream. Moving to a new upstream release:
`compilers/acebasic/UPDATING.md`.

**The host runs the patched ACE, the Amiga ACE as shipped.** The Makefile
dialect decides, never the `.aproj`: the host dialect uses `yap -g`,
`ace -0` and `$(VBCC)/sdk/ACE`; the AmigaDOS dialect uses `ACE:bin`,
`ACElib:`, no `-g`, and for 68000 an `OPTION 2-` joined in front of the
preprocessed text. `tst_makefilegenerator` pins both.

**ACE can live outside its default place.** `aide_toolchain_set_ace_root()`;
QSettings `toolchain/aceRoot` (Qt, layout `bin/ace` + `sdk/ACE`),
`ENVARC:AmigaIDE/aceroot` (MUI, layout `bin/ace` + `lib`). ACE as shipped has
`ACE:`, `ACEbmaps:` and `ACEinclude:` compiled in, so the MUI IDE sets missing
assigns from the root before a BASIC build and never changes existing ones.

**Amiga E means E-VO, and only E-VO.** Say "E-VO" in every visible text; no
fallback to `ec` or other E compilers. Project language id is `"evo"`. The
compiler, optional, comes from the target `acd-evo` (`toolchain/sdk/EVO`); on
the host `vamos` runs it. Settings: QSettings `toolchain/evoRoot` and
`toolchain/vamos`, `ENVARC:AmigaIDE/evoroot`. Facts that
`aide_makegen_evo.c` is built around, all checked with 3.8.1 and 3.10.0:

- `MODULE '*x'` is looked up in the *current directory*, not beside the
  source as E-VO's manual says. So E-VO runs in the source's directory.
- Its resident module cache is keyed by the relative name and hands out stale
  modules, even another project's. Always pass `IGNORECACHE`.
- It returns 5 on errors, which does not stop make on the Amiga. The rules
  delete the old output first and check for the new one afterwards.
- There is no option for the output name; the program is copied to `TARGET`.
- Messages take two lines and name no file. `aide_evodiag.c` takes the file
  from the `[n/m] path.e` line the Makefile prints before each call.

On the Amiga a program started from Workbench does not see the path set in
User-Startup, so without an E-VO root the MUI IDE also looks beside
`EModules:` (`checkwindow_find_evo()`).

`tst_evo` pins all this and does a real build when E-VO and vamos are there.

**`LONG` is exactly 32 bits on the host and `long` under vbcc.** After any
change to ACE's `src/ace/c/`, run **both**:

```sh
cd var/src/acebasic/src/make
make -f Makefile-host
make -f Makefile-host amiga-check
```

Format conversions need explicit `(long)` casts with `%ld`. Only the
cross-build catches the mismatch.

**ACE keyword changes touch five files** in the ACE tree (so: a patch). The
four dictionaries under `IDE/CubicIDE-ACE/add-ons/ace/syntax/` plus
`docs/quickref.txt`. `ide/core/src/aide_basic_keywords.c` is generated from
them by `ide/core/tools/gen_basic_keywords.sh`, which reads
`var/src/acebasic/` by default.

**`ide/amiga/Makefile.amiga` uses explicit per-file rules on purpose.** No
pattern rules, no wildcards in prerequisites — see the reasoning in its
header. The rules are now emitted from `sources.mk` by `$(foreach)/$(eval)`,
which is plain variable expansion and unaffected by gnu_make_amiga.

**`CMAKE_SOURCE_DIR` inside `ide/` means the repository root**, not `ide/`,
because of the superbuild. Use `AMIGAIDE_ROOT`.

**QSettings outlives the tree it describes.** The IDE stores the toolchain
root, and moving or rebuilding the toolchain leaves it pointing at nothing --
the first sign of which is `make` reporting "No such file or directory" for
vc. `AppSettings::migrateStaleSettings()` repairs that at startup; extend it
whenever you add a setting that holds a path. `AppSettings::detectToolchainRoot()`
finds the tree from the executable's own location, so a changed default alone
never reaches an existing installation.

**On macOS, never deploy the bare `amigaide` executable.** macdeployqt rewrites
its rpath to `@executable_path/../Frameworks`, which only resolves inside the
bundle; copied to `toolchain/bin` it fails with "Library not loaded:
@rpath/QtWidgets.framework". `toolchain/bin/amigaide` is a launcher script
that execs the bundle.

**Version numbers have two parts.** `AMIGAIDE_VERSION_STRING` is
version.revision ("0.1", "0.10"): the Amiga's `Version` command and the
Installer compare exactly two numbers, so "0.1.1" would not count as newer.

**The Amiga release goes through `amiga-release`.** `tools/release/` holds
copies of AmiCloudCore's packing tools (LhA writer, icon writer, guide and
Aminet-readme checks); `install/amiga/` the installer, readmes and icon
layout. Text the Amiga shows (MUI strings, the guide, installer, ReadMe)
is ISO-8859-1: in C sources write umlauts as octal escapes (`\344`),
never as UTF-8 bytes.

**AmiVCS is an external tool, never linked.** Version control runs the
`amivcs` program for every operation (like vc or ace). `ide/core/src/aide_vcs.c`
builds the jobs (arguments in files: `--args-from`, `commit -F`, so no
AmigaDOS quoting) and parses `--porcelain-out` (format 1); Qt runs them in
`qt/vcs/VcsRunner`, MUI in `amiga/src/vcs/vcspanel.c` (SystemTagList with
NP_CurrentDir, result file polled). The IDE never converts names: amivcs
speaks the local codeset. `tst_vcs`/`tst_vcsrunner` run against a real
amivcs when `AIDE_TEST_AMIVCS` points to one. Editor state lives in
`<project>.aproj.user`, never in the `.aproj`.

## Before you commit

```sh
cmake --build build                 # Qt IDE
cd build && ctest                   # 17 suites, all must pass
cmake --build build --target acd-doctor
```

If you touched `ide/core/` or `ide/amiga/`, also:

```sh
cmake --build build --target amigaide-m68k
file ide/amiga/bin/amigaide         # AmigaOS loadseg()ble executable/binary
```

`tst_autodocindex` and `tst_sfdindex` read real NDK data and skip themselves
when the toolchain has not been bootstrapped. A skip is fine; a failure is not.

## Verified vs. not

macOS is fully verified, including a bootstrap from an empty tree. Linux and
Windows build everything from source and are structurally identical, but have
not been run end to end — `acd-doctor` is the way to find out.

`ide/amiga/Makefile.amiga` (native on-Amiga build) is verified only as far as
its compile rules, exercised on the host. The `makedir`/`delete` recipes, the
`vbcc:`/`SDK:` assigns and the final link need a real Amiga.
