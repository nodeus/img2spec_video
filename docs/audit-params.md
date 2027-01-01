# Аудит настраиваемых параметров (5.9.8)

Цель: проверить, могут ли падать приложение (NULL-разыменование, выход за
границы массива, деление на ноль, огромные аллокации) значения, приходящие из
UI, keyframe-снимков, пресетов и workspace/JSON.

## Найдено и исправлено

| Область | Риск | Исправление |
|---|---|---|
| OrderedDither / MonoDither ordered | `get_interleaved_gradient_noise()` возвращает `NULL` при `A=0/B=0`; `LD_ShiftOrdered`/`ordered_dither_color` разыменовывали его | `LD_GetOrdered`: клампы `gradSize` 2..64, `varStep` 0..100, `A/B` 0..1, `C` 0..100; fallback Bayer 8x8; `LD_ShiftOrdered` проверяет `NULL`/нулевые размеры; guards в `process()` |
| Quantize | `mLevels > 8` переполнял `float point[MAX_LEVELS]`; `mLevels < 2` давал деление на 0 | Клампы 2..8 в `deserialize` и `process`; клампы `mScale`/`mNudge`/`mRange` |
| Blur | `mAreaX/Y` из JSON/снимка без ограничений (нулевой/огромный `div`) | Клампы 1..32 в `deserialize` и `process` |
| MinMax | ядро >64 уходило в медленный путь с циклом по произвольному `mAreaY` | Клампы 1..20 в `deserialize` и `process` |
| Device options (`readOptions`) | `mOptCellSize` вне 0..3 давал UB сдвига `8 >> mOptCellSize`; ширина/высота ячеек >128/512 → выход за `bitmap*`/`mSpectrum*`/`mAttributes`; `mOptPaper`/`mOptEmptyCellInkColor` индексировали палитру | Клампы для ZX, ZX3x64, ZXHalfTile, C64Hires, C64Multicolor; `mXRes` ≤ 1024, `mYRes` ≤ 512 |
| Device options UI | смена размера ячейки считала высоту ячеек из `mXRes` и могла вывести разрешение за лимит при сохранении/загрузке | Сохранение высоты в пикселях, клампы; исправлено в ZX, ZXHalfTile, C64Hires |
| C64 Multicolor | запись `papercolor` в `mAttributes[ymax*2*cells]` при 128×512/1-строчной ячейке попадала на 1 байт за массив; `savescr` читал его | Массив увеличен на 1 байт; `memset` по `sizeof` |
| ErrorDiffusionDither | `LD_ERRDIFF[].fn()`/палитра могли быть `NULL`; нет клампов параметров | Клампы `mDirection`/`mSigma`/`mV`/`mSeed`, guards `mPal`/`mImg`/`mOut`/`m` |
| MonoDither (все семейства) | параметры из JSON не клампились; указатели libdither не проверялись | Клампы всех int/float-параметров в `deserialize`; guards указателей в `process` и галерее |
| ScalePos | `mScale`/`mX`/`mY` из снимка могли быть экстремальными → переполнение `h*w`, огромный `mTemp` | Клампы `mScale` 0..4, смещений ±65536; лимит 64M пикселей; клампы в `deserialize`/`process` |
| Curve | неинициализированные точки 3..15; вставка точки писала `points[16]` при полном массиве; `CurveValue` делил на 0 при одинаковых X; `points[left+1]` мог выйти за массив в UI | Инициализация всех 16 точек, санитизация из JSON, guard деления, исправлен индекс вставки/выбора |
| libdither bridge | `BytePalette_new`/`CachedPalette_new` могли вернуть `NULL` | Guards в `LD_EnsurePalette` и галереях |
| Device id | `Config.gDeviceId` вне 0..4 мог не совпадать с реальным устройством (палитра/редактор) | Кламп в `deserialize_snapshot_from_json` и `loadworkspace` |
| CLI `--pipe-workers` | огромное N → попытка создать N потоков/слотов (bad_alloc/terminate) | Кламп 1..64 в `main()` и в `run_pipe_workers()` |

## Проверки
- `params_selftest`: некорректные JSON-опции устройств (ZX/C64, включая
  `gDeviceId=999`, огромные/отрицательные размеры и индексы) и экстремальные
  параметры Quantize, Blur, MinMax, ScalePos, Curve, OrderedDither, MonoDither
  прогоняются через `process_image()` + `filter()` без падений.
- `ordered_selftest`: вырожденный Interleaved Gradient (`A=0, B=0`).
- `preview_selftest`: async worker + ScalePos cache + device state restore.
- Полный CTest: **17/17**; golden/CLI baseline — бит-в-бит.
