# Stock I865LB52 против rusEFI: полный initial L9779 setup

## Область

Это сравнение **всех stock initial L9779 config/control записей и команд**, а не
только VR. Оно нужно, чтобы не смешивать:

- VRS parity: CONFIG1/3/5 и VR-related CONFIG7 bit4;
- полный chip parity: также CONFIG2/4/6/9/10, output controls и команды;
- самостоятельные power/output/WDA/safety решения rusEFI.

Production не изменён. Использованы stock Ghidra/Unicorn setup shadow, текущий
`l9779.cpp`, `board_configuration.cpp` и ST L9779WD-SPI DocID027721 Rev 2.

Stock setup entry: `0x08001f5c`; shadow construction: `0x08001a9c`; packing:
`0x08001468`; odd parity: `0x08001420`; shadow array: `0x20011fb8`; dirty flags:
`0x20011f60`. Shadow indices 16..33 формируют read requests и здесь не считаются
записями конфигурации.

## Полный stock initial inventory против текущего rusEFI

`Reset` относится к datasheet. Для CONFIG8/9/10 datasheet указывает `Reset: -`;
такие поля нельзя заполнять предполагаемым значением. `Нет записи` означает, что
соответствующий `MSG_W`/командный вызов в текущем rusEFI не найден.

| Addr | Регистр / команда | Stock data / TX | Stock source | Текущий rusEFI effective/reset/write | Класс различия |
|---:|---|---|---|---|---|
| `0x01` | CONFIG1 | `02` / `0405` | `0x08001e64..6e` | Пишется `02`, reset `08`; `l9779.cpp:2534..2540` | Совпадает; **VRS** |
| `0x02` | CONFIG2 | `00` / `0800` | `0x08001e70..76` | Нет записи, reset `08` | Charge-pump/IGN/reserved, не VRS |
| `0x03` | CONFIG3 | `00` / `0c01` | `0x08001e78..7e` | Нет записи, reset `08` | Функциональные VR-биты совпадают; reserved bit3 отличается; **VRS byte parity** |
| `0x04` | CONFIG4 | `22` / `1044` | `0x08001e80..88` | Нет записи, reset `02` | PWL timeout/ISO; не VRS |
| `0x05` | CONFIG5 | `1a` / `1434` | `0x08001e8a..92` | Пишется `d8`, TX `15b1`, reset `d8`; `l9779.cpp:2534..2544` | VRS_HYST и reserved; **VRS** |
| `0x06` | CONFIG6 | `0a` / `1815` | `0x08001e94..9c` | Пишется `06`, TX `180d`, reset `22`; `l9779.cpp:125..149,2573,2676` | Power/WDA/VDD5_UV safety policy; **не VRS** |
| `0x07` | CONFIG7 | `43` / `1c87` | `0x08001e9e..a6` | Нет записи, reset `50` | bit4 относится к VRS и CPS; bits1:0 — OUT14/13 LB; смешанный регистр |
| `0x08` | CONTR_REG1 | `f8` / `21f1` | `0x08001f08..14` | При zero initial `o_state`: `f8`, затем dynamic; `l9779.cpp:1036..1042` | Output enables, не VRS |
| `0x09` | CONTR_REG2 | `0f` / `241f` | `0x08001f16..1e` | При zero initial `o_state`: `0f`, затем dynamic; `l9779.cpp:1043..1050` | IGN/OUT enables, не VRS |
| `0x0a` | CONTR_REG3 | `03` / `2807` | `0x08001f20..28` | При zero initial `o_state`: `03`, затем dynamic; `l9779.cpp:1051..1059` | Output enables/CPS-dependent bits, не VRS |
| `0x0b` | CONTR_REG4 | `00` / `2c00` | `0x08001f2a..30` | При zero initial `o_state`: `00`, затем dynamic; `l9779.cpp:1060..1066` | Output enables, не VRS |
| `0x0c` | CLOCK_UNLOCK_SW_RST | `00` / `3001` = UNLOCK, без SW_RESET | `0x08001eca..d2` | `chip_init()` пишет `00`; `l9779.cpp:2557..2560` | Совпадает как unlock; reset policy ниже |
| `0x0d` | START_REACT | `02` / `3405` = START | `0x08001ec0..c6` | Пишется `02`; `l9779.cpp:2562..2567`; heal `2668` | Совпадает; OUT_DIS/power stages, не VR filter |
| `0x0e` | WD_ANSW / CONFIG8 | **Нет initial write**; shadow payload 00 не dirty | Setup shadow index13; diagnostic writer `0x08002cdc` | Нет init write; runtime response bytes `l9779.cpp:2075..2078` | WDA runtime, не VRS |
| `0x11` | CONFIG9 / SPI RESPTIME | `03` / `4407` | `0x08001ea8..b0` | Пишется `0a` / `4415`; `l9779.cpp:82,123,2577..2587,2684` | WDA response window; **не VRS** |
| `0x12` | CONFIG10 / CPS | `00` / `4801` | `0x08001eb6..bc` | Нет записи; datasheet reset `-` | CPS/parallel/half-bridge configuration; **не VRS** |

Итого stock initial setup содержит 15 записей, включая команды UNLOCK и START,
но исключая CONFIG8/WD_ANSW. Все перечисленные stock TX имеют odd parity.

## CONFIG1/2/3/4/5/7: точные различия

### CONFIG1=`02`: уже совпадает

Reset=`08`. Stock и rusEFI пишут `02`: full adaptive VRS, MRD_OT_DIS=0 и
reserved-биты очищены. Дополнительное действие не требуется.

### CONFIG2=`00`: не VRS

Reset=`08`, rusEFI записи нет. Функциональные биты совпадают нулями:

- bit1 Charge pump OFF=0: charge pump ON;
- bit0 LS_IGN_OFF=0: normal IGN low-side behavior.

Различие только в reserved reset bit3. Для полного chip byte parity потребовалась
бы запись `00`, но это не входит в VRS parity.

### CONFIG3=`00`: функциональный VR parity уже есть, byte parity нет

Reset=`08`, rusEFI записи нет:

- bit1 EN_FALLING_FILT=0: falling-edge filter disabled — совпадает;
- bit0 HYS_FB_SEL=0: feedback before adaptive filter — совпадает;
- reserved bit3 остаётся 1 у rusEFI и явно очищается stock записью `00`.

Для функционального VRS поведения новой команды не требуется; для точного stock
byte она требуется.

### CONFIG4=`22`: power-latch/ISO решение

Reset=`02`, rusEFI записи нет. Stock `0x22` против текущего effective `0x02`:

- `PWL_TIMEOUT_CONF[7:5]=001`: 4.7 minutes ±5%, вместо reset `000` = disabled;
- OFF_LCDR=0 в обоих;
- reserved `[3:2]=0` в обоих;
- ISO_SRC=1 в обоих: ISO9141 slew-rate limitation active;
- LOCK=0 в обоих.

Это не VR control. В частности, нельзя включать `0x22` в VRS patch только из-за
соседства в setup.

### CONFIG5: stock `1a`, rusEFI `d8`

- `VRS_MODE[4:3]=11` у обоих: auto hysteresis ON и auto time filter ON;
- VRS_DIAG bit5=0 у обоих;
- stock VRS_HYST=`010`, код 10 µA; rusEFI `000`, код 17 µA;
- stock reserved `[7:6]=00`; rusEFI оставляет reset `11`.

Это VRS parity. Коды 10/17 µA не следует называть доказанным фиксированным
аналоговым порогом при включённом auto hysteresis.

### CONFIG7: stock `43`, rusEFI reset `50`

- bit4: stock 0, rusEFI 1. Register table называет его CPS/Stepper Unlock;
  VRS note к Table 44 дополнительно указывает: bit4=1 фиксирует VRS filter time
  около 4 µs ±1.25 µs. Поэтому это **VRS-related** различие.
- bit1 OUT14_EN_LB: stock 1, rusEFI reset 0;
- bit0 OUT13_EN_LB: stock 1, rusEFI reset 0;
- bits7/6/5/3:2 совпадают.

Таким образом полный stock byte `43` одновременно затрагивает VR filter override,
CPS/Stepper mode и low-battery functions OUT14/13. Это не доказывает, что все эти
функции нужны для VRS. CONFIG7 write-only, поэтому записывается полный байт;
аппаратного RMW нет.

## CONFIG6=`0a` против rusEFI `06`: никакой автоматической замены

Datasheet reset CONFIG6=`0x22`. Stock пишет `0x0a`; rusEFI
`L9779_CONFIG6_PWR=0x06` и применяет его в `chip_init()` и config-wipe heal.

| Бит | Назначение | Stock `0a` | rusEFI `06` | Вывод |
|---:|---|---:|---:|---|
| 7 | CAN_ERR_EN | 0 | 0 | Совпадает |
| 6 | NL_RST | 0 | 0 | Совпадает |
| 5 | PWL_EN_N / SEO_EN_N | 0 = power latch enabled | 0 = enabled | Совпадает |
| 4 | PSOFF | 0 | 0 во время init | Совпадает в active init; rusEFI key-off использует отдельное `0x16` |
| 3 | VDD5_UV RST mask | **1 = RST masked** | **0 = VDD5_UV может генерировать RST** | Разная fault/reset policy |
| 2 | VDD5_UV WDA mask | **0 = WDA response не masked** | **1 = WDA response masked** | Разная safety-driver/WDA policy |
| 1 | WDA time base | **1 = 64 kHz** | **1 = 64 kHz** | Совпадает; старый stock 39 kHz claim неверен |
| 0 | PWL/SEO timeout priority | 0 | 0 | Совпадает |

Это не косметическое различие и не VR-бит:

- stock выбирает маскирование VDD5_UV RST, но оставляет WDA path активным;
- rusEFI выбирает возможный reset/config wipe от VDD5_UV и маскирует непосредственный
  WDA response;
- замена `06→0a` меняет одновременно обе стороны fault response. Её нельзя
  обосновать как «более stock» или «более безопасно» без отдельного системного
  анализа WDA, safety drivers, reset/wipe и последующего heal.

Для VRS parity CONFIG6 менять не требуется. Текущие комментарии
`l9779.cpp:125..142`, называющие bit2=1 «stock's choice» и описывающие stock ramp
`07→05→06`, противоречат фактическому stock byte `0a`; это комментарий, а не
доказательство для смены production value.

Отдельно `chip_power_off()` пишет `L9779_CONFIG6_PSOFF=0x16` по
`l9779.cpp:2634..2646`. Это ignition/power-state решение и не входит в сравнение
active initial stock byte.

## CONTR1..4: почему initial rusEFI совпадает со stock

Текущий mapping находится в `l9779.cpp:1019..1074`:

- `OUT_DIRECT_DRIVE_MASK=0x7ff` (`:259..260`) = IGN1..4 + OUT1..7;
- `chip_init_data()` (`:2470..2495`) отмечает все 11 configured direct GPIO и
  устанавливает соответствующие `o_oe_mask` bits;
- все 11 портов назначены в `board_configuration.cpp:411..430`;
- `update_output()` удерживает direct SPI enable bits через `o_oe_mask`, а остальные
  bits берёт из `o_state`;
- после `chip_init()` thread вызывает `update_output()` на `:1536..1539`.

При zero-initialized `o_state` это даёт:

```text
CONTR1 = OUT1..5 enabled                                      = f8
CONTR2 = IGN1..4 enabled                                      = 0f
CONTR3 = OUT6..7 enabled                                      = 03
CONTR4 = no enabled outputs                                   = 00
```

Это точно stock `f8/0f/03/00`. После инициализации non-direct outputs меняются
вместе с `o_state`; поэтому эти байты нельзя рассматривать как постоянный полный
chip parity. Сами direct outputs физически управляются parallel pins, а их SPI
enable остаётся установленным.

## UNLOCK, SW_RESET, START и CONFIG8

- Stock initial `0x0c:00` — UNLOCK, SW_RESET=0.
- rusEFI `chip_init()` также отправляет `0x0c:00` по `:2557..2560`.
- Дополнительно rusEFI `chip_reset()` отправляет `0x0c:02` = SW_RESET по
  `:1121..1137`, из `init()` (`:2721..2725`) и key-on `need_init` path
  (`:1524..1539`). TX=`3004`.
- В исследованном stock initial IC_EMS setup отдельного SW_RESET кадра нет.
  Это различие reset policy, не VR control value.
- START `0x0d:02` совпадает и очищает OUT_DIS. Это необходимо для control writes,
  но не выбирает VR mode/filter.
- CONFIG8/WD_ANSW `0x0e` не входит в stock initial writes и не пишется rusEFI во
  время `chip_init()`. Оба используют его позже для четырёх WDA response bytes;
  это runtime WDA protocol, а не статическая конфигурация VRS.

## CONFIG9 / RESPTIME: `03` против `0a`

Stock пишет `0x11:03`; rusEFI пишет `0x11:0a` в `chip_init()` и config-wipe heal.
Upper command bits INIT_WDR/CAN_TDI равны нулю в обоих значениях; различие находится
в RESPTIME. Оно меняет WDA response window и связано с таймером/feed policy rusEFI.

Это не VRS filter setting. Не входит в VRS parity. Datasheet reset для CONFIG9
не specified (`-`), поэтому reset value не используется здесь как доказательство.

## CONFIG10 / CPS: stock `00`, rusEFI не пишет

Stock `0x12:00`:

- bits `[7:1]=0`: нет parallel-driver конфигурации из Tables 37/38;
- CPS_CONF bit0=0: OUTA..D как half bridges/single drivers;
- CPS mode требует предварительного CONFIG7 bit4=0.

Текущий rusEFI `MSG_W(0x12,...)` не содержит. Datasheet указывает reset `-`, поэтому
effective reset byte из документа не восстанавливается. Это отдельная CPS/output
конфигурация, не VRS parity. Она дополнительно показывает, почему очистка
CONFIG7 bit4 имеет значение за пределами VR.

## Итоговое разделение

### Входит в VRS parity

- CONFIG1=`02` — уже совпадает;
- CONFIG3=`00` — нужен только для полного byte parity, functional bits уже 00;
- CONFIG5=`1a` — отличается VRS_HYST и reserved;
- CONFIG7 bit4=0 — VR-related, но полный байт затрагивает CPS и OUT13/14 LB.

### Не входит в VRS parity; это полный chip parity или отдельная политика

- CONFIG2=`00`: charge pump/IGN/reserved;
- CONFIG4=`22`: PWL timeout/ISO;
- CONFIG6=`0a`: VDD5_UV reset/WDA safety policy;
- CONTR1..4: runtime output enables;
- UNLOCK/SW_RESET/START: reset и output-enable sequencing;
- CONFIG8/WD_ANSW: runtime WDA response;
- CONFIG9 RESPTIME=`03`: WDA timing;
- CONFIG10=`00`: CPS/parallel/half-bridge outputs.

Следовательно, **VRS parity не равен полному chip parity**. В частности, полный
stock setup нельзя скопировать одним блоком без изменения power, safety, WDA,
ignition и output behavior за пределами VRS.
