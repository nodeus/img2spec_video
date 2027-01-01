# TODO — текущий backlog img2spec_video (после релиза 5.9.0)

Исторический аудит v5.4 закрыт (фазы 1–3 выполнены в M0–M3); актуальный
подробный план и статусы — в `plan.md`. Ниже — оставшиеся пункты по
приоритету.

## P2 — производительность (отложено, требует бенчмарков и проверки golden)

- [ ] **ScalePos / stbir**: ускорить/кэшировать реальное масштабирование
      (identity fast-path уже есть; ~2.8 мс/кадр на 320×200→256×192).
- [~] **ZX3x64**: добавлен точный direct-mapped кэш `(first,count,RGB24)`
      в `rgb_to_speccy_pal` (результат бит-в-бит, `zx3x64` ~4.84 мс/кадр);
      дальнейшее ускорение поиска по 208 цветам (SIMD-разбиение/иерархия) —
      открыто.
- [ ] **Многопоточный `--pipe`/экспорт**: N воркеров с сохранением порядка
      кадров (сейчас обработка однопоточная).
- [ ] **Асинхронная обработка в GUI**: тяжёлые стеки не должны ронять
      отзывчивость превью (drop/frame-skip или worker-поток).

## P3 — платформы и релиз

- [ ] **Baseline-манифесты `linux`/`darwin`**: выполнить
      `python3 tests/test_golden.py --exe build/img2spec_video --update` и
      `python3 tests/test_cli.py --exe build/img2spec_video --update` на
      Ubuntu/macOS, закоммитить секции манифестов (сейчас CI в
      deterministic-режиме).
- [ ] **Релизные артефакты**: macOS `.app` bundle + universal
      (`arm64`/`x86_64`) + codesign/notarization; Linux self-contained
      (AppImage или `.deb`).
- [ ] Проверить release workflow на теге и при необходимости ужесточить
      (matrix smoke, подпись/контрольные суммы).

## P4 — продуктовые доработки

- [ ] **Кастомные палитры/устройства**: импорт/редактор палитры,
      пользовательские форматы дампов.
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

- [ ] Превью ключей в списке окна Keyframes.
- [~] Подсказки MonoDither: семейство и Mask apply описаны; осталось
      несколько параметров и GIF-настроек.
- [ ] Ручной UI-аудит: растяжение кнопок/подписи/слайдеры во всех окнах.

## Сделано вне очереди
- [x] Keyframes sidecar сохраняется рядом с видео (`<video>.keyframes.json`),
      чтение fallback на старый путь в cwd.
- [x] `docs/m0`–`docs/m6` помечены статусом релиза 5.9.0.

## Технический долг

- [ ] Разбить `main.cpp` (~3000+ строк) на модули панелей (Image,
      Modifiers/Presets, Keyframes, Options, Export, History); убрать
      дублирование `#ifdef _WIN32`.
- [~] Почистить предупреждения MSVC (`C4312`, `C4244`, `LNK4217`), мёртвый
      код и закомментированные блоки. Legacy `gOptImagesDocked` задокументирован
      в `AGENTS.md` (оставлен для совместимости формата `.isw`).
- [ ] Проверить `docs/m0`–`docs/m6` на актуальность после релиза.

## Проверки перед следующим релизом

- `ctest --test-dir build -C Release --output-on-failure` — 12/12 зелёные.
- `python tests/benchmark.py --runs 2 --frames 8` + `tests/check_benchmark.py`.
- Ручной смоук: Scale/Pos, Undo/Redo (live и keyframes), пресеты, галереи,
      инспектор ячейки, видео/loop/очередь экспорта, A/B split, batch CLI.
- `cpack` ZIP/TGZ, проверить содержимое и `SHA256SUMS`.
