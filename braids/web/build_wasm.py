"""Compile braids for a web browser: the pack's own braids.cpp, through web/browser.cpp, to WebAssembly.

    python -I braids/web/build_wasm.py --open-field <checkout> --zig <zig.exe> --out <folder> [--demo <demo/index.html>]

Writes braids.wasm into --out. With --demo, also puts it (as base64) into the browser demo, between the lines
`<script id="braidsWasm" type="text/plain">` and `</script>`, so the demo plays and paints this very code.
"""
import argparse
import base64
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
OPEN = '<script id="braidsWasm" type="text/plain">'


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--open-field", required=True, help="an open-field checkout (its module/ folder holds the headers)")
    ap.add_argument("--zig", required=True, help="the zig compiler")
    ap.add_argument("--out", required=True, help="the folder for braids.wasm")
    ap.add_argument("--demo", help="the browser demo's index.html, to put the build into")
    args = ap.parse_args(argv)
    os.makedirs(args.out, exist_ok=True)
    wasm = os.path.join(args.out, "braids.wasm")
    command = [args.zig, "c++", "-target", "wasm32-freestanding", "-std=c++11", "-O2", "-fwrapv", "-fno-exceptions",
               "-fno-rtti", "-nostdlib", "-g0", "-Wl,--strip-all", "-I", os.path.join(args.open_field, "module"), "-Wl,--no-entry", "-o", wasm,
               os.path.join(HERE, "browser.cpp")]
    print(" ".join(command))
    subprocess.run(command, check=True)
    data = open(wasm, "rb").read()
    print("wrote %s: %d bytes" % (wasm, len(data)))
    if args.demo:
        page = open(args.demo, encoding="utf-8").read()
        start = page.index(OPEN) + len(OPEN)
        end = page.index("</script>", start)
        text = base64.b64encode(data).decode("ascii")
        lines = "\n".join(text[i:i + 120] for i in range(0, len(text), 120))
        page = page[:start] + "\n" + lines + "\n" + page[end:]
        with open(args.demo, "w", encoding="utf-8", newline="\n") as f:
            f.write(page)
        print("put it into %s" % args.demo)
    return 0


if __name__ == "__main__":
    sys.exit(main())
