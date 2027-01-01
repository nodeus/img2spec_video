# TODO — текущий backlog img2spec_video (после релиза 5.9.6)

5.9.5: фикс зависания превью видео при перемотке/Play в async-режиме
(`gSourceVersion` в worker-потоке, `gImageEpoch` при применении результата,
новый `preview_selftest`). 5.9.6: Attribute/Bitmap обновляются в async-режиме
(копирование preview-состояния устройства) + звук видео (SDL2 audio + ffmpeg
PCM, Mute video audio). Вошло в 5.9.3/5.9.4/5.9.5/5.9.6: многопоточный `--pipe` (`--pipe-workers N`, `ProcContext` +
воркеры) и параллельный экспорт, асинхронный GUI-preview, точный ZX3x64
lookup (5.22→2.81 мс/кадр), ScalePos fast-path/кэш ресемплинга, кастомные
палитры (редактор + JSON), превью ключей, тултипы MonoDither/экспорта,
рефакторинг (`core/recent_files.*`, `export_queue.h`, `history.h`,
`autosave.h`), чистка предупреждений MSVC (Release без предупреждений),
Linux `.deb` в release workflow, тест `cli_info`. В 5.9.4 исправлены релизная
упаковка Linux (`readme.md` в нижнем регистре, документы в `.deb`) и сборка
всех тестовых целей (включая `frame_loader_test`) в Windows CI/Release.

Осталось (крупные/платформенные): ускорение самого stbir при реальном
масштабе ≠1, macOS `.app`/universal/codesign/notarization и AppImage,
прогон/подтверждение авто-записи baseline `linux`/`darwin` в релизном
workflow, разбиение остальных панелей `main.cpp`, пользовательские форматы
дампов/устройства (опционально).

Исторический аудит v5.4 закрыт (фазы 1–3 выполнены в M0–M3); актуальный
подробный план и статусы — в `plan.md`. Ниже — оставшиеся пункты по
приоритету.

## P2 — производительность (отложено, требует бенчмарков и проверки golden)

- [~] **ScalePos / stbir**: fast-path при `w==srcW && h==srcH` и кэш
      ресемплинга по `gSourceVersion` + параметрам (повторная обработка
      без смены кадра не вызывает stbir). Ускорение самого stbir при
      реальном масштабе ≠1 (новый кадр) — открыто.
- [x] **ZX3x64 lookup**: точный клеточный отбор кандидатов (сетка 16³ по RGB,
      надмножество истинного ближайшего по неравенству треугольника,
      tie-break и direct-mapped кэш сохранены). `zx3x64` 5.22→2.81 мс/кадр
      (~1.9x), golden/benchmark-хэши бит-в-бит.
- [x] **Многопоточный `--pipe`/экспорт**: `--pipe-workers N` — пул воркеров
      с изолированными `ProcContext` (device/стек/буферы), порядок кадров
      сохраняется; fallback на 1 поток при keyframes/дампах. Тест `pipe_workers`.
      Ускорение на 12 кадрах: `zx_dithers` 169→116 мс, `zx_filters` 148→95 мс
      (с учётом старта процесса).
- [x] **Асинхронная обработка в GUI**: worker-поток с `ProcContext`,
      double-buffer и drop-frame по поколению; GL-текстуры обновляются только
      в main-потоке (`gMainThreadId`); Options → Async GUI preview
      (`Config.gOptAsyncPreview`, default on), sync-fallback при экспорте.

## P3 — платформы и релиз

- [~] **Baseline-манифесты `linux`/`darwin`**: в `release.yml` добавлена
      авто-запись (`setup-linux/macOS` тесты `--update` -> артефакты
      `baselines-linux`/`baselines-darwin` -> job `commit-baselines` сливает
      и пушит манифесты в `develop`). `linux` baseline записан из релизного
      прогона `v5.9.4` и влит в `tests/golden_manifest.json` /
      `tests/cli_manifest.json`; исправлен путь к скачанным артефактам
      (файлы лежат без префикса `tests/`). `darwin` ждёт доступного
      macOS-раннера (job остаётся queued); `baselines.yml` доступен вручную.
- [~] **Релизные артефакты**: Linux `.deb` добавлен
      (`packaging/linux/make_deb.sh`, шаг `Package Linux .deb` в `release.yml`,
      отдельные артефакт/ассет с sha256; зависимости `libsdl2-2.0-0`,
      `libgtk-3-0`, `libgl1`). macOS `.app` bundle + universal
      (`arm64`/`x86_64`) + codesign/notarization — блокер: нет macOS-раннера
      с сертификатами/нотаризацией в этой сессии; AppImage не делался.
- [ ] Проверить release workflow на теге и при необходимости ужесточить
      (matrix smoke, подпись/контрольные суммы).

## P4 — продуктовые доработки

- [x] **Кастомные палитры**: окно Palette editor (ColorEdit по палитре
      устройства: 16 цветов ZX/C64 или 192 ZX3x64), экспорт/импорт JSON,
      сброс к дефолту; инвалидация ZX/C64 precomputed таблиц, palette lookup
      кэша и CachedPalette у dither-модификаторов (`gPaletteVersion`).
      Пользовательские форматы дампов/устройства — отдельно (не делалось).
- [x] **MRU последних файлов**: File → Recent (до 10, сохраняется в
      `<config>/recent.txt`, Clear recent).
- [x] Расширены встроенные пресеты: `ZX Ordered Bayer 8x8`,
      `ZX Mono Riemersma` (примеры стеков) к базовым ZX/ZX3x64/C64.
- [x] Автосейв workspace в видео-режиме пишется рядом с видео
      (`<video>.autosave.isw`), Recover autosave ищет его и падает обратно на
      глобальный `<config>/img2spec_autosave.isw`.
- [x] **Пресеты и keyframes**: применение пресета в видео-режиме с
      загруженными keyframes обновляет ключ текущего кадра (не пишет
      live-историю).
- [x] Рекурсивный `--batch` с сохранением структуры каталогов
      (`--batch-recursive`: относительные пути сохраняются под out-dir).

## P1 — мелкие UX-остатки

- [x] Превью ключей в списке окна Keyframes: миниатюры исходных кадров
      (отдельный ленивый `FrameLoader`, до 64×48, one-in-flight, текстуры
      в main-потоке, кэш по кадру, очистка при смене видео/выходе).
- [x] Подсказки MonoDither: семейство, Mask apply, Strength, seed и все
      параметры семейств (Threshold/Grid/Pattern/Dot/Lippens/Var/DBS/Kall/
      Riemersma/ErrDiff/Ordered) описаны; для Export — Scale, Extra params,
      loglevel и GIF-настройки (палитра/игнор CRF).
- [x] Ручной UI-аудит: исправлено обрезание подписей — RGB-чекбоксы
      сокращены до R/G/B (с тултипами), кнопка сброса `Rst`, левая/правая
      панели по умолчанию шире (0.20/0.38), подписи и ширины окон проверены
      в `ui_smoke` (все окна открыты).

## Сделано вне очереди
- [x] Keyframes sidecar сохраняется рядом с видео (`<video>.keyframes.json`),
      чтение fallback на старый путь в cwd.
- [x] `docs/m0`–`docs/m6` помечены статусом релиза 5.9.0.

## Технический долг

- [~] Разбить `main.cpp`: вынесены `core/cli.*`, `core/convert.*`,
      `core/recent_files.*`, `platform/*`, `video/*`, `export_queue.h`,
      `dither_gallery.h`, `history.h` (Undo/Redo), `autosave.h`. Осталось:
      панели Image, Modifiers/Presets, Keyframes, Options, Export; убрать
      дублирование `#ifdef _WIN32`.
- [x] Почистить предупреждения MSVC: сборка Release без C4005/C4390/C4996/
      LNK4217/LNK4044 (`MODULE_API_EXPORTS` для C++ TU, `_CRT_SECURE_NO_WARNINGS`
      точечно, `--whole-archive` только MinGW, пустые `;` заменены). Мёртвый
      код/закомментированные блоки — по мере разбиения `main.cpp`. Legacy
      `gOptImagesDocked` задокументирован в `AGENTS.md` (оставлен для
      совместимости формата `.isw`).
- [x] Проверены `docs/m0`–`docs/m6` после релиза: все помечены «Статус
      релиза 5.9.0» и остаются историческими описаниями этапов; актуальные
      изменения после 5.9.2 отражены в CHANGELOG/TODO/README.

## Проверки перед следующим релизом

- `ctest --test-dir build -C Release --output-on-failure` — 15/15 зелёные.
- `python tests/benchmark.py --runs 2 --frames 8` + `tests/check_benchmark.py`.
- Ручной смоук: Scale/Pos, Undo/Redo (live и keyframes), пресеты, галереи,
      инспектор ячейки, видео/loop/очередь экспорта, A/B split, batch CLI.
- `cpack` ZIP/TGZ, проверить содержимое и `SHA256SUMS`.
