# img2spec_video 5.9.6 — Release Notes

Дата: 2027-01-01. Ветка: `develop`, тег `v5.9.6`.

Патч-релиз: обновление Attribute/Bitmap в async-превью и звук видео.

## Исправления
- **Окно Attribute/Bitmap** больше не чёрное и обновляется вместе с превью:
  worker-устройство после `filter()` передаёт снимок своих буферов
  (ZX: атрибуты/битмапы, C64: атрибуты/битмап) в main-устройство
  (`Device::snapshot_preview_state` / `restore_preview_state`), после чего
  `attr_bitm()` перерисовывает текстуры.
- `preview_selftest` дополнен проверкой восстановления и смены
  attribute/bitmap-состояния между кадрами.

## Новое
- **Звук при воспроизведении видео**: отдельный поток декодирует PCM
  (`ffmpeg`, s16le stereo, частота аудио-устройства), main-поток подаёт
  данные в очередь SDL2-аудио. Запуск на Play, остановка на Pause,
  перезапуск при перемотке и Loop, диапазон In/Out учитывается.
  В Options добавлен чекбокс **Mute video audio** (`Config.gOptVideoMute`).
  Экспорт видео (mux AAC) не изменён.

## Проверки
- Сборка Release, `--version` → 5.9.6.
- CTest: **15/15** (включая `preview_selftest` и `ui_smoke`).
- `cpack` ZIP: `img2spec_video-5.9.6-win64.zip`.
