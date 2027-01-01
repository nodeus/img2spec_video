# img2spec_video 5.9.2 — Release Notes

Дата: 2027-01-01. Ветка: `develop`, тег `v5.9.2`.

## Изменения
- **Пресеты**: встроенные `ZX Ordered Bayer 8x8` и `ZX Mono Riemersma`;
  применение пресета в режиме keyframes обновляет ключ текущего кадра;
  тултипы MonoDither (Mask apply, Invert, линейная гамма).
- **Автосейв** в видео-режиме — `<video>.autosave.isw` рядом с видео,
  Recover autosave ищет его и падает обратно на глобальный.
- **Производительность**: точный direct-mapped кэш поиска цвета палитры
  (ZX/ZX3x64), ScalePos без stbir при `mScale == 1` и совпадении размеров
  источника/устройства (любые смещения).
- **UI smoke**: `--ui-smoke` открывает все панели; значение
  `--ui-smoke-frames` не попадает в позиционные файлы.
- **Документация/workflow**: `baselines.yml` (ручная запись baseline
  `linux`/`darwin`), обновления README/AGENTS/plan/TODO.

## Проверка
- CTest **12/12** (golden 12/12 exact, CLI 4/4 exact, selftests, семантика,
  `dither_determinism`, `ui_smoke`, `batch_cli`, `video_export_e2e`,
  `frame_loader`), `check_benchmark.py` — в пределах порогов.

## Известные ограничения
См. `TODO.md`: тяжёлые P2-оптимизации (stbir при масштаб≠1, многопоточный
`--pipe`, асинхронный GUI, дальнейший ZX3x64 lookup), baseline-прогон
`linux`/`darwin` и платформенные пакеты (macOS `.app`/universal, Linux
AppImage/deb), кастомные палитры, превью ключей, разбиение `main.cpp` и
чистка предупреждений MSVC.
