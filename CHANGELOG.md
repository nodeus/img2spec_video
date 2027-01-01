# Changelog

## 5.9.9 — Exact parallel resampling, opt-in keyframe auto-capture and refactor

### Performance
- **Scale/Position exact parallel `stbir`**: new `src/fast_resize.h` provides a byte-identical fast path for `stbir_resize_uint8` (downscale and upscale on both axes): persistent thread pool (up to 8 threads), parallel horizontal decode/resample and vertical accumulation/encode with the same filter coefficients and float accumulation order. Falls back to the stock `stbir_resize_uint8` when unavailable. 320×200→240×150: ~1.05 → ~0.5 ms/frame; `zx_filters` steady: ~6.99 → ~6.49 ms/frame; golden/CLI outputs unchanged.
- **New test**: `resize_selftest` (`--resize-selftest`, CTest) compares the parallel path with `stbir_resize_uint8` across 19 dimension/scale cases (downscale, upscale, mixed, odd/tiny sizes) — 18 CTest tests total.

### Behavior / UI
- **Keyframe auto-capture is now opt-in**: `Options → Auto keyframe on parameter change` (`Config.gOptKeyAutoCapture`) defaults to **off**; changing parameters no longer creates/updates a keyframe unless enabled. `Update key` / `Add key` buttons and explicit keyframe operations always work. Applies to the main loop, device options and preset loading; `autosave_selftest` verifies the option is saved/restored.

### Refactoring / technical debt
- **`main.cpp` split further** (4754 → 1620 lines): extracted `src/selftests.h` (hidden CLI/self-test modes), `src/workspace_presets.h` (workspace/preset helpers), `src/main_loop_helpers.h` (export/history/dirty preview/periodic/unsaved-prompt/video loop helpers).
- **Platform calls centralized**: `apply_window_topmost()` (`ui_chrome.h`), `export_install_crash_handler()` (`exportmanager.h`), startup cwd via `platform::get_cwd()` — no direct Win32 calls left in startup/main loop.
- **Dead code removed**: `#if 0` block in `zx3x64device.h`, obsolete commented `glTexImage2D`, unused includes in `main.cpp`.

### Docs
- Version bump to 5.9.9 (CMake, `PACKAGE_VERSION`, Windows resource, README/README_ru, docs, tests, release workflow fallback); added `docs/release-notes-5.9.9.md`; docs index updated.

## 5.9.8 — Parameter safety audit (keyframes / presets / edited values)

### Fixes
- **Device options** (`readOptions` for ZX, ZX3x64, ZXHalfTile, C64Hires, C64Multicolor): clamp cell size, width/height cells, paper/ink indices, conversion/attrib/screen modes, bright/pivot bias; prevents out-of-bounds writes for edited `.isw`/keyframe/preset JSON. Fixed the Cell-size combo handler in device options (it used X resolution to compute height cells and could inflate resolution beyond buffer limits).
- **C64 attribute buffer**: added one extra byte so C64 Multicolor's `papercolor` footer write/savescr at maximum (128×512, 8×1 cells) stays in bounds.
- **Modifier deserialize/process guards**: Quantize `mLevels` (stack array `point[8]` overflow), Blur/MinMax kernel sizes, OrderedDither params/gradient bounds, ErrorDiffusion direction/sigma, MonoDither all family params, ScalePos scale/offset and resample-buffer cap, Curve points init/sanitization.
- **Curve widget**: fixed out-of-bounds sentinel/insertion indexing when editing control points, safe zero-denominator `CurveValue`.
- **libdither bridge**: null guards for palette/allocation failures in `LD_EnsurePalette`, galleries and modifier paths; `LD_GetOrdered` clamps gradient/variable params and falls back to Bayer 8x8 on `NULL`.
- **Invalid device id**: clamped to 0 in snapshot deserialize/workspace load.
- **`--pipe-workers`**: clamped to 1..64 in CLI parsing and `run_pipe_workers()` (huge values previously attempted to spawn that many threads).
- **New test**: `params_selftest` (`--params-selftest`, CTest) covers malformed device options and extreme modifier parameters (17 CTest tests total).

### Docs
- Added `docs/audit-params.md` (parameter safety audit summary), `docs/release-notes-5.9.8.md`; version bump to 5.9.8.

## 5.9.7 — Crash fix for keyframe navigation (degenerate ordered matrices)

### Fixes
- **Crash on keyframe navigation**: key frame snapshots with `OrderedDither` (or `MonoDither` ordered family) set to Interleaved Gradient and degenerate parameters (`A=0`, `B=0`) make libdither's `get_interleaved_gradient_noise()` return `NULL`. `LD_GetOrdered()` now falls back to Bayer 8x8 for a `NULL` matrix, `LD_ShiftOrdered()` handles `NULL`, and both modifier `process()` paths guard against `NULL`.
- **Regression test**: new `ordered_selftest` (`--ordered-selftest`, CTest) exercises degenerate gradient parameters through `OrderedDither` and `MonoDither` (16 CTest tests total).

### Docs
- Version bump to 5.9.7; `docs/release-notes-5.9.7.md`; `docs/README.md` / `m0`–`m6` notes and `tests/README.md` updated.

## 5.9.6 — Attribute/Bitmap refresh and video audio playback

### Fixes
- **Attribute/Bitmap window**: async preview now snapshots the worker device's `filter()` outputs (ZX attributes/bitmaps, C64 attributes/bitmaps) and restores them into the main device on result application (`Device::snapshot_preview_state` / `restore_preview_state`), so the Attrib/bitmap view updates instead of staying black/stale.
- **Regression test**: `preview_selftest` now also verifies the device attribute/bitmap state is restored and changes between frames.

### Features
- **Video preview audio**: ffmpeg PCM stream (s16le stereo at device rate) decoded on a worker thread, queued via SDL2 audio on the main thread; starts on Play, stops on Pause, restarts on seek and Loop, syncs with In/Out export range. Options → **Mute video audio** (`Config.gOptVideoMute`). Export audio is unchanged.

### Docs
- Version bump to 5.9.6; README/README_ru updated (audio playback, mute, Attrib/bitmap refresh); `docs/release-notes-5.9.6.md`.

## 5.9.5 — Fix frozen video preview in async mode

### Fixes
- **Video scrubbing / playback preview**: the async preview worker never bumped its thread-local `gSourceVersion`, so `ScalePosModifier`'s resample cache kept serving the first frame and the preview stayed frozen on scrubbing and Play. The worker now invalidates per-frame caches on every new source frame.
- **Attribute/bitmap caches**: async preview now increments `gImageEpoch` when a result is applied, so `attr_bitm()` caches (ZX/C64) refresh together with the main preview.
- **Regression test**: new `preview_selftest` (`--preview-selftest`, CTest) verifies two different source frames processed through the async worker produce different output with ScalePos active (15 CTest tests total).

### Docs
- Version bump to 5.9.5 (CMake, `PACKAGE_VERSION`, resource, README/README_ru, AGENTS, plan, TODO), `docs/release-notes-5.9.5.md`, tests/README entry for `preview_selftest`.

## 5.9.4 — Release packaging and CI fixes

### Fixes
- **Linux CPack install**: `install(FILES readme.md ...)` now matches the actual lowercase repository filename (fixes `cmake_install.cmake:62` "cannot find README.md" on case-sensitive filesystems)
- **Linux `.deb`**: `make_deb.sh` now packs `readme.md`, `README_ru.md`, `CHANGELOG.md` into `/usr/share/doc/img2spec_video` (previously README was skipped on Linux)
- **Windows CI / Release**: build all targets instead of only `img2spec_video`, so `frame_loader_test` exists before CTest runs (fixes CTest "Not Run" for `frame_loader`)
- **Release workflow**: default `workflow_dispatch` fallback version updated to 5.9.4

### Docs
- Version bump to 5.9.4 across CMake, `PACKAGE_VERSION`, Windows resource, README/README_ru, AGENTS, plan, TODO; added `docs/release-notes-5.9.4.md`; `docs/m6-release.md` notes updated for the `.deb` contents and packaging fixes

## 5.9.3 — Performance, custom palettes, previews and packaging

### Performance
- **Multithreaded `--pipe`**: `--pipe-workers N` (1..64) with isolated per-thread `ProcContext` (device/stack/buffers), ordered output, fallback to 1 worker for keyframes/dumps; test `pipe_workers`
- **Parallel export**: video exports without keyframes/dumps automatically pass `--pipe-workers` (up to 8 workers)
- **Async GUI preview**: worker thread with drop-frame by request generation; GL texture uploads only on the main thread (`gMainThreadId`); Options → Async GUI preview (default on), sync fallback during export
- **ZX3x64 lookup**: exact cell candidate tables (16³ RGB grid, conservative triangle bound, identical tie-break); `zx3x64` 5.22 → 2.81 ms/frame (~1.9x) with identical hashes
- **ScalePos**: resample cache keyed by `gSourceVersion` + parameters; `w==srcW && h==srcH` fast path

### UI / product
- **Palette editor** window: edit device palette colors (16 ZX/C64 or 192 ZX3x64), export/import palette JSON, reset defaults; palette version invalidates ZX/C64 precomputed tables, lookup caches and dither `CachedPalette`s
- **Keyframe thumbnails** in the Keyframes list (async lazy `FrameLoader`, up to 64×48, one request in flight, GL upload in main thread)
- **Tooltips**: MonoDither all family parameters, Export scale/extra params/loglevel, GIF settings
- **Label audit**: RGB checkboxes shortened to R/G/B with tooltips, `Rst`, wider default panels

### Refactoring / build
- Extracted `core/recent_files.*`, `export_queue.h`, `history.h`, `autosave.h`; `ProcContext` for workers
- MSVC Release build warning-free (`C4005/C4390/C4996/LNK4217/LNK4044`): `MODULE_API_EXPORTS` for C++ TUs, scoped `_CRT_SECURE_NO_WARNINGS`, MinGW-only `--whole-archive`, no empty controlled statements

### Packaging / tests / docs
- Linux `.deb` release artifact (`packaging/linux/make_deb.sh`, workflow step and sha256 asset; depends on `libsdl2-2.0-0`, `libgtk-3-0`, `libgl1`)
- Automated platform baseline recording retained in `release.yml` (`commit-baselines` job)
- New CTest `cli_info` (14 tests total); README/README_ru/TODO/AGENTS/docs updated; release notes `docs/release-notes-5.9.3.md`

## 5.9.2 — Post-5.9.1 polish

### Improvements
- **Presets**: builtin starter presets with modifier stacks (`ZX Ordered Bayer 8x8`, `ZX Mono Riemersma`); applying a preset in video+keyframes mode updates the current keyframe instead of live history; MonoDither tooltips (Mask apply, Invert, linear gamma)
- **Autosave**: video mode writes `<video>.autosave.isw` next to the video (Recover autosave checks it, falls back to the global `<config>/img2spec_autosave.isw`)
- **Performance**: exact direct-mapped palette lookup cache in `rgb_to_speccy_pal` (ZX/ZX3x64); ScalePos skips stbir when `mScale == 1` and source matches device size (any offsets)
- **UI smoke**: `--ui-smoke` opens all dockable panels; `--ui-smoke-frames` value no longer treated as a positional file
- **Docs**: `docs/release-notes-5.9.1.md`, `baselines.yml` manual workflow (record linux/darwin baselines as artifacts), TODO/plan statuses updated

## 5.9.1 — Post-release fixes & workflow polish

### Fixes
- **Keyframes sidecar** now saved next to the video (`<video>.keyframes.json`, reads legacy cwd path as fallback)
- Built-in starter preset `WhatIsThis` string contained literal `VERSION` (invalid JSON) — fixed
- Scale/Position no longer skips the source on the generated startup image (5.9.0 regression fix carried in this line)

### Improvements
- **`--batch-recursive`** preserves subfolder structure (creates subdirectories under out-dir) instead of flat `sub_` prefix
- **File → Recent** (MRU, last 10 workspace/image/video paths, stored in `<config>/recent.txt`, Clear recent)
- CLI **`--version`** and **`--help`** (no GUI/SDL); help lists all flags
- MonoDither tooltips: family description + Mask apply (Modulate / Replace B/W)
- Documentation: release notes 5.9.0/5.9.1, README/README_ru updates (CLI flags, recent files, sidecar), `AGENTS.md`, `plan.md`, `TODO.md`, `tests/README.md`, status notes in `docs/m0`–`docs/m6`

## 5.9.0 — Foundation, performance, docking UI, CLI batch & release

First fork release with M0–M6 + P0–P4 improvements. Version 5.9.0, package `img2spec_video-5.9.0-<platform>`.

### Infrastructure / performance (M0–M3)
- Black-box golden/CLI compatibility tests, benchmark scripts, CI matrix (Windows/Linux/macOS), CMake presets, platform/process/video/CLI modules; async video preview (FrameLoader), keyframe correctness and range-key shifting (M0–M2)
- Deterministic NoiseModifier LCG; libdither flat palette cache, SSE2 palette search, Riemersma address cache, ordered/errordiff precomputation; MinMax/Edge fast paths; ~1.8–4.6x faster processing (M3, `docs/m3-performance.md`)
- Video pipeline benchmark (`tests/benchmark_video.py`)

### UI / product (M4–M5 + P1/P4)
- ImGui upgraded to 1.93.2 docking branch (SDL2 + OpenGL2 backends); DockSpace layout with reset, dockable helper windows, rewritten Curve widget
- Undo/Redo (snapshot-based, debounced), presets (file dialog + presets list in Modifiers panel with built-in starters, rename, overwrite/delete confirmation), autosave/recover, user config directory for presets/autosave/`imgui.ini`/crash log
- Preview modes `All / Original / Modified / Result / A/B` (split Original/Result with draggable divider); cell inspector window and zoomed tooltips (ZX attrs); dither galleries with live thumbnails (ordered 43 / error diffusion 19 / mono 11)
- Themes Classic/Dark/Light, UI scale 0.75–2.0x (HiDPI), status messages in menu bar, unsaved-changes prompt, Ctrl+O/S/E + video Space/arrows
- Video: Loop over In–Out range, scrub frame skip (1–8), `loading...` indicator, last-frame processing time, In/Out jump buttons, export presets (MP4 x1/x4, MKV x2, GIF x2), export queue, rough output size/time estimate, ffmpeg/ffprobe status with Recheck
- Keyframes: dockable Keyframes window (list with frame/modifier count, Add/Update, Delete, Copy/Paste), keyframe-table Undo/Redo, easing Linear/Ease in-out, live-vs-keyframe mismatch indicator
- Zoomed views drawn via `DrawList::AddImage` grid; `attr_bitm()` cached by image epoch; ScalePos identity fast path
- Scale/Position fix on the generated startup image; modifier Move up button; Add Modifiers button stretch fix; `gOptAutosave`, `gOptUiScale`, `gOptTheme`, `gOptScrubSkip`, `gOptKeyEase`, `gOptPreviewMode` in Config

### Fixes / tooling
- Deterministic seedable PRNG in libdither (grid/kallebach/varerrdiff/noise/jitter) + `MonoDither.mSeed`; test `dither_determinism`
- Undo/Redo disabled for live stack while keyframes are loaded (keyframe-table undo/redo instead); `--ui-smoke` ID-conflict test; preset/cell/autosave selftests; `batch_cli`, `video_export_e2e`; 12 CTest suites
- CLI: `--batch <in> <out>`, `--batch-format png|scr|h|inc`, `--batch-recursive`, `--batch-stdin` (JSON lines), `--preset <file>`
- Release: CPack (ZIP Windows/macOS with SDL2.dll on Windows, TGZ Linux), Windows version resource, `release.yml` derives version from tag and uploads `.sha256`, `check_benchmark.py` CI gate
- Docs: README/README_ru/AGENTS/plan/TODO/tests/README, `docs/m0`–`docs/m6`, release notes

## 5.9 — GIF Export Progress & ETA

### Bug Fixes

- **GIF export progress was frozen at 0%** — progress was read only from the encoding ffmpeg (`out_time=`), but `palettegen` buffers all frames before emitting the palette, so the encoder reports nothing until the very end (confirmed: decode at 621/900 frames with no encode `out_time` at all). The decoding ffmpeg now writes its own `-progress` file (`temp/img2spec_export_decode_progress.txt`, `frame=` lines) and progress is `max(decode frames, encode out_time)` — the bar moves for all formats
- **Cleanup temporary files** now also removes the decode progress file (6 service files total)

### New Features

- **Export progress bar with elapsed time and ETA** in the Export window (custom `DrawList` bar — vendored ImGui has no `ProgressBar`)

---

## 5.8 — Export Range, Formats & Timeline Handles

### New Features

- **Export video moved to the File menu** — `File → Export video...` (enabled only with a loaded video); the button is removed from the Image window
- **Export formats: mp4 / mkv / gif** — format combo in the Export window, filename extension follows the format; mkv uses the same encoders without `+faststart`; gif is encoded in a single pass via `palettegen+paletteuse` (no audio track, encoder/quality hidden)
- **Export range (In/Out markers)** — export a part of the video: sliders + exact frame number fields + `Set In/Out to current` / `Full range` buttons in the Export window; decoder limited with `-ss` + `-frames:v`, audio input cut with `-ss`/`-t`, progress measured over the range duration
- **RMB-drag range markers on the timeline** — grab the In (green) / Out (blue) triangle with the right mouse button and drag it, preview follows the marker; LMB keeps scrubbing the current frame everywhere
- **Double-height timeline** with range edge guide lines; timeline parts outside the export range are dimmed

### Notes

- Keyframes outside the export range do not apply to a partial export (pipe frames are numbered from the range start)

---

## 5.7 — Per-Frame Dumps, Single-Pass Audio & fps Fix

### New Features

- **Per-frame dumps on video export** — Export window checkboxes save every processed frame as `temp/scr/frameNNNNNN.<ext>` (raw device dump) and `temp/png/frameNNNNNN.png` (device resolution, numbering matches `--keys` frames); new `--dump-scr <dir>` / `--dump-png <dir>` pipe flags also work standalone (e.g. macOS Terminal pipeline)
- **Per-device dump extensions** — new virtual `Device::dumpext()`: ZX Spectrum / ZXHalfTile → `.scr`, ZX3x64 → `.3sc` (1 pixel set + 2 attribute sets, non-standard), C64Hires → `.h64`, C64Multicolor → `.m64` (raw dumps carry no load address, so not `.prg`)
- **Cleanup temporary files now removes everything** — the 5 service files plus all of `temp/scr` and `temp/png` (directories themselves removed); factored into `export_cleanup_temp_files()`

### Improvements

- **Single-pass audio** — the source video is fed to the encoding ffmpeg as 2nd input (`-map 0:v:0 -map 1:a:0? -c:a aac -shortest`); the post-pass remux (`_tmp.mp4` + `move`, ffprobe audio probe, second ffmpeg run, ~100 lines) is deleted
- **Output framerate = input framerate** — probe prefers `avg_frame_rate` (fallback `r_frame_rate`, then 25 fps), exact num/den passed via `-framerate`; override with `-r` in Extra ffmpeg params; input fps shown in the Export window Settings line

### Bug Fixes

- **CIEDE2000 used radians as degrees** (upstream `robertkist/libdither#10`) — `hp_ave` went raw into `T` / `delta_theta` (constant-ish `T`, dead rotation term): 23/33 Sharma reference pairs failed (max err 6.63), hue sweep off by up to 29%; fixed with `RAD2DEG`, now 33/33 pass (local patch noted in `VENDOR.txt`)
- **CCIR distance assumed 0..255 inputs** — `FloatColor` channels are 0..1, so the luminance term was suppressed ~255x and palette-choice ordering differed from the author's intent; `/255` normalization removed (verified: new 0..1 ordering matches the original byte-scale ordering on ~1.9M grid comparisons)
- Combined ffprobe parser split `avg,r` fields with `%s`, gluing e.g. `0/0,30/1` into one field; now `%[^,]`

### Internal

- Merged PR #1 from `ruguevara/fix/macos-build` (macOS build shims in `nonwin32.h`, `--whole-archive` only for WIN32, portable `PATH_SEP`, macOS docs)

---

## 5.6 — libdither Dithering Engine

### New Features

- **Dithering powered by vendored libdither** (`src/libdither/`, upstream `7bf49c5`, see `VENDOR.txt`)
- **Error Diffusion Dither: 19 kernels** (was 7) — added Diagonal, ShiauFan 1/2/3, Diffusion 1D/2D, Fake Floyd-Steinberg, Atkinson, Steve Pigeon, Robert Kist, Stevenson-Arce, Xot; generic kernel sizes replace the fixed 3x5 grid
- **Ordered Dither: 43 matrices** (was 5) — Bayer up to 32x32, Blue Noise 128x128, Dispersed/Void dots, Non-Rectangular, Ulichney, Clustered Dot 1–11, Central/Balanced/Diagonal points, Magic Circle/45-degree/standard, Variable 2x2/4x4 with step, Interleaved Gradient with size/A/B/C
- **New Mono Dither modifier** — 11 luminance families: Threshold (+Auto via `auto_threshold`), Grid, Pattern, Dot Diffusion (3 diffusions x 9 class matrices), Dot Lippens, Variable Error Diffusion (Ostromoukhov/Zhou Fang), DBS (0–7), Kacker-Allebach, Riemersma (8 space-filling curves, original/improved), mono Error Diffusion, mono Ordered; mask apply switch Modulate (keeps hue) / Replace B/W + Invert + linear-gamma luma
- **Color distance: 10 modes** for color ditherers — Luminance, sRGB, Linear, HSV, LAB76, LAB94, LAB2000, sRGB CCIR, Linear CCIR, Tetrapal (device palettes exposed via new `Device::palette_count()/palette_entry()`)
- **Jitter (sigma + deterministic seed)** on color ditherers (upstream color path has no sigma; applied as pre-jitter in the bridge)

### Bug Fixes

- **Ordered dither was multiplicative with DC bias** — `Float += (M/div-0.5)*Float*mV` gave almost no dither in shadows and brightened the image (`1..N/N` ranges are not centered); replaced by libdither's additive recipe with `(M+0.5)/N-0.5` normalization
- **Removed non-standard `mErrorClamp`** — old `.isw` files load fine, the key is ignored

### Internal

- **Vendored `src/libdither/`** (28 C sources: ditherers, color models, kdtree, tetrapal, uthash) + `src/dither_bridge.h` adapter (registries, palette cache with per-frame hash drop, BGR float layout handling, R-L mirror trick)
- **CMake `C_STANDARD 11`** for the target (GCC 14+ defaults to C23 which breaks tetrapal's `bool` typedef; legacy v120 toolset cannot build C99 sources — use CMake-generated solution)
- New `MOD_MONODITHER` modifier type with full serialize/deserialize/keyframe-interpolation support

---
## 5.5 — Pipe Leak Fix, Pre-allocated Buffers & Code Extraction

### Bug Fixes

- **Video decoding died after ~500 frames** — `_pclose()` on the custom `_open_osfhandle`+`_fdopen` pipe leaked one CRT fd per decoded frame; fd table (512) exhausted, frame loads and export silently failed. Fixed with `fclose()` in `get_video_frame()`, `run_pipe()` and export audio probe. Added DIAG logging on pipe failures
- **BlurModifier memory leak** — per-frame `new float[]` without `delete[]` fixed via pre-allocated member buffer
- Child ffmpeg processes now get NUL stdin plus `-nostdin` flag instead of inheriting the console

### Improvements

- **Pre-allocated modifier buffers** — Blur, Edge, ErrorDiffusion, MinMax and ScalePos reuse member buffers, reallocated only on resolution change
- **Redundant `bitmap_to_float()` skipped** when an enabled ScalePos overwrites the buffer anyway
- **`floor()` removed from `float_to_color()`** hot path
- **Debounced keyframe sidecar writes** — disk write 500ms after last change instead of every slider drag
- **Single combined ffprobe call** in `load_video()` with legacy 3-call fallback
- **Cached histograms** — recomputed once per processed image
- **Navigation buttons use pending-frame mechanism** — no UI blocking

### Internal

- **Extracted `src/videopipeline.h`** — `get_video_frame()`, `load_video()`, ffprobe parsing
- **Extracted `src/keyframemanager.h`** — keyframe struct, globals and all `keyframe_*()` functions
- **Extracted `src/exportmanager.h`** — `start/poll/cancel_video_export()` and export runtime state
- **Extracted `src/imgui_utils.h`** — slider helpers moved out of `Modifier` base class
- Virtual destructor added to `Modifier` base so member buffers free correctly

---

## 5.4 — Keyframe Interpolation & Timeline Fix

### New Features

- **Keyframe interpolation** — smooth modifier parameter transitions between keyframes, enabled via checkbox in keyframe controls or `--interpolate` CLI flag
- Interpolation uses JSON numeric lerp; automatically falls back to step mode when device types or modifier stacks differ between keyframes

### Bug Fixes

- **Timeline frame display** — "Frame 0" was always shown during drag and playback due to undefined behavior in `ImFormatString` (`%d` format specifier used with float argument inside `SliderInt`); fixed by using `%.0f`

### Improvements

- `get_video_frame()` moved out of SliderInt callback to after `ImGui::Render()` to prevent UI blocking during drag
- Pending frame mechanism: frame loads after ImGui render for smoother timeline interaction

---

## 5.3 — Video Keyframes

### New Features

- **Video keyframes** — save full modifier + device snapshots at specific frames on the video timeline
- **Auto-capture** — parameter changes on the current frame automatically create/update a keyframe
- **Hold semantics** — keyframe settings apply from their frame until the next keyframe (no interpolation)
- **Timeline markers** — red diamond markers show keyframe positions on the timeline slider
- **Keyframe navigation** — jump between keyframes with `|< key`, `< key`, `> key`, `>| key` buttons
- **Sidecar storage** — keyframes saved as `<video>.keyframes.json` alongside the video file
- **Export with keyframes** — keyframes are passed to pipe mode via `--keys` flag during video export
- **Full snapshots** — each keyframe captures the entire state: modifier stack composition, device type, and all device/modifier options

### Internal

- **Refactored serialization** — extracted `serialize_snapshot_to_json()` and `deserialize_snapshot_from_json()` helpers, used by workspace save/load, video export, and keyframe system
- **`--keys <file>` flag** — new pipe mode argument to load keyframes for per-frame parameter switching during export

---

## 5.2 — Export Progress & UX Improvements

### New Features

- **Real-time export progress** — progress bar now reads `out_time=` from ffmpeg's `-progress` file, showing actual encoding progress (works at any loglevel, even `error` or `quiet`)
- **Configurable ffmpeg loglevel** — dropdown selector in Export panel lets you choose between `info`, `error`, `warning`, `verbose`, `debug` to control log verbosity
- **Auto-load `conv.isw`** — if `conv.isw` exists in the startup directory, it is automatically loaded on launch (useful for `--pipe` mode workflows)
- **Cleanup temporary files checkbox** — toggle to auto-delete temp files (`.bat`, `.isw`, `.log`, `_progress.txt`) after export completes, enabled by default

### Improvements

- **`-progress` file** — ffmpeg now writes machine-readable progress to `temp/img2spec_export_progress.txt` independently of loglevel
- **Progress fallback** — parses both `HH:MM:SS.xxxxxx` and numeric (seconds) formats from `-progress` output

---

## 5.1 — Export Pipeline Fixes

### Bug Fixes

- **Export first-frame freeze** — removed `-fflags nobuffer` from decoder ffmpeg, which caused frames to be output in decode order (instead of presentation order), leading to 150 duplicate/skipped frames (~2.5s) due to H.264 B-frame reordering
- **Export framerate consistency** — `-framerate` now used for rawvideo input in encoder ffmpeg (replaces `-r`), matching rawvideo demuxer semantics
- **Export decoder output** — removed redundant `-r` and `-vsync` options from decoder ffmpeg, letting it output at native source framerate without vsync interference

### Improvements

- All first-frame diagnostic code (`prev_buf`, `memcmp`, `dup_warn`) removed from `pipe_loop()` after issue resolution

---

## 5.0 — Video Mode & CLI Optimization

### Major Features

- **Video Mode** — load, scrub, and export video files (MP4, MOV, AVI, etc. supported by ffmpeg)
  - Timeline slider with frame-by-frame navigation
  - Play/pause with forward/backward skip buttons
  - Real-time preview of all modifiers applied to video frames
  - Export to HEVC (NVENC/AMF) or H.264 (x264) with configurable quality and scale
  - Audio remux from source video after export
  - Default export filename: `<input>_spmz.mp4`

- **`--pipe` Mode** — process frames via stdin/stdout pipeline
  - `img2spec workspace.isw --pipe --width W --height H`
  - Reads raw RGB24 frames from stdin, outputs processed RGBA frames to stdout
  - Supports ScalePosModifier (full-resolution source preserved)
  - Frame-accurate pipeline for integration with external tools

- **`--batch-stdin` Mode** — batch process multiple images with different workspaces
  - Reads JSON lines from stdin: `{"src":"input.png","workspace":"file.isw","dst":"output.png"}`
  - Each line is a self-contained export job
  - Avoids Windows 32K-char command-line limit via streaming input

- **Headless CLI Mode** — `--headless` flag suppresses all GUI output
  - Combined with `--batch-stdin` for fully automated batch processing
  - Can run on machines without a display

### Improvements

- CLI arguments processed sequentially and independently
- `process_and_save()` helper reduces code duplication

---

## 4.0 — Previous Release

Original release by Jari Komppa. Image-to-spectrum conversion GUI tool with:
- ZX Spectrum, ZX 3x64, C64 HiRes, C64 Multicolor device modes
- Stackable modifiers (quantize, dither, scale, position, etc.)
- PNG/SCR/H/INC export
- Real-time interactive preview
- Workspace save/load
