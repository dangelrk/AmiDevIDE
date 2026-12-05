#!/usr/bin/env python3
"""Install the downloadable SDKs into toolchain/sdk/.

NDK 3.2, MUI 3.8, MCC (NList and TextEditor), reqtools, regex, AmiSSL v6 and
PosixLib have an authoritative download; this script unpacks those and
normalises their directory names to what the IDE's SDK registry expects.
Roadshow is installed too when its archive was put into var/downloads/ by hand
(its site has no direct link); otherwise acd_seed_from_legacy.py can supply it.

SQLite3 is not installed from its archive: the libsqlite3.a in there is built
with gcc 3.4.0 for libnix, not for vbcc.  acd_sqlite.py builds it with vbcc
from the same archive instead.

    acd_install_sdk.py [--force]
"""

import argparse
import shutil
from pathlib import Path

from acd_common import (
    DOWNLOADS, TOOLCHAIN_SDK, TOOLCHAIN_TARGETS, VAR,
    ensure_dirs, fail, info, ok, rel, step, warn,
)
from acd_extract import extract

#: key -> how one SDK under toolchain/sdk/ is assembled.
#:
#: "parts" lists the archives it is unpacked from, as (source id in
#: sources.toml, glob patterns in var/downloads/, archive root to strip): the
#: single folder some archives wrap everything in.  Several parts are merged
#: into one tree.  "keep", if given, is what survives of each part; the MCC
#: archives also carry binaries for six platforms, demos and catalogs.
#: "rename" maps a kept directory to the name it gets in the installed tree.
#: "fixups" are text replacements (file, broken text, fixed text) for bugs in
#: a vendor's files; one whose broken text is gone is skipped with a note.
SDKS = {
    "ndk32": {
        "dir": "NDK_3.2",
        "parts": [("ndk32", ["NDK3.2*.lha", "NDK_3.2*.lha"], None)],
        # 12 MB of wget/tcpdump sources that no build here ever touches
        "prune": ["SANA+RoadshowTCP-IP/source_code"],
        "expect": ["Include_H", "Include_I", "lib", "FD", "SFD", "Autodocs"],
    },
    "mui38": {
        "dir": "MUI_3.8",
        "parts": [("mui38", ["mui38dev*.lha"], "MUI")],
        "prune": [],
        "expect": ["Developer/C/Include", "Developer/FD", "Developer/Autodocs"],
    },
    # The MUI IDE includes NList, NListview, NListtree and TextEditor.
    "mcc": {
        "dir": "MCC",
        "parts": [("mcc_nlist", ["MCC_NList-*.lha"], "MCC_NList"),
                  ("mcc_texteditor", ["MCC_TextEditor-*.lha"], "MCC_TextEditor")],
        "keep": ["Developer/C/include", "Developer/Autodocs"],
        "prune": [],
        "expect": ["Developer/C/include/mui/NList_mcc.h",
                   "Developer/C/include/mui/NListview_mcc.h",
                   "Developer/C/include/mui/NListtree_mcc.h",
                   "Developer/C/include/mui/TextEditor_mcc.h",
                   "Developer/Autodocs/MCC"],
    },
    "reqtools": {
        "dir": "reqtools",
        "parts": [("reqtools_dev", ["ReqToolsDev*.lha"], "ReqTools")],
        "keep": ["include", "fd", "doc"],
        "prune": [],
        "expect": ["include/libraries/reqtools.h", "fd/reqtools_lib.fd"],
    },
    # Ranieri's POSIX regex.library; its SAS/C headers are the generic ones.
    "regex": {
        "dir": "regex",
        "parts": [("regex_ranieri", ["regex_ranieri*.lha"], "regex")],
        "keep": ["SASCinclude", "fd", "Docs"],
        "rename": {"SASCinclude": "include"},
        "prune": [],
        "expect": ["include/libraries/regex.h", "include/proto/regex.h",
                   "fd/regex_lib.fd"],
    },
    # AmiSSL v6 (OpenSSL 4.x).  Programs built against it call
    # InitAmiSSLMaster(AMISSL_CURRENT_VERSION) and need AmiSSL v6 on the Amiga.
    "amissl": {
        "dir": "AmiSSL-v6",
        "parts": [("amissl_sdk", ["AmiSSL-v6*-SDK.lha"], "AmiSSL")],
        "keep": ["Developer/include", "Developer/lib/AmigaOS3", "Developer/fd",
                 "Developer/sfd", "Developer/Autodocs"],
        "prune": [],
        # AmiSSL 6.2: the generated vbcc inline for OPENSSL_sk_set_cmp_thunks
        # mangles the nested function-pointer parameter, so every file that
        # includes <proto/amissl.h> fails with "declaration-specifiers
        # expected".  The signature is the one in openssl/stack.h.
        "fixups": [(
            "Developer/include/inline/amissl_protos.h",
            'OPENSSL_STACK * __OPENSSL_sk_set_cmp_thunks(__reg("a6") struct Library * , '
            '__reg("a0") OPENSSL_STACK * st , __reg("a1") int (*c_thunk)(int  '
            '(*,const void *,const void *) ) )(const void *,const void *) =  '
            '"\\tjsr\\t-32004(a6)";',
            'OPENSSL_STACK * __OPENSSL_sk_set_cmp_thunks(__reg("a6") struct Library * , '
            '__reg("a0") OPENSSL_STACK * st , __reg("a1") int (*c_thunk)(int '
            '(*)(const void *, const void *), const void *, const void *)) = '
            '"\\tjsr\\t-32004(a6)";',
        )],
        "expect": ["Developer/include/proto/amissl.h",
                   "Developer/lib/AmigaOS3/libamisslstubs.a"],
    },
    "posixlib": {
        "dir": "PosixLib",
        "parts": [("posixlib", ["vbcc_PosixLib*.lha"], "PosixLib")],
        "keep": ["include", "AmigaOS3"],
        "prune": [],
        "expect": ["include/unistd.h", "AmigaOS3/posix.lib"],
    },
    # Manual download (see sources.toml); skipped with a hint when absent.
    "roadshow": {
        "dir": "Roadshow",
        "parts": [("roadshow_sdk", ["Roadshow-SDK-*.lha"], None)],
        "keep": ["include", "netinclude", "sfd", "doc"],
        "prune": [],
        "optional": True,
        "expect": ["netinclude/proto/bsdsocket.h", "sfd/bsdsocket_lib.sfd"],
    },
}

#: SDKs with no download; acd_seed_from_legacy.py provides them.
SEEDED = ["Roadshow"]


def _find_archive(source_id: str, patterns: list[str]) -> Path | None:
    for pattern in patterns:
        hits = sorted(DOWNLOADS.glob(pattern))
        if hits:
            return hits[-1]
    return None


def _drop_amiga_icons(root: Path) -> int:
    """Remove Workbench .info files, which are noise on a host filesystem."""
    n = 0
    for info_file in root.rglob("*.info"):
        if info_file.is_file():
            info_file.unlink()
            n += 1
    return n


def _unpack_part(label: str, source_id: str, patterns: list[str],
                 strip: str | None, keep: list[str] | None,
                 staging: Path) -> Path | None:
    """Unpack one archive into staging and return the root of its payload."""
    archive = _find_archive(source_id, patterns)
    if not archive:
        return None
    wanted = None
    if keep:
        prefixes = [f"{strip}/{k}/" if strip else f"{k}/" for k in keep]
        def wanted(rel: str) -> bool:
            return any(rel.startswith(p) for p in prefixes)
    info(f"{label:12s} unpacking {archive.name}")
    extract(archive, staging, wanted=wanted)
    if not strip:
        return staging
    inner = staging / strip
    if not inner.is_dir():
        fail(f"{archive.name}: expected a top-level {strip}/ directory")
    return inner


def install_sdk(key: str, spec: dict, force: bool) -> bool:
    target = TOOLCHAIN_SDK / spec["dir"]
    if target.exists() and not force:
        info(f"{spec['dir']:12s} already installed: {rel(target)}")
        return True

    staging = VAR / "stage" / key
    if staging.exists():
        shutil.rmtree(staging)
    root = staging / "merged"
    ensure_dirs(root)
    for source_id, patterns, strip in spec["parts"]:
        part = _unpack_part(spec["dir"], source_id, patterns, strip,
                            spec.get("keep"), staging / source_id)
        if part is None:
            shutil.rmtree(staging, ignore_errors=True)
            if spec.get("optional"):
                info(f"{spec['dir']:12s} skipped: no {source_id} archive in "
                     f"{rel(DOWNLOADS)} (manual download, see docs/SOURCES.html)")
                return True
            warn(f"{spec['dir']:12s} no {source_id} archive in {rel(DOWNLOADS)} "
                 "-- run acd_fetch.py")
            return False
        for sub in spec.get("keep") or ["."]:
            if (part / sub).is_dir():
                dest = root / spec.get("rename", {}).get(sub, sub)
                shutil.copytree(part / sub, dest, dirs_exist_ok=True)
    icons = _drop_amiga_icons(root)

    for pruned in spec["prune"]:
        victim = root / pruned
        if victim.exists():
            size = sum(f.stat().st_size for f in victim.rglob("*") if f.is_file())
            shutil.rmtree(victim)
            info(f"{'':12s} pruned {pruned} ({size >> 20} MB, unused sources)")

    if icons:
        info(f"{'':12s} removed {icons} Workbench .info files")

    for path, broken, fixed in spec.get("fixups", []):
        f = root / path
        if not f.is_file():
            warn(f"{'':12s} fixup target {path} is missing")
            continue
        # bytes, so line endings stay as the vendor shipped them
        data = f.read_bytes()
        b, x = broken.encode("latin-1"), fixed.encode("latin-1")
        if b in data:
            f.write_bytes(data.replace(b, x))
            info(f"{'':12s} fixed {path}")
        else:
            info(f"{'':12s} fixup for {path} not needed (vendor file changed)")

    missing = [d for d in spec["expect"] if not (root / d).exists()]
    if missing:
        fail(f"{spec['dir']}: unexpected archive layout, missing {', '.join(missing)}")

    if target.exists():
        shutil.rmtree(target)
    ensure_dirs(target.parent)
    shutil.move(str(root), str(target))
    shutil.rmtree(staging, ignore_errors=True)

    files = sum(1 for _ in target.rglob("*") if _.is_file())
    ok(f"{spec['dir']:12s} installed to {rel(target)} ({files:,} files)")
    return True


def install_vbcc_target(force: bool) -> bool:
    """The prebuilt vbcc C runtime for m68k-amigaos (headers + libs)."""
    target = TOOLCHAIN_TARGETS / "m68k-amigaos"
    if (target / "lib" / "vc.lib").exists() and not force:
        info(f"{'m68k target':12s} already installed: {rel(target)}")
        return True

    archive = _find_archive("vbcc_target_m68k", ["vbcc_target_m68k-amigaos.lha"])
    if not archive:
        warn(f"{'m68k target':12s} no archive in {rel(DOWNLOADS)} -- run acd_fetch.py")
        return False

    staging = VAR / "stage" / "vbcc_target"
    if staging.exists():
        shutil.rmtree(staging)
    info(f"{'m68k target':12s} unpacking {archive.name}")
    extract(archive, staging)
    _drop_amiga_icons(staging)

    # The archive wraps everything in vbcc_target_m68k-amigaos/, but that name
    # has changed across releases -- locate the payload rather than assume it.
    candidates = [p for p in staging.rglob("targets/m68k-amigaos") if p.is_dir()]
    if not candidates:
        fail(f"{archive.name}: no targets/m68k-amigaos/ anywhere in the archive")
    src = candidates[0]
    for need in ("include", "lib"):
        if not (src / need).is_dir():
            fail(f"{archive.name}: targets/m68k-amigaos/{need} is missing")

    if target.exists():
        shutil.rmtree(target)
    ensure_dirs(target.parent)
    shutil.move(str(src), str(target))
    shutil.rmtree(staging, ignore_errors=True)

    ok(f"{'m68k target':12s} installed to {rel(target)}")
    return True


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--force", action="store_true", help="reinstall even if present")
    args = ap.parse_args()

    ensure_dirs(TOOLCHAIN_SDK, TOOLCHAIN_TARGETS)

    step("Installing SDKs")
    good = True
    good &= install_vbcc_target(args.force)
    for key, spec in SDKS.items():
        good &= install_sdk(key, spec, args.force)

    missing_seeded = [d for d in SEEDED if not (TOOLCHAIN_SDK / d).exists()]
    if missing_seeded:
        warn("SDKs without an upstream download are not installed yet: "
             + ", ".join(missing_seeded))
        info("run: python3 bootstrap/acd_seed_from_legacy.py")

    return 0 if good else 1


if __name__ == "__main__":
    raise SystemExit(main())
