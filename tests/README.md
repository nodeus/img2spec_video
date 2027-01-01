# Compatibility tests (M0)

These tests are a black-box safety net around the v5.9 behaviour that must not
change during the refactoring. They use only the Python 3 standard library and
the built `img2spec_video` executable; no test code is linked into the product.

Current suite (develop after 5.9.8): 18 CTest tests (`ui_smoke` skips with code
77 without a display; `video_export_e2e` and `frame_loader` skip with code 77
when ffmpeg is not available).

## Quick start

Windows (Visual Studio generator):

```powershell
cmake --build build --config Release --target img2spec_video
ctest --test-dir build -C Release --output-on-failure
```

Linux/macOS (single-config generator):

```bash
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

Starting with M1, `--pipe` and one-shot CLI exports parse arguments and run
without initializing SDL/OpenGL, so Linux CI can run CTest without `xvfb-run`.
Only the interactive GUI path creates a window and GL context.

## Test suites

### `test_golden.py` — pipe-mode golden outputs

`golden_cases.json` defines 12 cases. Every case launches:

```
img2spec_video <workspace.isw> --pipe --width W --height H [--keys ...] [--interpolate]
```

and feeds deterministic raw RGB24 frames on stdin. It checks:

* exit code 0 and the `processed N frames` diagnostic;
* raw RGBA32 output size (`frames * device_width * device_height * 4`);
* fully opaque alpha and a non-uniform image;
* exact SHA-256 against `golden_manifest.json` when a baseline exists for the
  current platform;
* deterministic repeatability (two identical runs) when no platform baseline
  exists yet;
* dump files (`frame000000.scr`, `frame000000.png`) sizes, hashes and PNG
  signature for `--dump-scr` / `--dump-png`.

Coverage:

| Area | Cases |
| --- | --- |
| Devices | ZX Spectrum, ZX 3x64, ZX HalfTile, C64 HiRes, C64 Multicolor |
| Modifiers | Scale/Position, RGB, YIQ, HSV, Contrast, Superblack, Curve, Noise, Blur, Edge, Min/Max, Quantize, Ordered Dither, Error Diffusion Dither, Mono Dither |
| Video-style frame stream | 2-frame and 4-frame pipe runs |
| Keyframes | step switching and `--interpolate` with `--keys` |
| Exports via pipe | `--dump-scr`, `--dump-png` |
| Backward compatibility | workspace v4 fixture saved by v5.4 (`legacy_v54.isw`) |

All fixtures are checked in under `tests/fixtures/`.

### `test_cli.py` — one-shot CLI exports

Loads `fixtures/images/pattern.png` plus `fixtures/workspaces/zx_base.isw` and
runs each export flag in a separate process (the CLI parser keeps only the last
export flag):

| Flag | Checked output |
| --- | --- |
| `-p` | PNG signature, exact hash |
| `-h` | ASCII C array, exact hash |
| `-i` | ASCII `.db` include, exact hash |
| `-s` | 6912-byte binary ZX Spectrum dump, exact hash |

Text exports use CRLF on Windows because files are opened in text mode, so
baselines are recorded per platform (`win32`, `linux`, `darwin`).

### `test_keyframes.py` — keyframe semantics (M2)

Exercises keyframe edge cases through `--pipe` without golden baselines:

* keyframe file order does not change output (step and `--interpolate`);
* a present/absent modifier difference between surrounding keys falls back to
  step instead of partially interpolating matching modifiers;
* keyframes shifted by a range start (negative frames) reproduce the
  corresponding slice of the original timeline with the same input frames.

### `history_selftest` — Undo/Redo history (M4)

Runs `img2spec_video --history-selftest` (hidden flag, no window): checks that
adding a modifier and editing its parameter are separate undo steps, undo to
an empty stack and redo chain restore the values, and that a burst of edits
coalesces into a single undo entry. Registered in CTest.

### `preset_selftest` — presets list (M5)

Runs `img2spec_video --preset-selftest` (hidden flag, no window): saves a
preset into `presets/`, checks it appears in the presets listing, clears the
stack, loads it back and verifies the restored modifier parameter, then
removes the temporary file. Registered in CTest.

### `test_frame_loader.cpp` — async preview loader (M2)

Compiled C++ test for `video::FrameLoader`. It generates a short synthetic
clip with ffmpeg and checks sequential frames against synchronous
`video::decode_frame()`, request coalescing, superseded-token `wait_for()`,
backward seek, cached repeat, non-blocking `take()`, and stop/restart. Returns
CTest skip code 77 when ffmpeg is not available.

## Additional suites (P0–P4)

* `cell_selftest` (`--cell-selftest`) — ZX cell inspector attributes/ink/paper,
  `cell_height()` and invalid-cell text.
* `autosave_selftest` (`--autosave-selftest`) — workspace `saveworkspace_to` →
  `loadworkspace` roundtrip (uses the user config dir; set
  `IMG2SPEC_CONFIG_DIR` to a temp path to isolate).
* `dither_determinism` (`test_dither_determinism.py`) — stochastic MonoDither
  families (Threshold noise, Grid, Kallebach, Variable Error Diffusion) produce
  identical SHA-256 across runs more than 1 s apart.
* `ui_smoke` (`test_ui_smoke.py`) — opens the GUI for 40 frames with a moving
  synthetic cursor on `legacy_v54.isw` and fails on ImGui ID conflicts; skips
  (77) without a display.
* `batch_cli` (`test_batch.py`) — `--batch` folder conversion (`scr`/`png`),
  `--batch-recursive` (preserves subfolder structure), and `--batch-stdin`
  JSON lines.
* `video_export_e2e` (`test_video_export.py`) — ffmpeg decode → `--pipe` →
  libx264 encode, verifies frame count and `ffprobe` output; skips (77) without
  ffmpeg/ffprobe.
* `check_benchmark.py` — regression gate for `benchmark.py` JSON (generous
  ms/frame ceilings, run in Linux CI).
* `pipe_workers` (`test_pipe_workers.py`) — `--pipe-workers 4` output matches
  the serial run (zx_filters / zx_dithers / zx_base).
* `cli_info` (`test_cli_info.py`) — `--version` and `--help` without GUI.
* `preview_selftest` (`--preview-selftest`) — async preview worker updates
  output on a new source frame with ScalePos active (per-thread cache
  invalidation, `gImageEpoch` refresh) and restores device attribute/bitmap
  state for the Attrib/bitmap window.
* `ordered_selftest` (`--ordered-selftest`) — degenerate Interleaved Gradient
  parameters (A=0/B=0 → NULL matrix) fall back safely in OrderedDither and
  MonoDither ordered family.
* `params_selftest` (`--params-selftest`) — malformed device options and
  extreme modifier parameters are clamped safely (no crashes/OOB).
* `resize_selftest` (`--resize-selftest`) — parallel ScalePos resize
  (`fast_resize.h`, downscale and upscale) is byte-identical to
  `stbir_resize_uint8` across dims/scales.

## Recording baselines for a new platform

Baselines are deliberately keyed by `sys.platform`. Build the reference v5.9
executable on that platform and record:

```bash
python tests/test_golden.py --exe path/to/img2spec_video --update
python tests/test_cli.py --exe path/to/img2spec_video --update
```

Review the manifest diff before committing. If a baseline changes because of an
intentional compatibility-affecting change, call it out in the commit/PR.

A manual GitHub Actions workflow **Record baselines**
(`.github/workflows/baselines.yml`) can run `--update` on Linux and macOS and
upload the resulting manifests as `baselines-linux` / `baselines-darwin`
artifacts for review.

## Determinism note

`zx_dithers.isw` keeps `MonoDither.mNoise = 0`. In v5.9 the vendored libdither
uses wall-clock seeded `rand()` for noise/grid/Kallebach/variable-error paths
(`srand(time(NULL))`), so those configurations are not reproducible across
seconds and cannot be pinned bit-for-bit. The fixture still exercises all 15
modifiers, including MonoDither threshold, while remaining deterministic.
Making random dither paths seedable/deterministic is a deliberate follow-up
decision, not part of M0.

## Benchmark

`benchmark.py` measures the processing core through the same `--pipe` contract:

```bash
python tests/benchmark.py --exe build/Release/img2spec_video.exe \
    --runs 3 --frames 12 --json out/benchmark.json
```

For each case it reports one-frame process startup time and steady-state
ms/frame/fps derived from a longer run, separate from one-time startup cost.
It is intentionally not part of CTest because timings are machine dependent.

### Video pipeline benchmark (M3)

`benchmark_video.py` measures the real three-stage video export chain
(`ffmpeg decode -> img2spec --pipe -> ffmpeg encode`) on a synthetic clip
generated with ffmpeg:

```bash
python tests/benchmark_video.py --exe build/Release/img2spec_video.exe \
    --workspace tests/fixtures/workspaces/zx_base.isw \
    --seconds 4 --runs 2 --json out/video-benchmark.json
```

It reports `decode_only`, `process_only` (to a null sink) and `full_pipeline`
(H.264/libx264) wall time, realtime factor and effective fps. Exits with code
77 when ffmpeg/ffprobe are not in PATH. Also manual, not part of CTest.

M3 baseline comparison: `docs/m3-performance.md`.
