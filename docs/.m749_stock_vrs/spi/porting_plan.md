# План 1-в-1 stock управления L9779 VRS

## Статус и источники

Это только анализ и план. Production source и общие документы не изменены.

Использованы:

- stock I865LB52 full flash, Ghidra/Unicorn результаты из `findings.md` в этом
  каталоге;
- `firmware/hw_layer/drivers/gpio/l9779.cpp`;
- `firmware/config/boards/m74_9/board_configuration.cpp`;
- ST L9779WD-SPI DocID027721 Rev 2, раздел 6.14, таблицы 42–44, описания
  CONFIG_REG1/3/5/7 на страницах 114–119 и SPI protocol/Table 53.

Reset-значения ниже взяты из отдельных register tables, а не из прозаического
описания VRS. Это важно: CONFIG_REG1/2/3 имеют reset `0x08`, где единица находится
в reserved bit 3.

## Короткое решение

Для **строгого побайтового stock parity** минимальный набор в `vrs_configure()`:

| Register | Stock | Текущий effective rusEFI | Менять? | Причина |
|---|---:|---:|---|---|
| CONFIG1 | `0x02` | `0x02`, пишется | Нет | Уже совпадает, TX `0x0405` |
| CONFIG3 | `0x00` | `0x08` reset, не пишется | **Да** | Функциональные биты уже 00, но stock явно очищает reserved bit 3 |
| CONFIG5 | `0x1a` | `0xd8`, пишется | **Да** | Другой VRS_HYST и другие reserved bits; TX `0x1434` против текущего `0x15b1` |
| CONFIG7 | `0x43` | `0x50` reset, не пишется | **Да** | Нужно очистить bit 4; полный stock byte также включает OUT13/14 low-battery функции |

Итоговые stock TX:

```text
CONFIG1=02 -> 0405
CONFIG3=00 -> 0c01
CONFIG5=1a -> 1434
CONFIG7=43 -> 1c87
```

`CONFIG7` write-only, поэтому аппаратного read-modify-write нет: даже для
изменения одного bit 4 необходимо отправить полный байт.

**SPI clock для VRS-цели не менять.** Текущие 4.5 MHz находятся ниже предела
8 MHz и не задают алгоритм внутреннего VRS-фильтра. Смена скорости была бы
отдельным изменением транспорта, а не частью битового parity.

## Функциональные VR-биты

| Регистр / биты | Stock | rusEFI сейчас | Менять? | Почему |
|---|---|---|---|---|
| CONFIG1 `[1]` VRS mode | 1 = full adaptive | 1 = full adaptive | Нет | Совпадает |
| CONFIG1 `[0]` MRD_OT_DIS | 0 | 0 | Нет | Не VR control; совпадает |
| CONFIG3 `[1]` EN_FALLING_FILT | 0 = falling-edge filter off | 0 после reset | Нет функционально; записать для byte parity | Текущий reset уже имеет этот функциональный бит 0 |
| CONFIG3 `[0]` HYS_FB_SEL | 0 = feedback before adaptive filter | 0 после reset | Нет функционально; записать для byte parity | Совпадает по функции |
| CONFIG5 `[5]` VRS_DIAG | 0 = diagnosis disabled | 0 | Нет | Совпадает; в limited mode этот бит вместо diagnosis форсирует 5 µA, но оба image используют full adaptive |
| CONFIG5 `[4:3]` VRS_MODE | `11` = auto hysteresis ON + auto time filter ON | `11` | Нет | **Оба значения `0x1a` и `0xd8` имеют mode 11**; различия между ними не в mode |
| CONFIG5 `[2:0]` VRS_HYST | `010` = код 10 µA | `000` = код 17 µA | **Да** | Требуется stock code 010 |
| CONFIG7 `[4]` CPS/Stepper Unlock / VRS override | 0 | 1 после reset `0x50` | **Да** | В VRS-разделе datasheet: bit4=1 фиксирует filter time около 4 µs ±1.25 µs; stock 0 оставляет адаптивный фильтр |

Про VRS_HYST нельзя писать, что stock или текущий rusEFI получает фиксированный
аналоговый порог при включённом auto hysteresis. Раздел 6.14.1 прямо связывает
выбор VRS_HYST с выключенным auto adaptive hysteresis. В таблице выше 10/17 µA —
именно расшифровка кодов, а не утверждение о фактическом пороге в auto mode.
Слово «floor» из текущего комментария тоже не следует сохранять без оговорок:
«minimum» в note к CONFIG5 относится к limited amplitude adaptive mode.

Других прямых VR control-полей в CONFIG2/4/6/10 datasheet не описывает.
CONFIG6 влияет на WDA/reset косвенно, но не является VR filter/mode регистром и в
минимальный VR patch не входит.

## Reserved и reset semantics

| Регистр / поле | Reset | Stock | rusEFI effective | Менять? | Комментарий |
|---|---:|---:|---:|---|---|
| CONFIG1 `[7:2]` RESERVED | reset byte `0x08`, bit3=1 | Все 0 после записи `0x02` | Все 0 после записи `0x02` | Нет | Текущая запись уже очищает reserved reset bit |
| CONFIG3 `[7:2]` RESERVED | reset byte `0x08`, bit3=1 | Все 0 после записи `0x00` | bit3 остаётся 1, поскольку записи нет | **Да для byte parity** | Datasheet называет поле reserved, функцию единице приписывать нельзя |
| CONFIG5 `[7:6]` RESERVED | `11` в reset byte `0xd8` | `00` | `11`, текущий код пишет `0xd8` | **Да для byte parity** | Datasheet: not used; stock явно пишет нули |

Таким образом:

- CONFIG3 уже совпадает по функциональным битам, но не по всему байту;
- CONFIG5 отличается и функциональным VRS_HYST, и reserved `[7:6]`;
- нет оснований называть reserved-битам скрытые VR-функции или сохранять их только
  потому, что они присутствуют в reset default.

## CONFIG7: полный stock byte против VR-only изменения

Reset CONFIG7=`0x50`, stock=`0x43`. Остальные биты:

| Биты | Назначение | Stock | rusEFI reset | Менять при строгом stock parity? |
|---|---|---:|---:|---|
| `[7]` IGN_DIA_MODE | IGN diagnosis latch | 0 | 0 | Нет различия |
| `[6]` IGN_DIA_SGEN | IGN short-to-ground diagnosis | 1 | 1 | Нет различия |
| `[5]` TD_MASK_X2 | Удвоение Td_mask OUT13..28 | 0 | 0 | Нет различия |
| `[4]` | CPS/Stepper + VRS fixed-filter override | 0 | 1 | **Да** |
| `[3:2]` | OUTC/OUTA high-side low-battery | 00 | 00 | Нет различия |
| `[1]` OUT14_EN_LB | OUT14 low-battery function | 1 | 0 | Да, если копируется весь stock byte |
| `[0]` OUT13_EN_LB | OUT13 low-battery function | 1 | 0 | Да, если копируется весь stock byte |

На m74_9 OUT14 и OUT13 назначены secondary starter relay и fuel pump relay
(`connectors/m74_9.yaml`). Поэтому `0x43` — не «чисто внутренний VR-бит»: он
сознательно копирует ещё и stock low-battery enables.

Есть два разных критерия:

1. **Заявленный strict 1-в-1 stock byte parity:** использовать `CONFIG7=0x43`.
   Это рекомендуемый вариант для данной задачи.
2. **Только VR functional parity с сохранением остальных rusEFI reset defaults:**
   использовать `CONFIG7=0x40` (`0x50 & ~BIT(4)`), TX `0x1c81`. Это очищает bit4,
   но оставляет OUT13/14_EN_LB=0 и потому **не является полным stock byte parity**.

Смешивать эти критерии в комментарии нельзя. Для текущей постановки далее
предполагается вариант `0x43`.

## Минимальный source patch, пока НЕ применённый

Логически достаточно изменить только `L9779::vrs_configure()` в
`firmware/hw_layer/drivers/gpio/l9779.cpp`:

```cpp
static const uint8_t cfg1 = 0x02;
static const uint8_t cfg3 = 0x00;
static const uint8_t cfg5 = 0x1a;
static const uint8_t cfg7 = 0x43;

// После каждого spi_rw сохранить существующее "if (ret) return ret".
spi_rw(MSG_W(0x01, cfg1), NULL);
spi_rw(MSG_W(0x03, cfg3), NULL);
spi_rw(MSG_W(0x05, cfg5), NULL);
spi_rw(MSG_W(0x07, cfg7), NULL);
```

Это схема, а не применённый diff. В реальном коде необходимо сохранить текущий
`int ret`, проверку после каждого вызова и обновить log line.

Ожидаемые кадры после `spi_rw` parity:

```text
0405 0c01 1434 1c87
```

Текущий `0xd8` даёт `0x15b1`; оба кадра имеют odd parity, поэтому parity helper
менять не нужно.

Не требуются:

- RPM ramp или периодические перезаписи;
- изменения CONFIG6, RESPTIME или WDA policy;
- изменения frame macros;
- изменения SPI mode/CS/width;
- отдельный per-start VRS re-arm.

## Init, retry и heal

| Путь | Текущее поведение | После минимального patch | Оценка |
|---|---|---|---|
| Первый boot | `init()` → `chip_reset()` → thread `need_init` → `chip_init()` → `vrs_configure()` | Все четыре stock VR-related bytes записываются | Покрыто существующим путём |
| Ignition OFF→ON | `need_init=true` → SW_RST → `chip_init()` → `vrs_configure()` | Все четыре байта восстанавливаются | Покрыто |
| OUT_DIS + TNL_RST/CRK_RST/OV_RST | `chip_heal_out_dis(true)` → CONFIG6/RESPTIME → `vrs_configure()` | Все четыре байта восстанавливаются | Покрыто; CONFIG3/7 надо включить в комментарии |
| OUT_DIS без config wipe | `chip_heal_out_dis(false)` не вызывает VRS | Не изменяется | Правильно: конфигурация сохранена, повторная запись не нужна |
| Ошибка `spi_rw` внутри VRS | Первый ret возвращается из `vrs_configure`; локального retry нет | Сохраняется то же поведение | Возможна частично применённая последовательность |

Важное ограничение текущего error path: thread очищает `need_init` перед
`chip_reset()/chip_init()` и не проверяет результат `chip_init()` по
`l9779.cpp:1524..1539`. Следовательно, возврат ошибки из новой записи сам по себе
не гарантирует повтор. Это уже верно для текущих CONFIG1/5; добавление CONFIG3/7
увеличивает число точек частичного применения.

Для минимального stock bit-parity patch не нужно изобретать periodic VRS rewrites
или новый reset loop. Отдельная bounded retry/requeue политика была бы самостоятельным
reliability-изменением, а не частью значений битов. В stock анализе автоматического
VR reinit после writer error не найдено; существующий rusEFI reset-event heal при
этом следует сохранить.

## SPI clock и transport

| Параметр | Stock | rusEFI сейчас | Менять для VRS? | Почему |
|---|---|---|---|---|
| Frame | 16 bit | 16 bit | Нет | Совпадает |
| Bit order | MSB first | MSB first | Нет | Совпадает |
| Mode | 3, CPOL=CPHA=1 | 3 | Нет | Совпадает |
| CS | PE12 | PE12 | Нет | Совпадает |
| Parity | Odd, bit0 | Odd, bit0 | Нет | Алгоритмы совпадают |
| Запрошенная частота | 500000 Hz literal по `0x08001fe0` | Нет software request; статический BR | Не применимо | Stock request не равен фактическому SCK |
| Input clock | PCLK2=15 MHz в recovered normal RCC mode | APB2=144 MHz | Нет | Разные MCU clock domains |
| BR | 4 = `/32` | 4 = `/32` | Нет | Одинаковый divider, но разный input |
| Фактический SCK | 468.75 kHz | 4.5 MHz | **Нет** | Оба ниже datasheet 8 MHz; VRS algorithm не тактируется этим SCK |

Ранее выполненный synthetic selector case с PCLK2=18 MHz давал 562.5 kHz, но
последующее исполнение RCC init установило нормальный PCLK2=15 MHz; см.
`docs/.m749_stock_vrs/timers/clock_domains.md`. При APB2=144 MHz точное stock
468.75 kHz недостижимо power-of-two divider: требуется нецелый divisor 307.2.
BR7=`/256` дал бы 562.5 kHz, а не точный stock SCK. Изменение транспорта не входит
в минимальный VRS patch и потребовало бы пересмотра WDA timing:

- длительность 16-bit frame вырастает примерно с 3.56 до 28.44 µs;
- WDA burst из семи кадров вырастает примерно с 25 до 199 µs без учёта CS delays;
- `WDA_BURST_LEAD_US=80` и связанные комментарии рассчитаны на текущий порядок
  длительности burst и используются в `wdArmIsr()/wdArmThread()`;
- ISR/transport timing изменится без какой-либо необходимости для VRS control bits.

Поэтому `board_configuration.cpp:379..410` в минимальном плане не меняется.
Комментарий про div32/4.5 MHz и превышение 8 MHz при div16 корректен.

## Необходимые исправления комментариев при будущем применении

1. **`l9779.cpp:125..142`, CONFIG6.** Удалить утверждения о stock ramp
   `0x07→0x05→0x06` и «stock steady-state 0x06»: старая таблица была GPIO map,
   а выполненный stock setup дал CONFIG6=`0x0a`. Значение `L9779_CONFIG6_PWR`
   в VR patch не менять; обосновывать его как
   rusEFI power/WDA policy, не как доказанный stock VR choice.
2. **`l9779.cpp:508..511`, состояние VRS.** Перечислить CONFIG1/3/5/7 и общий
   `vrs_configure()` для init/reset heal; не ограничивать комментарий REG1/REG5.
3. **`l9779.cpp:2510..2533`, основной блок VRS.** Переписать полностью:
   - убрать «not the stock config script»;
   - удалить выдуманный stock ramp и stepped VRS_HYST;
   - указать stock bytes `02/00/1a/43`;
   - указать CONFIG3 feedback before filter и falling filter off;
   - указать VRS_MODE=11 у stock и rusEFI, без ложного различия;
   - описать VRS_HYST как stock code 010, не фиксированный «10 µA floor»;
   - описать CONFIG7 bit4 и fixed-4 µs override;
   - отметить намеренную очистку reserved CONFIG3/CONFIG5 для byte parity.
4. **`l9779.cpp:2536..2546`, constants/log.** Убрать `17uA floor`; лог должен
   содержать все четыре регистра, например `REG1=02 REG3=00 REG5=1a REG7=43`.
5. **`l9779.cpp:2597..2599`, chip_init.** Заменить общий шумовой комментарий на
   применение выбранной stock VR configuration до запуска.
6. **`l9779.cpp:2649..2692`, heal.** Включить REG3/REG7 в список reset-wiped
   write-only регистров; не утверждать, что восстанавливаются только REG1/REG5.
7. **`l9779.cpp:1614..1617`, thread.** После очистки CONFIG7 bit4 утверждение об
   адаптивном `Tn/32` становится согласованным с datasheet; можно оставить, но без
   ссылок на старый ramp.
8. **`board_configuration.cpp:396..404`.** При сохранении BR4 изменений не
   требуется. Если когда-либо отдельно выбрать BR7, одновременно обновить расчёт
   частоты и WDA burst-lead комментарии/константы, а не только комментарий BR.

## Итоговый объём будущего изменения

Для strict stock control parity: один production source file,
`l9779.cpp`, одна общая функция `vrs_configure()`, четыре записи
`02/00/1a/43`, обновлённые комментарии. `board_configuration.cpp`, parity,
runtime ramp, CONFIG6/WDA и SPI clock остаются без изменений.
