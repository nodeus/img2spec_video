# Image Spectrumizer 5.9.9

![Screenshot](img/img2spec-improved-main-window.png)

GUI tool for converting images to ZX Spectrum and retro-platform formats, with **video processing**, **keyframe interpolation**, **CLI pipe mode** and **libdither-powered dithering** (19 error-diffusion kernels, 43 ordered matrices, 10 color-distance modes, mono dithering families).

Originally by [Jari Komppa](https://github.com/jarikomppa/img2spec). Extended with video mode, keyframes, CLI pipe mode, and export pipeline by [nodeus](https://nodeus.ru).

**[Описание на русском языке / Russian description](README_ru.md)**

### Screenshots

| Main window | Keyframes UI | Export |
|-------------|-------------|--------|
| ![Main](img/img2spec-improved-main-window.png) | ![Keyframes](img/img2spec-improved-keyframes.png) | ![Export](img/img2spec-improved-export.png) |

---

## Features

### Image Conversion

Convert images to retro-platform bitmap formats with real-time interactive preview:

| Device | Resolution | Description |
|--------|-----------|-------------|
| **ZX Spectrum** | 256x192 | Standard Speccy screen (8x8 cells, 2 colors per cell) |
| **ZX 3x64** | 256x192 | Three attribute sets, flicker-blended for ~192 colors on CRT |
| **C64 HiRes** | 320x200 | Commodore 64 high-resolution bitmap mode |
| **C64 Multicolor** | 160x200 | C64 multicolor mode (4 colors per 8x8 cell) |

### Modifiers (15 stackable, real-time)

ScalePos, Quantize, Ordered Dither, Error Diffusion Dither, Mono Dither, Edge, Blur, Min/Max, HSV, YIQ, RGB, Contrast, Curve, Noise, SuperBlack

### Dithering (libdither)

Dithering engine is powered by vendored [libdither](https://github.com/robertkist/libdither) (`src/libdither/`, see `VENDOR.txt`):

- **Error Diffusion Dither** — 19 kernels: Floyd-Steinberg, Jarvis-Judice-Ninke, Stucki, Burkes, Sierra3, Sierra2, Sierra Lite, Diagonal, ShiauFan 1/2/3, Diffusion 1D/2D, Fake Floyd-Steinberg, Atkinson, Steve Pigeon, Robert Kist, Stevenson-Arce, Xot. Settings: direction (4 modes incl. serpentine), jitter (sigma + seed), color distance
- **Ordered Dither** — 43 matrices: Bayer 2x2–32x32, Blue Noise 128x128, Dispersed/Void dots, Non-Rectangular, Ulichney, Clustered Dot 1–11, Central/Balanced/Diagonal points, Magic Circle/45-degree/standard, Variable 2x2/4x4 (step), Interleaved Gradient. Settings: X/Y offsets, jitter, color distance
- **Mono Dither** (new) — 11 luminance families: Threshold (+Auto), Grid, Pattern, Dot Diffusion, Dot Lippens, Variable Error Diffusion (Ostromoukhov/Zhou Fang), DBS, Kacker-Allebach, Riemersma (8 space-filling curves), mono Error Diffusion, mono Ordered. Mask apply switch: Modulate (keeps hue) / Replace B/W, plus Invert and linear-gamma luma
- **Color distance** (10 modes for color ditherers): Luminance, sRGB, Linear, HSV, LAB76, LAB94, LAB2000, sRGB CCIR, Linear CCIR, Tetrapal

### Export Formats

PNG, raw binary SCR (`.scr`), C header (`.h`), assembler include (`.inc`)

### Desktop UI

- Modern **Dear ImGui 1.93.2 docking** layout: `Image`/`Zoomed*` centre, `Modifiers`/`Export`/`Keyframes` right, `Add Modifiers`/`Options` left, `Histograms`/`Cell inspector`/`Attrib/bitmap` bottom; drag, tab and save layout (Window → Reset layout restores default).
- **Undo/Redo** (snapshot-based, debounced, `Ctrl+Z` / `Ctrl+Y`, Edit menu); in keyframe mode separate undo/redo for the keyframe table.
- **Presets**: Modifiers panel lists `<config>/presets/*.json` (Load/Del/Rename/Save as/Refresh) with built-in starters; File → Load/Save preset dialogs for arbitrary paths; overwrite/delete confirmations and status messages.
- **Autosave** every 60 s while editing: `<video>.autosave.isw` next to the video in video mode, `<config>/img2spec_autosave.isw` otherwise (File → Recover autosave).
- **Preview modes**: `All | Original | Modified | Result | A/B` (A/B = draggable split between Original and Result), persisted in workspace.
- **Dither galleries** with live thumbnails: Ordered (43), Error Diffusion (19), Mono Dither (11 families); click a thumbnail to pick, parametric ordered entries follow current Variable/Gradient settings.
- **Palette editor** window: edit device palette colors, export/import palette JSON, reset defaults (invalidates palette tables and dither caches).
- **Keyframe thumbnails** (async source-frame mini previews in the Keyframes list)
- **Attrib/bitmap view** stays in sync with async preview (ZX/C64 attributes and bitmaps are copied back from the worker device)
- Linux `.deb` release artifact (system SDL2/GTK3; see `packaging/linux/make_deb.sh`)
- **Cell inspector** window + zoomed tooltips (cell/pixel, Result/Modified/Original RGB, ZX attribute/ink/paper/bright/flash); hover tracking also on main previews.
- **Themes** Classic/Dark/Light and **UI scale** 0.75–2.0x (HiDPI) in Options.
- **Fast exact resampling**: Scale/Position uses a parallel `stbir` path (`fast_resize.h`) for downscale and upscale; output stays byte-identical to the reference `stbir_resize_uint8` (verified by `resize_selftest`).
- Per-user configuration directory (`%APPDATA%\img2spec`, `~/.config/img2spec`, `~/Library/Application Support/img2spec`; override `IMG2SPEC_CONFIG_DIR`): presets, autosave, `imgui.ini`, crash log.
- Unsaved-changes prompt on exit; keyboard shortcuts `Ctrl+O` (load workspace), `Ctrl+S` (save), `Ctrl+E` (export video), `Space`/arrows in video mode.
- **File → Recent** list of the last 10 workspaces/images/videos (persisted in `<config>/recent.txt`); keyframe sidecars are stored next to the video (`<video>.keyframes.json`, legacy cwd path read as fallback).

### Video Mode

- Load video files (MP4, MOV, AVI, etc.) via ffmpeg
- Double-height timeline slider with frame-by-frame navigation
- Play/pause with forward/backward skip buttons
- All modifiers apply to every frame in real time
- Export via File → Export video... : mp4 / mkv with NVIDIA NVENC (HEVC), AMD AMF (HEVC), or software x264 (H.264); gif via palettegen+paletteuse (no audio)
- Configurable quality (CRF/QP, mp4/mkv) and scale multiplier (1x-32x)
- Export range: In/Out markers with RMB-drag on the timeline (LMB keeps scrubbing), sliders + exact frame fields in the Export window; off-range timeline parts are dimmed
- Audio muxed from source during encoding (single pass, AAC; cut to the export range)
- Playback **Loop** (repeats In–Out), scrub **frame skip** (refresh every N-th frame), In/Out jump buttons, `loading...` indicator and last-frame processing time
- Export **presets** (MP4 x1/x4, MKV x2, GIF x2), **export queue** (Add to queue / Start queue / Clear queue), ffmpeg/ffprobe status check, rough output size/time estimate
- **Audio playback** during video preview (ffmpeg PCM → SDL2 audio; follows Play/Pause/seek/Loop and In/Out range; Options → Mute video audio)
- Export formats validated by end-to-end test `video_export_e2e`
- Exports without keyframes/dumps automatically use parallel `--pipe-workers` (up to 8 workers) for faster encoding
- GUI preview processed asynchronously in a worker thread with drop-frame (Options → Async GUI preview, default on; GL uploads stay on the main thread)

GUI export, progress and cancellation use the cross-platform triple-pipe pipeline (`ffmpeg → img2spec --pipe → ffmpeg`) and work on Windows, Linux and macOS. The [Terminal video pipeline](#macos) remains available for scripting; ffmpeg and ffprobe must be in PATH (or next to the executable).

### Video Keyframes

- Save full modifier + device snapshots at specific frames
- Auto-capture: any parameter change on current frame creates/updates a keyframe (Options → Auto keyframe on parameter change, default off; use Update key / Add key buttons, or enable auto-capture)
- Hold semantics: settings apply from keyframe until the next one
- **Interpolation**: smooth parameter transitions between keyframes (checkbox + `--interpolate` CLI flag)
- Timeline markers (red diamonds) show keyframe positions
- Navigation buttons: `|< key`, `< key`, `> key`, `>| key`
- Sidecar storage: `<video>.keyframes.json` next to the video file
- Full snapshots: modifier stack, device type, and all options
- **Keyframes window** (dockable): key list with frame/modifier count, jump by click, Add/Update, Delete, Copy/Paste, Undo/Redo key, interpolation with Linear / Ease in-out curve, live-vs-keyframe mismatch indicator

### CLI & Pipe Mode

```
img2spec_video input.png workspace.isw -p output.png
```

| Flag | Description |
|------|-------------|
| `-p <file>` | Save PNG output |
| `-h <file>` | Save C header output |
| `-i <file>` | Save assembler include output |
| `-s <file>` | Save SCR output |
| `--pipe --width W --height H` | Read raw RGB24 frames from stdin and write RGBA frames to stdout |
| `--pipe-workers N` | Parallel processing of `--pipe` frames (N isolated worker contexts, ordered output; serial fallback with keyframes/dumps) |
| `--interpolate` | Enable keyframe interpolation in pipe mode |
| `--keys <file>` | Load keyframes for per-frame parameter switching |
| `--dump-scr <dir>` | Save every processed frame as raw device dump (`frame%06d.<ext>`) into `<dir>` |
| `--dump-png <dir>` | Save every processed frame as PNG (`frame%06d.png`) into `<dir>` |
| `--preset <file>` | Apply a preset JSON (Device + Stack snapshot) before processing/export |
| `--batch <in-dir> <out-dir>` | Convert every image in a folder (no GUI) |
| `--batch-format <fmt>` | Batch output format: `png` (default), `scr`, `h`, `inc` |
| `--batch-recursive` | Recurse into subfolders during `--batch` |
| `--batch-stdin` | Read JSON lines `{"input":"...","output":"...","format":"png"}` from stdin |
| `--version`, `--help` | Print version / short CLI usage and exit (no GUI) |

Dump extensions depend on the device: ZX Spectrum / ZXHalfTile → `.scr`, ZX3x64 → `.3sc`
(1 pixel set + 2 attribute sets, non-standard), C64Hires → `.h64`, C64Multicolor → `.m64`.

`-p` writes a PNG image, not a video. `--headless` is not implemented. `--pipe`, one-shot exports and `--batch` run without opening the GUI. See the complete [macOS example](#macos) below.

### Video Export Pipeline

```
ffmpeg (decode) -> img2spec_video --pipe (process) -> ffmpeg (encode + scale)
```

- Frames pass through anonymous pipes (no disk I/O)
- img2spec_video processes at device resolution (256x192 for the default ZX Spectrum device)
- Final ffmpeg scales output to `device_resolution x scale_multiplier`
- Output framerate = input framerate (probed `avg_frame_rate`, exact num/den via `-framerate`);
  override with `-r` in Extra ffmpeg params
- Windows GUI export muxes source audio during encoding (source as 2nd ffmpeg input,
  optional `-map 1:a:0?`, `-c:a aac`, `-shortest`); no post-pass remux, same as the macOS example
- Partial export: decoder seeks with `-ss` + `-frames:v`, audio input is cut with `-ss`/`-t`,
  `-progress` is measured against the range duration (not the full video)
- Progress is `max(decode frames, encode out_time)`: the decoder writes its own `-progress` file,
  so the bar also moves during GIF export (where `palettegen` buffers all frames and the encoder
  reports nothing until the end); the Export window shows a progress bar with elapsed time and ETA
- Default export filename: `<input>_spmz.<mp4|mkv|gif>` (extension follows the format)
- Video loading requires both ffmpeg and ffprobe in PATH; on Windows they can also be placed in the program folder
- Export window checkboxes **Save per-frame device dump to temp/scr** and **Save per-frame .png to temp/png**
  store every processed frame as `temp/scr/frameNNNNNN.<ext>` / `temp/png/frameNNNNNN.png`
  (numbering matches `--keys` frames)
- **Cleanup temporary files** removes the 6 service files (`img2spec_export.isw`,
  `img2spec_export_keys.json`, `img2spec_export_progress.txt`, `img2spec_export_decode_progress.txt`,
  `img2spec_export_stderr.log`; a legacy `img2spec_export.bat` from older builds is
  removed too if present) **plus** everything inside `temp/scr` and `temp/png`
  (the directories themselves are removed too); with Cleanup off all of it stays in `temp/`

---

## Building

### CMake (cross-platform)

```bash
mkdir build && cd build
cmake ..
make
```

Dependencies: SDL2, OpenGL. On Linux: GTK3. On macOS: AppKit. Vendored libdither C sources require C11 or newer (`C_STANDARD 11` is set in CMakeLists; MSVC needs `/std:clatest` or VS2019+ defaults — the legacy v120 toolset cannot build them, use a CMake-generated solution).

### macOS

Install the Xcode Command Line Tools (`xcode-select --install`) if needed. With Homebrew installed, run these commands from the repository root:

```bash
brew install cmake sdl2 ffmpeg
cmake -S . -B build-macos -DCMAKE_BUILD_TYPE=Release
cmake --build build-macos -j 4
./build-macos/img2spec_video
```

Launch from Terminal so the program inherits the PATH containing Homebrew's ffmpeg and ffprobe. OpenGL and AppKit come from the macOS SDK. The `build-macos/` directory is ignored by Git.

To export from Terminal, the following example resizes the input to 256x192 at 25 fps, converts it to the default ZX Spectrum format, and enlarges the result to 512x384. It uses CPU x264 and includes the first source audio stream when present. Run it from the repository root in zsh or bash, replacing `input.mp4` with your video path:

```bash
set -o pipefail
input="input.mp4"

ffmpeg -nostdin -i "$input" -map 0:v:0 \
  -vf "fps=25,scale=256:192" -f rawvideo -pix_fmt rgb24 - |
./build-macos/img2spec_video --pipe --width 256 --height 192 |
ffmpeg -nostdin -f rawvideo -pix_fmt rgba \
  -s 256x192 -framerate 25 -i - -i "$input" \
  -map 0:v:0 -map '1:a:0?' \
  -vf "scale=512:384:flags=neighbor" \
  -c:v libx264 -crf 17 -pix_fmt yuv420p \
  -c:a aac -shortest output.mp4
```

For saved modifiers, add `workspace.isw` before `--pipe`. Set `--width` and `--height` to the decoder's output size and the final ffmpeg `-s` to the workspace's device resolution. To reproduce settings made against the original video, remove the decoder's `-vf "fps=25,scale=256:192"`, use the original decoded frame dimensions, and set `-framerate` to the source frame rate (for example, `24000/1001`). This also preserves the frame numbering expected by `--keys "input.mp4.keyframes.json"`; add `--interpolate` to interpolate keyframes. Keep the device resolution constant throughout the export.

### Visual Studio

Generate the solution with CMake (`cmake -S . -B build -A x64 -DSDL2_DIR="<sdl2>\cmake"`), then open `build/Img2Spec.sln` (VS2022 toolset, x64 Release). The old pre-CMake `img2spectrum.vcxproj` is not maintained (libdither requires C11).

### MinGW cross-compile (Linux to Windows)

```bash
./build_w32.sh   # i686, static
./build_w64.sh   # x86_64, static
```

---

## Libraries & Licenses

| Library | License | URL |
|---------|---------|-----|
| **img2spec** | zlib/libpng | https://github.com/jarikomppa/img2spec |
| **SDL2** | zlib | https://www.libsdl.org/ |
| **Dear ImGui** | MIT | https://github.com/ocornut/imgui |
| **Parson** | MIT | https://github.com/kgabis/parson |
| **stb libraries** | Public Domain | https://github.com/nothings/stb |
| **libdither** | MIT | https://github.com/robertkist/libdither |
| **kdtree** (via libdither) | MIT-style, attribution required | https://github.com/jtsiomb/kdtree |
| **uthash** (via libdither) | BSD-style, attribution required | https://github.com/troydhanson/uthash |
| **tetrapal** (via libdither) | MIT | vendored in libdither |
| **ffmpeg** | GPL/LGPL | https://ffmpeg.org/ |

---

## Links

- Original project: https://github.com/jarikomppa/img2spec
- Fork (video + keyframes + CLI): https://github.com/nodeus/img2spec_video
- Author: https://nodeus.ru
