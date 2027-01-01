# img2spec_video 5.9.5 — Release Notes

Дата: 2027-01-01. Ветка: `develop`, тег `v5.9.5`.

Патч-релиз: исправлено зависание превью видео при асинхронной обработке.

## Исправления
- **Перемотка и Play**: worker-поток асинхронного превью не увеличивал
  thread-local `gSourceVersion`, из-за чего кэш `ScalePosModifier` всегда
  возвращал первый кадр — превью не менялось при перемотке и воспроизведении.
  Теперь версия источника увеличивается в worker-потоке на каждом новом кадре.
- **Кэши атрибутов**: при применении асинхронного результата увеличивается
  `gImageEpoch`, поэтому `attr_bitm()` (ZX/C64) обновляется синхронно с
  основным превью.
- **Регрессионный тест**: новый `preview_selftest` (`--preview-selftest`,
  CTest) прогоняет два разных исходных кадра через async-worker с активным
  `ScalePos` и проверяет изменение результата. Всего тестов CTest: **15**.

## Прочее
- Документация обновлена до 5.9.5: README/README_ru, CHANGELOG, AGENTS,
  plan, TODO, tests/README, release notes.

## Проверки
- Сборка Release, `img2spec_video --version` → 5.9.5.
- CTest: **15/15** (включая `preview_selftest`, golden/CLI baseline, ui_smoke).
- `cpack` ZIP: `img2spec_video-5.9.5-win64.zip`.
