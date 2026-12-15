"""Build braids.pack with an open-field checkout's tools, headers and pinned Blackfin toolchain.

The pack's sources live here, outside open-field, so the build copies what it needs of open-field (tools/, linker/,
profiles/, module/ and open-xy's tooling and toolchain) and this folder into a fresh work folder, and runs open-field's
own pack tool there. Nothing is written into the open-field checkout.

    python -I braids/build.py --open-field <open-field checkout> --out <new folder>
    python -I braids/build.py --open-field <open-field checkout> --out <new folder> --make

--make first writes braids_card.s again from recipe.json (do this after changing the recipe), then builds.
The open-field checkout needs its toolchain: `python open-xy/sdk.py toolchain fetch` inside it (docs/build.md).
"""
import argparse
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
OURS = ["recipe.json", "braids.cpp", "braids_port.h", "braids_tables.h", "pitch.h", "braids_art.h", "braids_card.s",
        "glass_wave.json", "fold_bass.json"]


def run(work, words):
    print("  " + " ".join(words))
    done = subprocess.run([sys.executable, "-I"] + words, cwd=work)
    if done.returncode:
        raise SystemExit("failed: %s" % " ".join(words))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--open-field", required=True, help="an open-field checkout with open-xy/local/toolchain fetched")
    ap.add_argument("--out", required=True, help="a new or empty folder: the work folder and braids.pack go here")
    ap.add_argument("--make", action="store_true", help="write braids_card.s from recipe.json first")
    args = ap.parse_args(argv)
    source = os.path.abspath(args.open_field)
    toolchain = os.path.join(source, "open-xy", "local", "toolchain")
    if not os.path.isdir(toolchain):
        raise SystemExit("no toolchain in %s: run `python open-xy/sdk.py toolchain fetch` in the open-field checkout" % toolchain)
    out = os.path.abspath(args.out)
    if os.path.exists(out) and os.listdir(out):
        raise SystemExit("%s is not empty" % out)
    work = os.path.join(out, "work")
    os.makedirs(work)
    for part in ("tools", "linker", "profiles", "module"):
        shutil.copytree(os.path.join(source, part), os.path.join(work, part), ignore=shutil.ignore_patterns("__pycache__", "tests"))
    shutil.copytree(os.path.join(source, "open-xy", "tooling"), os.path.join(work, "open-xy", "tooling"), ignore=shutil.ignore_patterns("__pycache__"))
    shutil.copytree(toolchain, os.path.join(work, "open-xy", "local", "toolchain"))
    os.makedirs(os.path.join(work, "braids"))
    for name in OURS:
        if name == "braids_card.s" and args.make:
            continue
        shutil.copyfile(os.path.join(HERE, name), os.path.join(work, "braids", name))
    if args.make:
        run(work, ["tools/pack_build.py", "card", "--recipe", "braids/recipe.json", "--out", "braids/braids_card.s"])
        shutil.copyfile(os.path.join(work, "braids", "braids_card.s"), os.path.join(HERE, "braids_card.s"))
        print("wrote %s" % os.path.join(HERE, "braids_card.s"))
    run(work, ["tools/pack_build.py", "build3", "--recipe", "braids/recipe.json", "--profile", "profiles/op1f-1.7.3.json",
               "--build-dir", os.path.join(work, "build"), "--out", os.path.join(out, "braids.pack")])
    run(work, ["tools/pack_build.py", "check", "--pack", os.path.join(out, "braids.pack")])
    return 0


if __name__ == "__main__":
    sys.exit(main())
