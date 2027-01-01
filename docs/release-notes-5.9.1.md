# img2spec_video 5.9.1 — Release Notes

Дата: 2027-01-01. Ветка: `develop`, тег `v5.9.1`.

Патч-релиз после 5.9.0: исправления и небольшие улучшения рабочего процесса.

## Исправления
- **Sidecar keyframes** сохраняется рядом с видео (`<video>.keyframes.json`);
  при загрузке поддерживается старый путь в каталоге запуска (fallback).
- **Встроенные пресеты**: поле `WhatIsThis` содержало литерал `VERSION`
  (невалидный JSON) — исправлено.
- **Scale/Position** на сгенерированном стартовом изображении работает
  (исправление регрессии, вошедшее в линию 5.9.x).

## Улучшения
- **`--batch-recursive`** сохраняет структуру подкаталогов под выходным
  каталогом (вместо плоского префикса `sub_`).
- **File → Recent** (MRU): последние 10 workspace/изображений/видео,
  хранится в `<config>/recent.txt`, пункт Clear recent.
- CLI **`--version`** и **`--help`** (без GUI/SDL), справка по всем флагам.
- Подсказки MonoDither: описание семейства и Mask apply.
- Документация: `docs/release-notes-5.9.0.md`/`5.9.1.md`, актуальные
  README/README_ru (CLI, recent, sidecar), `AGENTS.md`, `plan.md`, `TODO.md`,
  `tests/README.md`, статусы в `docs/m0`–`docs/m6`.

## Проверка
- CTest **12/12**: golden 12/12 exact, CLI 4/4 exact, остальные
  selftest/семантика/E2E (`history`, `preset`, `cell`, `autosave`,
  `dither_determinism`, `ui_smoke`, `batch_cli`, `video_export_e2e`,
  `frame_loader`).
- `tests/check_benchmark.py` — 11/11 в пределах порогов.
- Тестовый релиз: распакованный exe проходит golden/CLI и selftests.

## Артефакты
Workflow `.github/workflows/release.yml` (тег `v5.9.1`) собирает:
`img2spec_video-5.9-win64.zip` (с `SDL2.dll`),
`img2spec_video-5.9-linux-x64.tar.gz`, `img2spec_video-5.9-macos-arm64.zip`
и `.sha256`. Локальный тестовый релиз — `2027-01-01_v5.9.1/`.

## Известные ограничения
См. `TODO.md`: тяжёлые оптимизации P2 (stbir/ZX3x64/locale многопоточность),
baseline `linux`/`darwin`, macOS `.app`/notarization, Linux AppImage/deb,
кастомные палитры, превью ключей, разбиение `main.cpp`.
