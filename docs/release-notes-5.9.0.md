# img2spec_video 5.9.0 — Release Notes

Дата: 2026-12-31. Ветка: `develop`, тег `v5.9.0`.

## Highlights

- **ImGui 1.93.2 docking UI**: полноценный DockSpace (Image/Zoomed, Modifiers,
  Add Modifiers, Options, Histograms, Cell inspector, Attrib/bitmap, Export,
  Keyframes), темы Classic/Dark/Light, масштаб UI 0.75–2.0x.
- **Удобство работы с видео**: Loop (In–Out), scrub frame skip, индикатор
  загрузки и время обработки, кнопки In/Out, пресеты экспорта, очередь
  экспорта, оценка размера/времени, статус ffmpeg/ffprobe.
- **Keyframes**: отдельное окно со списком (кадр/число модификаторов),
  Add/Update/Delete/Copy/Paste, Undo/Redo таблицы ключей, easing
  Linear/Ease in-out, индикатор расхождения live-состояния.
- **Пресеты и автосохранение**: панель Presets (встроенные стартовые,
  загрузка/сохранение/переименование/удаление/перезапись), пользовательский
  конфиг-каталог (`IMG2SPEC_CONFIG_DIR` override), автосейв раз в 60 с.
- **Превью и инспекция**: режимы All/Original/Modified/Result/A/B split,
  инспектор ячейки (ZX-атрибуты), Zoomed через `DrawList::AddImage`,
  кэш `attr_bitm`.
- **Галереи dither**: Ordered (43), Error Diffusion (19), Mono (11 семейств)
  с живыми превью на текущей палитре/режиме.
- **Производительность (M3)**: детерминированный seedable RNG вместо
  `srand(time(NULL))`, плоский кэш палитры, SSE2-поиск, Riemersma cache,
  MinMax/Edge fast paths, ScalePos identity fast-path — ускорение 1.8–4.6x.
- **CLI**: `--batch`, `--batch-format`, `--batch-recursive`, `--batch-stdin`,
  `--preset`; `--pipe`/экспорт без GUI.
- **Надёжность**: golden/CLI baseline byte-identical, 12 CTest-тестов,
  CI-матрица Windows/Linux/macOS + порог бенчмарков.

## Fixes

- Scale/Position не работал на сгенерированном стартовом изображении.
- Кнопка Error Diffusion Dither не растягивалась в панели Add Modifiers.
- Конфликт ImGui ID между вкладками превью и чекбоксами Original/Modified/Result.
- Недетерминизм libdither (grid/kallebach/varerrdiff/noise/jitter).
- Сохранение `VERSION` в файле встроенного пресета (некорректный JSON).

## Артефакты

CPack-архивы (workflow `.github/workflows/release.yml`, тег `v*`):
`img2spec_video-5.9-win64.zip` (с `SDL2.dll`), `img2spec_video-5.9-linux-x64.tar.gz`,
`img2spec_video-5.9-macos-arm64.zip`, рядом `.sha256`.

Локальный тестовый релиз: `out/m6/test-release/` (ZIP + распакованная папка +
`SHA256SUMS.txt`).

## Проверено

- CTest 12/12 (`golden_pipe` 12/12 exact, `cli_export` 4/4 exact, остальные
  selftest/семантика/E2E).
- `tests/check_benchmark.py` — 11/11 кейсов в пределах порогов.
- `--ui-smoke` без ID-конфликтов; `batch_cli`; `video_export_e2e`.
- Тестовый релиз: распакованный exe проходит golden/CLI и selftests.

## Известные ограничения

- baseline-манифесты `linux`/`darwin` ещё не записаны (CI в deterministic
  режиме); macOS сборка — arm64 без `.app`/notarization; Linux архив требует
  системные SDL2/GTK3.
- Тяжёлые оптимизации P2 (stbir, ZX3x64 lookup, многопоточный pipe,
  асинхронный GUI) и кастомные палитры отложены (см. `plan.md`/`TODO.md`).
