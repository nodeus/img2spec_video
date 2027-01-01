# Documentation index

Current version: **5.9.9** (tag `v5.9.9`).

## Milestone notes (historical, v5.9 → 5.9.0)

- `m0-baseline.md` — compatibility and performance baseline.
- `m1-foundation.md` — platform/video/CLI foundation modules.
- `m2-video-keyframes.md` — responsive video preview and keyframe correctness.
- `m3-performance.md` — processing performance optimizations.
- `m4-ui-foundation.md` — ImGui docking upgrade, Undo/Redo, presets.
- `m5-product-layer.md` — preview modes, autosave, Scale/Position fix.
- `m6-release.md` — packaging and release automation.

These files describe the original M0–M6 stages (5.9.0). Later changes are
listed in `CHANGELOG.md` and the release notes below.

## Release notes

- `release-notes-5.9.0.md` — foundation, performance, docking UI, CLI batch, release packaging.
- `release-notes-5.9.1.md` — keyframes sidecar fixes, recursive batch, Recent files, `--version`/`--help`.
- `release-notes-5.9.2.md` — built-in presets, video autosave, palette cache, UI smoke fixes.
- `release-notes-5.9.3.md` — multithreaded `--pipe`/export, async GUI preview, ZX3x64 lookup, custom palette editor, Linux `.deb`.
- `release-notes-5.9.4.md` — release packaging fixes (`readme.md` case, `.deb` docs, Windows build all targets).
- `release-notes-5.9.5.md` — frozen video preview fix (`gSourceVersion` in worker, `gImageEpoch`, `preview_selftest`).
- `release-notes-5.9.6.md` — Attribute/Bitmap refresh from async preview, video preview audio + mute option.
- `release-notes-5.9.7.md` — crash fix when navigating to keyframes with degenerate ordered dither gradient matrices.
- `release-notes-5.9.8.md` — parameter safety audit (device options, modifiers, Curve, libdither null guards, `params_selftest`).
- `release-notes-5.9.9.md` — exact parallel `stbir` (`fast_resize.h`, `resize_selftest`), opt-in keyframe auto-capture, module refactor and dead-code cleanup.
- `audit-params.md` — detailed parameter safety audit table (5.9.8).

## Related documentation

- `../readme.md` / `../README_ru.md` — user documentation (English / Russian).
- `../CHANGELOG.md` — full change history.
- `../tests/README.md` — CTest suites, golden/CLI baselines, benchmarks.
