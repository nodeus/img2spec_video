# img2spec_video 5.9.7 — Release Notes

Дата: 2027-01-01. Ветка: `develop`, тег `v5.9.7`.

Патч-релиз: исправлено падение при переходе по keyframes.

## Причина и исправление
- В снимке keyframe `OrderedDither` (матрица Interleaved Gradient) с параметрами
  `A=0, B=0` функция libdither `get_interleaved_gradient_noise()` возвращает
  `NULL` (все пороги нулевые). `LD_ShiftOrdered()` и `ordered_dither_color()`
  разыменовывали указатель → access violation при переходе на такой keyframe
  (кнопки `|< key`, `< key`, `> key`, `>| key` и клик по превью в списке).
- `LD_GetOrdered()` теперь при `NULL`-матрице откатывается на Bayer 8x8,
  `LD_ShiftOrdered()` защищён от `NULL`, `OrderedDitherModifier::process()` и
  `MonoDitherModifier::process()` (ordered family) проверяют указатель.
- Новый регрессионный тест `ordered_selftest` (`--ordered-selftest`, CTest)
  прогоняет вырожденные параметры через оба модификатора.

## Проверки
- Воспроизведение на `Radiohead - Creep_720p.mp4.keyframes.json` (key 908):
  до фикса — `0xC0000005`, после — успешная обработка кадра.
- CTest: **16/16** (включая `ordered_selftest`, `preview_selftest`, `ui_smoke`).
- Сборка Release, `--version` → 5.9.7.
- `cpack` ZIP: `img2spec_video-5.9.7-win64.zip`.
