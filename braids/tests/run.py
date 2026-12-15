"""Compile and run braids's host test (tests/host_test.cpp) on this computer.

    python -I braids/tests/run.py --open-field <open-field checkout> [--cxx <compiler>] [--wav <folder>] [--time]

The test needs a C++ compiler that can build 32-bit code (the engine's headers insist on four-byte pointers, as on the
unit): `g++ -m32`, `clang++ -m32`, or `zig c++ -target x86-windows-gnu` / `-target x86-linux-gnu`. --cxx names the
command, e.g. --cxx "zig c++ -target x86-windows-gnu". The program is written into a temporary folder.
This is a computer test: it does not show that the engine runs on an OP-1 Field.
"""
import argparse
import os
import shlex
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--open-field", required=True, help="an open-field checkout (for module/build_r6e_card.h)")
    ap.add_argument("--cxx", default="g++ -m32", help='the compiler command (default "g++ -m32")')
    ap.add_argument("--wav", help="write one WAV per model into this folder")
    ap.add_argument("--time", action="store_true", help="print a rough host timing per model")
    args = ap.parse_args(argv)
    work = tempfile.mkdtemp(prefix="braids-test-")
    program = os.path.join(work, "host_test.exe" if os.name == "nt" else "host_test")
    command = shlex.split(args.cxx, posix=os.name != "nt") + [
        "-std=c++11", "-O2", "-Wall", "-fwrapv", "-I", os.path.join(os.path.abspath(args.open_field), "module"),
        "-o", program, os.path.join(HERE, "host_test.cpp")]
    print(" ".join(command))
    if subprocess.run(command).returncode:
        return 1
    run = [program] + (["--wav", args.wav] if args.wav else []) + (["--time"] if args.time else [])
    return subprocess.run(run).returncode


if __name__ == "__main__":
    sys.exit(main())
