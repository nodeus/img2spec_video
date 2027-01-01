#!/usr/bin/env python3
"""Multithreaded --pipe (--pipe-workers N): output must match the serial run."""
from __future__ import annotations
import argparse, subprocess, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from test_golden import make_frame, sha256_hex  # noqa: E402

def run(exe, ws, w, h, frames, workers):
    payload = b"".join(make_frame(w, h, i) for i in range(frames))
    p = subprocess.run([str(exe), str(ws), "--pipe", "--width", str(w),
                        "--height", str(h), "--pipe-workers", str(workers)],
                       input=payload, stdout=subprocess.PIPE, stderr=subprocess.PIPE)
    if p.returncode != 0:
        raise RuntimeError(f"workers={workers} failed: {p.stderr.decode('utf-8', errors='replace')[-1200:]}")
    return p.stdout

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--exe", required=True, type=Path)
    args = ap.parse_args()
    exe = args.exe.resolve()
    base = HERE / "fixtures" / "workspaces"
    cases = [("zx_filters.isw", 320, 200), ("zx_dithers.isw", 256, 192), ("zx_base.isw", 256, 192)]
    for ws, w, h in cases:
        a = run(exe, base / ws, w, h, 4, 1)
        b = run(exe, base / ws, w, h, 4, 4)
        if a != b:
            print(f"FAIL pipe_workers: {ws} differs (serial {sha256_hex(a)[:12]} vs parallel {sha256_hex(b)[:12]})", file=sys.stderr)
            return 1
    print("PASS pipe_workers: 4 workers match serial output")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
