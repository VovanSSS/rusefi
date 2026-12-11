# I865LB52 / L9779: полный разбор VR-related SPI записей

## Область и метод

Образ: `Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin`, размер
`0x3f0000`, SHA-256
`ac052cd5cacf0385b4c2de794f6b1ad476e3f9f1badab5b8c54619854e428b39`.
База `0x08000000`, Cortex-M4 Thumb-2 LE.

Использованы Ghidra 12.2 (transient PyGhidra project), независимый пословный
Thumb BL scanner по всем `0x3f0000` байтам, Capstone и Unicorn 2.1.4 с
синтетическими RAM/MMIO. Общие документы не изменялись.

## Главные результаты

1. Подтверждены стартовые записи `CONFIG1=0x02 -> TX 0x0405`,
   `CONFIG3=0x00 -> TX 0x0c01`, `CONFIG5=0x1a -> TX 0x1434`.
2. Не найдено RPM-dependent или иного runtime-перезаписывания этих трёх
   регистров. Это сильный, но ограниченный отрицательный результат по всем
   найденным xref, shadow writer и module dispatch, а не формальное доказательство
   отсутствия произвольных вычисляемых записей.
3. Старый «stock ramp» `REG5=0x0c -> 0x0d -> 0x0e -> 0x0f` неверен.
   Байты `05 0c / 05 0d / 05 0e / 05 0f` по `0x0804ef94` — четыре пары
   `(GPIO port=5, pin=12/13/14/15)`. Это GPIOE12..15, а не `(register 5, value)`.
4. Runtime output API не может изменить VR `CONFIG1/3/5` через найденные пути.
   Unicorn выполнил каналы `1..26,30` при value 0 и 1: 54 случая, ноль изменений
   VR shadow. Global outputs 89..92 завершились GPIOE12..15, а не SPI.
5. Ошибка SPI не вызывает переинициализацию VR. В synthetic error-case
   увеличился только счётчик `0x2001202a`; dirty-бит был уже снят, значение
   shadow сохранилось, вызова setup/retry не было.
6. Отдельная коррекция старого clock claim: literal запроса равен 500000, не
   1000000. При синтетическом PCLK2=18 MHz stock selector записывает BR=4,
   то есть `/32`, 562.5 kHz, а не BR=3.

## Frame format и parity

Shadow table: `0x20011fb8`, 16-bit entries. Dirty flags: `0x20011f60`.

`0x08001468` выполняет:

```c
raw = shadow[index];
subaddr = (raw >> 1) & 0x1f;
payload = (raw >> 7) & 0xff;
frame_without_parity = (subaddr << 10) | (payload << 1);
frame = frame_without_parity |
        (((popcount(frame_without_parity & 0xfffe) & 1) ^ 1) << 0);
```

`0x08001420` перебирает исходные биты 15..1 и устанавливает/сбрасывает бит 0
shadow так, чтобы полный 16-bit кадр имел odd parity. Бит 0 входа в подсчёт не
входит. `0x080014e6` — обратная распаковка RX во временное слово; единственный
caller `0x0800276a` находится в RX path `0x08002758`.

Unicorn:

- parity: все 65536 входных 16-bit значений, 0 mismatch;
- packing: 34 index × 256 payload = 8704 случая, 0 mismatch;
- контрольные кадры: `0405`, `0c01`, `1434`.

## Setup и инициализация

Module table `IC_EMS` начинается по `0x0804ecd8`:

```text
+0x00  0x08001f5d  setup
+0x04  0x08001949
+0x08  0x080019a5
+0x0c  0x080019bd
+0x10  0x08001ffd  read output state
+0x14  0x080019d1  write output
+0x18  0x080020b5
+0x1c  0x0800279d
```

Единственная ссылка на setup — pointer `0x0804ecd8`. Generic module setup
`0x08003440` вызывается только из boot function по `0x080afd8e`; сам setup
вызывает `0x08001a9c` только из `0x08001fa0`.

Путь:

```text
boot 0x080afd3c
  -> 0x08003440 (module setup loop)
     -> [0x0804ecd8] = 0x08001f5d
        -> SPI callback = 0x08002c15
        -> SPI configure(0,3,3,1,16,2)
        -> clock request = *(uint32_t *)0x08001fe0 = 500000
        -> 0x08001a9c: построение shadow + dirty flags
```

`0x08001f5c` одноразовый: при `0x20012021 != 0` возвращает 1 и не вызывает
`0x08001a9c`. Первый вызов устанавливает `0x20012021=1`, `0x200007ec=2`,
`0x200007eb=1`, `0x20012023=0`, `0x200007ee=17`, `0x200007ef=11`.

После выполнения реального setup в Unicorn:

| Shadow index | Subaddress | Payload | TX |
|---:|---:|---:|---:|
| 0 | 1 (`CONFIG1`) | `02` | `0405` |
| 2 | 3 (`CONFIG3`) | `00` | `0c01` |
| 4 | 5 (`CONFIG5`) | `1a` | `1434` |

Остальные начальные non-RX кадры, для контроля графа:

```text
0800 1044 1815 1c87 21f1 241f 2807 2c00 3001 3405 4407
```

Entry 13/subaddress 14 изначально не dirty. Entries 16..33 формируют кадры
семейства `0x4000..0x4021` (subaddress 16), а не перезапись VR CONFIG1/3/5.

Synthetic initial flush завершил VR-часть за 8 вызовов; каждый из трёх VR
кадров встретился один раз. Ещё 100 вызовов при неизменном состоянии дали 100
кадров, из них VR=0. Порядок в этом прогоне — результат synthetic scheduling,
а не утверждение о точном порядке на ECU.

## Runtime TX paths и условия

### Обычный dirty/periodic path

```text
0x080384d4 или 0x080a860e
  -> 0x08002c34
     -> 0x080028fc
        -> 0x08001468 (packing)
        -> 0x080124f0 (SPI channel 0 queue)
```

Гейты `0x080028fc`:

- initialized `0x20012021 == 1`;
- busy `0x20012022 == 0`;
- `param_1 == 0`, `param_2 <= 1`;
- state `0x200007ec != 0 && != 4`;
- mode `0x200007eb`: 0 = один dirty config плюс periodic item, 1 = batch до
  пяти dirty items; другие значения не отправляют кадры.

Writer очищает dirty flag до/при отправке. При ненулевом результате
`0x080124f0` увеличивается `0x2001202a`; вызовов setup или VR rewrite нет.
Synthetic fault: result=1, один writer call, errors 0->1, dirty0=0,
`CONFIG1` остался `0x02`.

### Семикадровая diagnostic transaction

```text
0x08038526
  -> 0x08002cdc
     -> 4 × pack shadow index 13/subaddress 14
     -> pack indices 30,31,32
     -> 0x080124f0(channel 0, 7 frames)
```

Synthetic batch при нулевом diagnostic RAM:

```text
39fe 381e 39e0 3800 401d 401e 4021
```

Payloads CONFIG1/3/5 после вызова остались `02/00/1a`. Эта транзакция не
записывает VR shadow.

### RX path

```text
SPI callback 0x08002c14
  -> 0x08002b00
     -> 0x08002758
        -> 0x080014e6 (RX unpack во временное слово)
        -> 0x0800219c (diagnostic RAM)
```

Найденные записи относятся к diagnostic RAM `0x20011f58`/related state, а не к
`0x20011fb8` CONFIG1/3/5.

## Полный xref audit

Все прямые Thumb BL найдены независимым битовым сканом всего образа и
сверены с Capstone/Ghidra.

### `0x080124f0` — generic low-level SPI writer

Полный список:

- `0x08002a1c` — `0x080028fc`, mode 0, L9779 channel 0;
- `0x08002a50` — `0x080028fc`, mode 1, L9779 channel 0;
- `0x08002d8e` — `0x08002cdc`, L9779 channel 0;
- `0x080032c8` — другой generic device path; table `0x0804eeec` задаёт SPI
  channel 1, не L9779 channel 0;
- `0x080125a6` — `0x0801258c`, служебный нулевой generic SPI frame.

Pointer `0x080124f1` в образе отсутствует.

### `0x08001468` — packing

```text
0x0800296a 0x080029bc 0x080029e8
0x08002d5a 0x08002d6a 0x08002d74 0x08002d7c
```

### `0x080016c0` — generic shadow mask writer

```text
0x08001750 0x080017ae 0x08001806 0x08001818 0x08001824
0x08001836 0x08001846 0x08001892 0x080018d6 0x080018f2
```

Все находятся в `0x080016fc`. Прямых callers у `0x080016fc`, кроме
`0x08001a26` внутри public `0x080019d0`, нет. Internal SPI-capable mappings
ведут к shadow indices 7..10; специальный channel 30 пишет index 5. Ни один
не адресует VR indices 0/2/4.

### Другие ключевые xref

- `0x08001420`: только `0x0800148a`.
- `0x080014e6`: только `0x0800276a`.
- `0x080019d0`: direct `0x08001efc`; pointer `0x0804ecec`.
- `0x08001a9c`: только `0x08001fa0`.
- `0x08001f5c`: direct BL нет; pointer только `0x0804ecd8`.
- `0x080028fc`: только `0x08002c42`.
- `0x08002c34`: `0x080384d4`, `0x080a860e`.
- `0x08002cdc`: только `0x08038526`.
- `0x08003440`: только `0x080afd8e`.

Base literal `0x20011fb8` загружается только в:

```text
0x08001442 0x08001452 0x0800146e 0x080016c8 0x080016e0
0x08001dfe 0x08001e1a 0x08001e64 0x08001f08 0x08002d48
```

Это parity/packing, generic mask writer, setup и diagnostic index 13. Другого
писателя VR shadow по этим xref нет.

## Почему «stock ramp» ложный

ROM bytes:

```text
0x0804ef8c: 80 40 02 01 10 04 20 08
0x0804ef94: 05 0c 05 0d 05 0e 05 0f
0x0804ef9c: 04 0b 04 0a 04 09 04 08 06 07 06 05 06 06
```

`0x0804ef94` используется только literal-load по `0x0800176c` внутри
`0x080016fc` для channels 19..22. Первый байт сравнивается с `0xff`; здесь он
равен 5, поэтому выбирается external GPIO branch:

```c
gpio_write(5, 12, value); // channel 19
gpio_write(5, 13, value); // channel 20
gpio_write(5, 14, value); // channel 21
gpio_write(5, 15, value); // channel 22
```

Global mapping table подтверждает тот же маршрут:

```text
global 89..92 @ 0x0804ec57..0x0804ec62
  -> module 3 (IC_EMS), instance 0, channels 19..22
  -> module table 0x0804ecd8, write method 0x080019d0
  -> 0x080016fc
  -> 0x08010680(GPIOE pin, value)
```

Unicorn global outputs 89..92 при value=1 вернул ровно:

```text
(5,12,1), (5,13,1), (5,14,1), (5,15,1)
```

CONFIG5 остался `0x1a` во всех четырёх случаях. Следовательно, старые RPM
150/300/600 и последовательность `0x0c..0x0f` не описывают этот stock binary.

## Clock selector: отдельная подтверждённая поправка

`0x08001f8e` вызывает `0x08012638(0, *(uint32_t *)0x08001fe0)`, затем
`0x080122e0`. Literal равен `0x0007a120 = 500000`.

Для PCLK2=18 MHz алгоритм сравнивает соседние `PCLK2 >> (n+1)` и выбирает BR=4.
Unicorn выполнил реальный `0x080122e0` с clock function stub=18000000:

```text
requested=500000
SPI1 CR1=0x00000020
BR=(CR1>>3)&7=4
SCK=18000000/32=562500
```

Это synthetic check алгоритма; другое фактическое PCLK2 дало бы другой результат,
но при ранее заявленных 18 MHz старые «1 MHz request / BR=3 / 1.125 MHz»
не соответствуют коду. Последующее исполнение фактического RCC init в
`../timers/clock_domains.md` установило нормальный PCLK2=15 MHz и stock
SCK=468750 Hz при том же BR=4.

## Границы результата

- Не выполнялся полный автоанализ всех 4 MiB в Ghidra; декомпилировались
  адресованные функции, а полный бинарь дополнительно покрыт raw BL/pointer
  scan. Literal-load scan кода сделан для primary app `0x08000000..0x0803ffff`.
- Полный raw scan исключает неучтённые прямые BL и сохранённые exact pointers к
  перечисленным функциям. Он не является доказательством против произвольно
  вычисляемого указателя или записи через повреждённый/алиасированный pointer.
- Все найденные module-dispatch и output-mux маршруты проверены отдельно;
  synthetic output exhaustive покрывает допустимые каналы `1..26,30`, оба value.
- Unicorn использует zero/synthetic RAM и ограниченные MMIO stubs. Он подтверждает
  цифровые значения, ветки и отсутствие вызовов в прогнанных состояниях, но не
  аналоговый VR, реальную периферию, scheduling или внутренний reset L9779.
- Вывод «нет runtime VR rewrite» относится ко всем найденным xref и выполненным
  state/output/error paths. Это bounded negative, не математическое доказательство
  для произвольного состояния всей прошивки.

## Воспроизведение

С Python-окружением, содержащим Unicorn 2.1.4, Capstone 5.0.9 и PyGhidra
(для соответствующего Ghidra-скрипта):

```bash
python3 docs/.m749_stock_vrs/spi/unicorn_spi.py
python3 docs/.m749_stock_vrs/spi/scan_xrefs.py
python3 docs/.m749_stock_vrs/spi/ghidra_spi.py
```

Логи `unicorn_spi.log`, `xrefs.log`, `ghidra_spi.log` сохранены локально и
исключены из git вместе с isolated `.venv`.
