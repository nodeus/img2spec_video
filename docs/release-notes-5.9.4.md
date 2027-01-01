# img2spec_video 5.9.4 — Release Notes

Дата: 2027-01-01. Ветка: `develop`, тег `v5.9.4`.

Патч-релиз: исправления релизной сборки и упаковки после 5.9.3.

## Исправления
- **Linux CPack**: `install(FILES readme.md ...)` вместо `README.md` —
  исправлена ошибка `cmake_install.cmake:62` «cannot find README.md» на
  регистрозависимых файловых системах.
- **Linux `.deb`**: `packaging/linux/make_deb.sh` включает `readme.md`,
  `README_ru.md`, `CHANGELOG.md` в `/usr/share/doc/img2spec_video`.
- **Windows CI и Release**: собираются все цели (включая `frame_loader_test`),
  а не только `img2spec_video` — CTest больше не падает с `Not Run` для
  `frame_loader`.
- **Release workflow**: версия по умолчанию для `workflow_dispatch` обновлена
  до 5.9.4.

## Состояние 5.9.3/5.9.4
- Многопоточный `--pipe` и экспорт, асинхронное GUI-превью, ZX3x64 lookup
  (5.22→2.81 мс/кадр), ScalePos fast-path/кэш ресемплинга, кастомные палитры
  (редактор + JSON), превью ключей, тултипы MonoDither/экспорта, рефакторинг
  (`core/recent_files.*`, `export_queue.h`, `history.h`, `autosave.h`),
  сборка MSVC Release без предупреждений, Linux `.deb` в релизных артефактах.
- CTest: **14/14**; golden/CLI baseline — бит-в-бит; benchmark gate 11/11.

## Ограничения
- macOS `.app`/universal/codesign/notarization и AppImage не реализованы;
  macOS-раннер в GitHub Actions может оставаться в очереди.
- Ускорение самого `stbir` при реальном масштабе ≠1 остаётся открытым.
