# img2spec_video 5.9.9 — Release Notes

Дата: 2027-01-02. Ветка: `develop`, тег `v5.9.9`.

Ускорение ресемплинга `Scale/Position` точным параллельным `stbir`, опция
авто-захвата keyframes теперь выключена по умолчанию, дальнейшее разбиение
`main.cpp` и чистка технического долга.

## Производительность
- **Scale/Position / `stbir`**: новый `src/fast_resize.h` — точный параллельный
  путь для `stbir_resize_uint8` (downscale и upscale по обеим осям):
  - постоянный thread-pool (до 8 потоков);
  - параллельные горизонтальный (decode + resample) и вертикальный
    (накопление + encode) проходы;
  - те же коэффициенты фильтра и тот же порядок float-операций, что у
    `stb_image_resize`, поэтому результат **побайтово идентичен**
    `stbir_resize_uint8`;
  - при отказе/неприменимости используется стоковый `stbir_resize_uint8`.
- `stbir` 320×200→240×150: ~1.05 → ~0.5 мс/кадр (~2×).
- Бенчмарк `zx_filters`: ~6.99 → ~6.49 мс/кадр (в релизном прогоне 6.62 мс/кадр,
  лимит 30); `legacy_v54` 4.43 мс/кадр (лимит 35).
- Golden/CLI-выводы не изменились (бит-в-бит).

## Поведение / UI
- **Авто-захват keyframe по умолчанию выключен**:
  `Options → Auto keyframe on parameter change` (`Config.gOptKeyAutoCapture`,
  по умолчанию **false**). Изменение параметров больше не создаёт/не обновляет
  keyframe, пока опция не включена; кнопки `Update key` / `Add key` и явные
  операции с keyframes работают всегда. Опция учитывается в основном цикле,
  настройках устройств и при загрузке пресетов; `autosave_selftest` проверяет
  её сохранение/загрузку.

## Рефакторинг / техдолг
- **`main.cpp` разбит дальше** (4754 → 1620 строк): вынесены
  `src/selftests.h` (скрытые CLI/self-test режимы), `src/workspace_presets.h`
  (workspace/preset helpers), `src/main_loop_helpers.h` (export/history/dirty
  preview/periodic/unsaved-prompt/video loop helpers).
- **Платформенные вызовы централизованы**: `apply_window_topmost()`
  (`ui_chrome.h`), `export_install_crash_handler()` (`exportmanager.h`),
  стартовый cwd через `platform::get_cwd()` — прямых Win32-вызовов в
  старте/главном цикле не осталось.
- **Удалён мёртвый код**: `#if 0`-блок в `zx3x64device.h`, старый
  закомментированный `glTexImage2D`, неиспользуемые include в `main.cpp`.

## Тесты
- Новый `resize_selftest` (`--resize-selftest`, CTest): побайтовое сравнение
  параллельного пути с `stbir_resize_uint8` на 19 комбинациях размеров/масштабов
  (downscale, upscale, mixed, мелкие/нечётные размеры).
- Итого CTest: **18/18** (golden/CLI baseline, selftests, `ui_smoke`, video,
  frame_loader).
- `ui_smoke`: PASS (40 кадров, без конфликтов ImGui ID).
- Benchmark gate: **11/11** в пределах порогов.

## Проверки
- Сборка Release (Windows x64, MSVC), `--version` → `img2spec_video 5.9.9`.
- `ctest --test-dir build -C Release --output-on-failure` → **18/18**.
- `cpack` ZIP: `img2spec_video-5.9.9-win64.zip`
  (SHA-256 `eacef58ea631f03743506f8b6610c29e054c9c7c2eb4300473c9784fe6da91dd`).
- GitHub Release workflow на теге `v5.9.9` публикует архивы Windows/Linux/macOS
  (x64) и Linux `.deb` и дописывает linux/darwin baseline в `develop`.

## Документация
- Версия поднята до 5.9.9 (CMake, `PACKAGE_VERSION`, Windows resource,
  README/README_ru, docs, tests, release workflow fallback).
- Добавлены `docs/release-notes-5.9.9.md`, обновлены `CHANGELOG.md`,
  `docs/README.md`, `tests/README.md`.
