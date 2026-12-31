#!/usr/bin/env python3
"""Install E-VO, the Amiga E compiler, for the IDE's E-VO projects.

    acd_evo.py [--force]

Unpacks the Aminet archive (source id `evo`) into toolchain/sdk/EVO, as it is:
Bin/EVO, Modules/, Docs/, Src/.  E-VO is an Amiga program; on this computer
vamos from amitools runs it.  This script only looks for vamos and says how to
get it -- it installs nothing outside the toolchain.

Optional, and not part of acd-toolchain:  cmake --build build --target acd-evo
Only E-VO is supported, no other Amiga E compiler.
"""

import argparse
import json
import re
import shutil
from pathlib import Path

from acd_common import (
    BUILD, DOWNLOADS, SOURCES_LOCK, TOOLCHAIN_BIN, TOOLCHAIN_SDK, EXEEXT,
    ensure_dirs, fail, info, ok, rel, rmtree, step, warn,
)
from acd_extract import extract

SOURCE_ID = "evo"
TARGET = TOOLCHAIN_SDK / "EVO"
STAMP = TARGET / ".acd-build"
WORK = BUILD / "evo"

VAMOS_HINT = ("install it with  python -m pip install --user pipx  and  "
              "python -m pipx install \"amitools[vamos]\"" if EXEEXT else
              "install it with  pipx install 'amitools[vamos]'  "
              "or  uv tool install 'amitools[vamos]'")


def find_vamos() -> str | None:
    """Where the IDE looks too (AppSettings::vamosProgram)."""
    places = [TOOLCHAIN_BIN, None, Path.home() / ".local" / "bin",
              Path("/opt/homebrew/bin"), Path("/usr/local/bin")]
    for place in places:
        hit = shutil.which("vamos" + EXEEXT, path=str(place) if place else None)
        if hit:
            return hit
    return None


def evo_version(root: Path) -> str:
    """"v3.10.0" from the compiler's own banner, "" if it has none."""
    data = (root / "Bin" / "EVO").read_bytes()
    m = re.search(rb"Linker/PP[\s\xa0]v([0-9][0-9A-Za-z.\-]*)", data)
    return m.group(1).decode("latin-1") if m else ""


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__,
                                 formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--force", action="store_true", help="install even if up to date")
    args = ap.parse_args()

    step("Installing E-VO (Amiga E)")
    lock = json.loads(SOURCES_LOCK.read_text()) if SOURCES_LOCK.exists() else {}
    entry = lock.get(SOURCE_ID, {})
    archive = DOWNLOADS / entry.get("filename", "evo.lha")
    if not archive.is_file():
        fail(f"no E-VO archive in {rel(DOWNLOADS)}", "run acd_fetch.py --only evo")

    want = entry.get("sha256", "")
    if (not args.force and want and STAMP.is_file() and STAMP.read_text().strip() == want
            and (TARGET / "Bin" / "EVO").is_file()):
        ok(f"E-VO {evo_version(TARGET)} up to date: {rel(TARGET)}")
    else:
        if WORK.exists():
            rmtree(WORK)
        extract(archive, WORK)
        found = [p.parent.parent for p in WORK.rglob("EVO")
                 if p.is_file() and p.parent.name == "Bin"]
        if not found or not (found[0] / "Modules").is_dir():
            fail(f"{archive.name} has no Bin/EVO with Modules beside it")
        ensure_dirs(TARGET.parent)
        if TARGET.exists():
            rmtree(TARGET)
        shutil.move(str(found[0]), str(TARGET))
        if WORK.exists():
            rmtree(WORK)
        STAMP.write_text(want + "\n")
        ok(f"E-VO {evo_version(TARGET)} installed to {rel(TARGET)}")

    vamos = find_vamos()
    if vamos:
        ok(f"vamos: {vamos}")
    else:
        warn("vamos not found -- E-VO projects can be edited but not built here")
        info(VAMOS_HINT)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
