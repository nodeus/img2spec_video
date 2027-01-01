# img2spec_video 5.9.3 — Release Notes

Дата: 2027-01-01. Ветка: `develop`, тег `v5.9.3`.

## Highlights
- **Многопоточный `--pipe`**: `--pipe-workers N` (1..64) с изолированными
  `ProcContext`, сохранением порядка кадров и fallback на 1 поток для
  keyframes/дампов. Экспорт видео без keyframes/дампов автоматически
  использует воркеры (до 8).
- **Асинхронное превью GUI**: worker-поток с drop-frame по поколению запроса,
  GL-текстуры обновляются только в main-потоке; переключатель
  Options → Async GUI preview (по умолчанию включён).
- **ZX3x64 lookup**: точный клеточный отбор кандидатов (сетка 16³ по RGB,
  консервативная оценка по неравенству треугольника, тот же tie-break);
  `zx3x64` 5.22 → 2.81 мс/кадр (~1.9x), golden/benchmark-хэши бит-в-бит.
- **ScalePos**: fast-path при совпадении выходных и исходных размеров + кэш
  ресемплинга по версии источника и параметрам.
- **Кастомные палитры**: окно Palette editor (16 цветов ZX/C64 или 192 ZX3x64),
  экспорт/импорт JSON, сброс к дефолту; инвалидация таблиц и кэшей палитры
  (ZX/C64 lookup, dither `CachedPalette`).
- **Превью ключей**: миниатюры исходных кадров в списке окна Keyframes
  (ленивая асинхронная загрузка, GL-загрузка в main-потоке).
- **Тултипы**: все параметры MonoDither по семействам, настройки экспорта
  (Scale, Extra params, loglevel) и GIF (палитра, игнор CRF/энкодера).

## Сборка и упаковка
- Сборка Release под MSVC без предупреждений (`C4005/C4390/C4996/LNK4217/LNK4044`).
- Рефакторинг: `core/recent_files.*`, `export_queue.h`, `history.h`,
  `autosave.h`.
- Linux `.deb` в релизных артефактах (`packaging/linux/make_deb.sh`, sha256),
  зависимости `libsdl2-2.0-0`, `libgtk-3-0`, `libgl1`.
- Авто-запись baseline `linux`/`darwin` в релизном workflow сохранена
  (`commit-baselines`).

## Тесты
- CTest `14/14`: golden 12/12, CLI 4/4, keyframes, dither determinism,
  ui_smoke (все окна), batch, pipe_workers, cli_info, video_export_e2e,
  frame_loader, selftests.
- Benchmark gate: 11/11 кейсов в пределах порогов.

## Ограничения
- macOS `.app` bundle / universal / codesign / notarization и Linux AppImage
  не реализованы (нужны macOS-раннер с сертификатами и отдельная упаковка).
- Ускорение самого `stbir` при реальном масштабе ≠1 (новый кадр) остаётся
  открытым; повторная обработка без смены источника уже использует кэш.
