#!/usr/bin/env python3
"""CLI --version / --help smoke test (no GUI)."""
from __future__ import annotations
import argparse, subprocess, sys
from pathlib import Path

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", required=True, type=Path)
    args = ap.parse_args()
    exe = args.exe.resolve()
    ver = subprocess.run([str(exe), "--version"], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    out = ver.stdout.decode("utf-8", errors="replace").strip()
    if ver.returncode != 0 or not out.startswith("img2spec_video "):
        print(f"FAIL cli_info: bad --version output {out!r}", file=sys.stderr)
        return 1
    hel = subprocess.run([str(exe), "--help"], stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    hout = hel.stdout.decode("utf-8", errors="replace")
    if hel.returncode != 0 or not all(f in hout for f in ("--pipe", "--batch", "--preset", "--keys", "--version")):
        print("FAIL cli_info: --help missing flags", file=sys.stderr)
        return 1
    print(f"PASS cli_info: {out}, help ok")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
