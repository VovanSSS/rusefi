# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

rusEFI is an open-source engine control unit firmware for STM32 microcontrollers.

## Session reporting & knowledge capture

After each completed unit of work (a landed feature, a fixed bug, or a finished investigation), and at minimum once per working session:

1. **Prepare the commit message locally in `docs/report.md`.** It is only used as a local source of the commit message. Keep concise notes on what changed, key decisions and why, and validation performed; revise the draft as the work develops. No append-only or dated history is required. Do not stage, commit, or push the report as a log. Keep durable findings and open follow-ups in the relevant project documentation or guidance.
2. **Fold durable, non-obvious knowledge into this CLAUDE.md**: build/tooling quirks, hardware protocols, architecture invariants, recurring debugging root-causes. Skip anything derivable from the code or git history — CLAUDE.md records what the code cannot say.
3. **Update user-facing wiki docs when users need new or corrected guidance**: the rusEFI wiki source may be checked out as a sibling repo at `../rusefi_documentation`. Update the matching page when a change affects how users configure, use, or troubleshoot the product, or makes existing instructions inaccurate. Skip obvious expected behavior and routine fixes that restore it, such as expressions displaying their resolved values. Keep minor implementation details and validation in tests and commit notes; a user-visible code change does not automatically need a documentation addition. Same source-control rules apply there: git add is allowed; never commit or push, leave those actions for the human.

### Current-state documentation

Describe current behavior, configuration, constraints and usage in present tense
in ordinary documentation, including wiki pages, `docs/AI/` and durable guidance.
Do not include commit hashes, revision footers, local checkout folder names,
machine-specific paths, import/review chronology or narratives about earlier
implementations. Git records history. Use repository-relative source paths,
symbols, settings and test names when they help explain the current behavior.
Keep historical analysis in explicitly requested historical reports, not in
current-state documentation.

## Build Commands

Default to building with 12 threads unless otherwise specified (-j12 etc).

### Building Firmware

Each board+chip combination has its own compile script in `firmware/config/boards/<board>/`:

```bash
# Example: Build for Proteus F7
cd firmware/config/boards/proteus
./compile_proteus_f7.sh
```

Outputs are placed in `firmware/deliver/`:
- `rusefi.bin` - Complete image (bootloader + firmware) for blank ECUs
- `rusefi_update.srec` - Update image for bootloader flashing


### Building the Java console (rusEFI tuner)

The tuner UI is the Gradle `:ui` subproject (source under `java_console/`); the
primary `build.gradle`/`settings.gradle` are at the repo root. Rebuild the console
JAR with:

```bash
./gradlew :ui:shadowJar
```

Output: `console/rusefi_console.jar` (Main-Class `com.rusefi.Launcher`).

The console does **not** embed the `.ini` in the JAR. `IniFileReader.INI_FILE_PATH`
defaults to `".."` and `RealIniFileProvider` then falls back to `.` (the JVM working
directory), so it looks for `rusefi*.ini` in the parent dir and the current dir. When
you run `java -jar console/rusefi_console.jar` from the repo root, copy the generated
`.ini` to the repo root so it is found automatically (otherwise the console prompts
for the `.ini`, and the dev-branch signature is not on the download server):

```bash
cp firmware/tunerstudio/generated/rusefi_m74_9.ini ./rusefi_m74_9.ini
```

(Alternative: run with `-Dini_file_path=firmware/tunerstudio/generated` instead of
copying.)

The console does **not** embed the `.ini` in the JAR — at runtime it locates a
`rusefi*.ini` on disk (or fetches it by signature), and a connected ECU serves its
own `.ini` from the mass-storage RAM disk. So after a `rusefi_config.txt` /
`tunerstudio.template.ini` edit, keep three artifacts in sync:

1. **Java field registry** — `bash gen_config_board.sh <board_dir> <short_name>`
   (from `firmware/`) regenerates
   `java_console/models/src/main/java/com/rusefi/config/generated/VariableRegistryValues.java`;
   `:ui:shadowJar` then compiles it. Rebuild the console whenever this changes.
2. **Board `.ini`** — the same `gen_config_board.sh` writes
   `firmware/tunerstudio/generated/rusefi_<board>.ini`.
3. **ECU-side `.ini` (RAM disk)** — `gen_image_board.sh` (or a firmware rebuild after
   `rm -f firmware/.ramdisk-sentinel`) 7z-compresses the `.ini` into
   `firmware/hw_layer/mass_storage/ramdisk_image*.h`; the flashed ECU serves that to
   the console, so without the firmware rebuild the console still won't see new fields.


### Building the m74_9 firmware (DEFAULT = OEM three-stage image)

The m74_9 boot chain is three-stage (OEM resident loader -> OpenBLT -> main app,
landed 2026-10-01, commits 2e5fcebaa3c/836e69a5b66). The DEFAULT build is the
board compile script, which produces the merged three-stage image with the OEM
CRC-32/MPEG-2 at 0x080FFFFC:

```bash
firmware/config/boards/m74_9/compile_m74_9.sh
```

> **⚠️ NEVER build m74_9 with a bare `gmake -j12` from `firmware/`.** The main-app
> `gmake` only works because the compile script sources
> `common_script_read_meta_env.inc <meta-info.env>` FIRST (that sets `PROJECT_BOARD` /
> the board config). A bare `gmake -j12` skips that step and builds the WRONG board:
> default STM32F4 linker script, no AT32 stubs → link fails with
> `undefined reference to assertInterruptPriority`, and it silently pollutes `build/`.
> Always run `bash firmware/config/boards/m74_9/compile_m74_9.sh` (or source the
> meta-info env yourself before `gmake`). Learned 2026-11-04.

- **macOS build: hex2dfu is a Linux ELF by default.** `bundle.mk` sets
  `H2D = ../misc/encedo_hex2dfu/hex2dfu.bin`, which macOS cannot execute
  (`cannot execute binary file`, exit 126). Pass the Mach-O arm64 build instead:
  `bash firmware/config/boards/m74_9/compile_m74_9.sh H2D=../misc/hex2dfu/hex2dfu.mac`.
  `misc/hex2dfu/hex2dfu.mac` is checked in; do NOT commit the `H2D=` override.
- **Stale `page_4_generated.h` static_assert.** If the build dies with
  `static_assert(sizeof(page4_s) == <old>)` (e.g. `(2220 == 1268)`) after the table
  sizes changed, regenerate the single-board config first — it also rewrites the
  shared `page_*_generated.h` for this board:
  `cd firmware && bash gen_config_board.sh config/boards/m74_9 m74_9`, then rebuild.
  The full `gen_config.sh` is NOT needed and takes much longer.
- **Run the unit tests** (before/after the firmware build) with
  `cd unit_tests && ./test.sh EtbStockRegulator` (or a test name; `./test.sh` runs
  all). Tests are host-only, they do NOT produce firmware images.

- Steps: `gmake -j12` (main app, links at 0x08010000/0x08090000) ->
  `gmake -C bootloader -r SUBMAKE=yes` (OpenBLT second-stage, vectors 0x08001000,
  entry 0x08080000) -> `config/boards/m74_9/bin/m749_image.py` merges BOTH ELFs
  into `build/rusefi.hex`/`build/rusefi.srec` (one image 0x08001000..0x08100000,
  CRC-32/MPEG-2 @ 0x080FFFFC). Flash those via the M749 CLI (UDS/I865 OEM
  loader), NOT via OpenBLT rusefi.bin.
- The default build ALSO produces `build/rusefi_app.srec` (app-only, no
  bootloader, no CRC word - plain `arm-none-eabi-objcopy -O srec
  build/rusefi.elf`, 2 segments 0x08010000..0x0804F17C +
  0x08090000..0x080FD398) for the OpenBLT-over-CAN update path.
- DO NOT run `bash bin/compile.sh -b config/boards/m74_9/meta-info.env` for this
  board anymore: the bundle flow's `.h2d-sentinel`/`rusefi.srec` rules merge
  bootloader+app with hex2dfu, which assumes the CLASSIC layout (bootloader
  @0x08000000, app @0x08008000, rusEFI CRC @vectors+0x1C). Fed the OEM-layout
  bootloader hex (segments 0x08001000..0x08001220 + 0x0805FFE0 + 0x08080000..),
  hex2dfu's `-c` block mutates `add_crc32` per image (`add_crc32 -=
  tar_start_address[i]`, persists into the next image) and computes a CRC over a
  ~4-billion-byte wrapped length -> the tool spins forever (~57% CPU, tiny RSS)
  instead of failing (learned 2026-10-02). Same class: the app-only
  `rusefi.srec` rule still runs hex2dfu with `-c` and completes, but its CRC
  placement is the WRONG (rusEFI) scheme - the OEM script overwrites it.
- Gotcha: `common_script_read_meta_env.inc` is incompatible with `set -u` - it
  references BOARD_DIR/PROJECT_BOARD/POST_BUILD_SCRIPT unguarded (both in
  `[ -z "${VAR}" ]` and `${VAR}` in echo) and dies with 'unbound variable' for
  meta files that do not define PROJECT_BOARD. Use `set -eo pipefail` in board
  scripts that source it.
- The OpenBLT-over-CAN app update path (openblt_can.sh + the app-only srec,
  e.g. rusefi_app.srec) REMAINS the supported update route on the car: the
  bootloader's FlashWriteChecksum erases the 0x080FF000 CRC sector and writes
  the OEM CRC itself (commit 836e69a5b66, car-verified).
- Single-board config regeneration (faster than the all-43-boards `gen_config.sh`):
  `cd firmware && bash gen_config_board.sh config/boards/m74_9 m74_9` regenerates
  only `controllers/generated/{rusefi_generated,engine_configuration_generated_structures,
  signature}_m74_9.*` + `tunerstudio/generated/rusefi_m74_9.ini` + re-stamps `21129.msq`.
  It does NOT rebuild the RAM disk image. The ECU serves its `.ini` to the console/TunerStudio
  from the RAM disk (`hw_layer/mass_storage/ramdisk_image*.h`, the `.ini` is 7z-compressed
  inside it), and that image is gated by `firmware/.ramdisk-sentinel`. So after an
  `tunerstudio.template.ini` / `rusefi_config.txt` edit + single-board gen you MUST
  `rm -f firmware/.ramdisk-sentinel` and rebuild (`compile_m74_9.sh`), or the flashed ECU
  keeps serving the stale `.ini`.
- Config fields appended after `etbBiasValues` in `rusefi_config.txt` land in
  `persistent_config_s` (NOT `engine_configuration_s`); access them via the global
  `config->`, not `engineConfiguration->`. A new `.cpp` under `firmware/controllers/` must be
  added to `firmware/controllers/controllers.mk` (`CONTROLLERS_SRC_CPP`).

### m74_9 OEM rollback + UDS identify (landed 2026-10-02, see docs/report.md 2026-10-02 (5)+(6))

The M749 CLI talks UDS on CAN 7E0/7E8 (500 kbit/s, PCAN). The OEM loader
contract has TWO persistent states: the marker page 0x08200000 (0x43A0C212
normal / 0x2548A4D2 programming - the loader's boot decision) and the SRAM
boot-intent word at 0x20000000 (0x4DF9123B ProgrammingToken = enter
programming mode at next boot, 0xF9C74A52 ReturnToken = the app normalizes
the marker after an upload). Both survive reset; only POR/NRST clears SRAM.

Who answers UDS in each ECU state (durable matrix):
- OEM loader (programming mode): F186/F189/F192 -> CLI says OEM; full
  upload/read works.
- Stock OEM app: F186.. -> OEM; 10 02 rejected NRC 22 until IMMO unlock
  (--immo-backup).
- rusEFI app: F1A0 activation ('Mt' 01 01 ready / 01 00 not), F1A1 SW CRC,
  F1A2 CAL CRC, F1A3 marker, F1A4 'rEFI' identity
  (bootloader_handoff.cpp processDiagnosticRequest); 10 02 accepted only
  when the engine is stopped -> 50 02 -> ProgrammingToken + reset into the
  OEM loader.
- OpenBLT (XCP mode, incl. the reset-loop latch): same DIDs + 10 02 via
  boardCanListener (board_bootloader.cpp, BOOTLOADER_CAN_LISTENER from
  board.mk; non-XCP frames reach it through openblt_can.cpp
  CanReceivePacket's "wrong:" branch).
- NEVER answer F186/F189/F192 from rusEFI/OpenBLT: M749EcuProbe treats any
  of them as "OEM firmware detected" (a lie when rusEFI is installed) and
  --read-flash's prepareRead would then skip its own 10 02 (it checks the
  F186 session byte first). --read-flash therefore does NOT work from the
  rusEFI app state; from OpenBLT it needs the 10 02 handoff entry.

Rollback rusEFI/OpenBLT -> stock: m749_can.sh --upload
<Read_FULLFLASH_*.bin> --channel PCAN_USBBUS1, engine stopped, NO
--immo-backup (IMMO gates only the STOCK app). The CLI validates the BIN
(loader CRC I812/I865 + SW/CAL CRC + vectors; refuses rusEFI-containing
BINs), writes only 08001000..080FFFFF (SW+CAL; loader, identity, pairing
key 0x08274000, marker page, MFS untouched), ends 11 01 +
awaitOemApplication (stock app in session 01). Cold power-cycle after the
restore re-validates. The OpenBLT reset-loop latch does NOT block the
rollback: the handoff reset re-enters through the OEM loader before OpenBLT
ever runs. BENCH-VALIDATED 2026-10-02 from the running-app state (identify
F1A4/F1A0 answered, --check-target preflight, --upload <I865 fullflash.bin>
-> "application session 01 confirmed after reset", ~80 s for 1 MiB / 255
pages; journal slot 0 was consumed by the rusEFI install, slot 1/15 was the
restore). The OpenBLT-state path (boardCanListener) is still bench-pending.
After a restore the ECU is stock again: returning to rusEFI needs --upload
build/rusefi.hex --immo-backup (the stock app requires IMMO again).

Build gotcha (2026-10-02): board.mk DDEFS/LDSCRIPT changes do NOT trigger a
rebuild of the bootloader objects (gmake -C bootloader does not track
board.mk as an object dependency) - the link silently succeeds with STALE
objects. After editing board.mk: gmake -C bootloader clean + rebuild (or
touch the affected sources). Also LTO inlines boardCanListener into the
bootloader main(), so arm-none-eabi-nm shows no such symbol - verify the
listener in the ELF via objdump constants (0x72454649 'rEFI', 0x4d740101,
0x4df9123b, 0x7e0/0x7e8).

### m74_9 bundle build (LEGACY, do not use - kept for reference)

The bundle flow below is the OLD first-stage-OpenBLT flow. It no longer matches
the m74_9 three-stage layout and hangs in hex2dfu (see above). Kept here only
for the other-boards/legacy documentation:

```bash
cd firmware
export PATH="/opt/arm-gnu-toolchain/bin:$PATH"   # ARM toolchain on this Mac
bash bin/compile.sh -b config/boards/m74_9/meta-info.env
```

- The `-b` flag adds the `bundle` target. `compile.sh` prefers `gmake` (brew) - macOS ships GNU Make 3.81 which is too old.
- `BUNDLE_DATE` (YYMMDD, e.g. `260822`) now defaults to TODAY in `firmware/bundle.mk` (`$(shell date +%y%m%d)`) - no need to pass it. CI passes it explicitly and wins.
- Result: `artifacts/rusefi_bundle_m74_9.zip` containing `rusefi.snapshot.m74_9/` with `console/rusefi_console.jar` (+ts plugin launcher, PCAN dylib, STM32_Programmer_CLI), `rusefi_development_<YYMMDD>_m74_9_<sig>_local.bin` (merged bootloader+app), `rusefi_development_<YYMMDD>_m74_9_<sig>_local_update.srec` (OpenBLT flashable), `rusefi_m74_9.ini`, `tune/21129.msq`, `bin/device/openblt_*.bin`, updater launchers, drivers.
- `firmware/deliver/rusefi.bin` is regenerated by the bundle flow (.h2d-sentinel merges bootloader hex + app hex and stamps the BL version) - it does NOT get a fresh timestamp on a plain board compile, so always trust the bundle zip's bin/srec.
- `zip warning: name not matched: rusefi.snapshot.m74_9/bin/*.sh|.bat|etc` is normal/harmless: `bundle.mk` symlinks `java_console/bin` helper scripts into `bin/` with `ln -fs` (macOS has no `ln -r`), the relative targets dangle and zip skips them; the bin/ scripts are not part of the deliverable.
- `make clean` in `firmware/` is only needed when switching coverage/instrumentation builds or when the bundle must rebuild from scratch; plain source edits are picked up by make deps.
- Before zipping, remove the stale `rusefi.snapshot.m74_9/` and the old zip if an earlier run left entries under different names (zip -r never deletes obsolete entries).


Firmware and unit-test builds keep dependency files in `firmware/.dep/` and `unit_tests/.dep/` (separate from the object dirs). After a source file is moved or deleted (e.g. a controller promoted into `controllers/modules/`), incremental builds fail with `No rule to make target '<old path>.cpp'` until the stale `.dep` is removed - `make clean` or `rm -rf .dep` fixes it; wiping only `build/obj` does not. Also note the first build after such a wipe can measure several KB larger than an identical follow-up build - for flash-size comparisons, compare consecutive rebuilds of each variant, never a single post-wipe build. `firmware/bin/compile.sh` has been observed to exit 0 even when the underlying `make` failed - check the log (or that `build/rusefi.elf` got a new timestamp), not just the exit code.

After ChibiOS build-rule changes, validate generated-header dependencies with an empty `DEPDIR` (a fresh directory under `/tmp` is sufficient). Existing compiler-generated `.dep` files can hide missing explicit Makefile prerequisites: an incremental build generates the RAM disk correctly while a clean CI build compiles against its checked-in placeholder header.

On STM32F4, a linker error at `.heap_ccm` saying `cannot move location counter
backwards` from an address above `0x10010000` means static data exceeds the
64 KiB CCM RAM region, not flash. Inspect both SRAM and CCM before removing
features. `PERSISTENT_LOCATION=` places the settings container in main SRAM;
the Lua configuration page stays in CCM and Lua can allocate from both heaps.

F4 can overflow both SRAM and CCM in the same build. The linker stops at the
first backwards heap assignment, so fixing main SRAM can expose a second CCM
failure. After linking, inspect `__heap_base__`/`__heap_end__` and
`__heap_ccm_base__`/`__heap_ccm_end__`: the memory-usage table counts the heaps
as allocated and reports 100% even when space remains. Firmware CI samples
boards using their metadata `SKIP_RATE`; a green master run is not evidence
that a particular board was built.


### Unit Tests

The host build shadows `firmware/hw_layer/adc/adc_inputs.h` with
`unit_tests/adc_inputs.h`. Including the short name in a host test does not
expose newly added production declarations; keep the mock declaration in sync
when testing a shared ADC entry point. Host tests run the shared ADC subscription
and filtering code with per-channel voltages supplied by `setMockAdcVoltage()`.
Call `AdcSubscription::UpdateSubscribers()` explicitly to deliver samples;
posting directly to a sensor cannot establish that it remains subscribed.
`EngineTestHelper` clears subscriptions and mock voltages between tests. These
host tests do not establish hardware DMA acquisition or pin configuration.

`TEST_ENGINE` enables MAF by default. In host tests, `init_maf.cpp`'s static
`mafCurve` binds its table references before `EngineTestHelper` installs `config`;
delivering ADC samples to that MAF converter dereferences an invalid table.
Disable both MAF ADC channels in unrelated subscription tests (see
`MapSensorReconfiguration`); testing MAF delivery requires fixing that lifetime.

```bash
cd unit_tests
./test.sh

# Run a specific test
./test.sh TestName
```

`test.sh` is the recommended way to run tests as it automatically handles both the build (`make`) and execution.

#### Test-driven bugfixing: coverage first, fix second

Follow [TDB Test Driven Bugfixing](https://github.com/rusefi/rusefi/wiki/TDB-Test-Driven-Bugfixing):

1. First deliver a passing reproduction test that explicitly asserts the current bad behavior. Keep this coverage change separate from the fix.
2. In a subsequent change, fix the bug and update the same test to expect correct behavior. Changing the expectations demonstrates that the coverage exercises the fix.

Do not deliver the fix before coverage, combine the initial coverage and fix, or fix a bug without new coverage or adjusted expectations. Commits and merges remain human actions under Source Control Hygiene.

#### Code Coverage
Coverage reports are generated using `gcovr` (requires Python 3).

```bash
cd unit_tests
./run_coverage.sh
```

This script:
1. Sets up a local Python virtual environment in `unit_tests/venv/`
2. Installs `gcovr`
3. Builds tests with `COVERAGE=yes`
4. Runs all tests
5. Generates HTML and JSON reports in `unit_tests/coverage_reports/`

Exclusion patterns (e.g., for `googletest` or the `unit_tests` directory itself) are defined in `unit_tests/coverage_common.sh`.

The build system does not track compiler-flag changes, so run `make clean` in `unit_tests/` when switching between coverage and non-coverage builds — otherwise stale objects produce a near-zero (or needlessly instrumented) result.

Unit tests use Google Test and run on PC, not on the ECU.

Fuel-pipeline fixtures used by custom boards must initialize `config->lambdaTable`
explicitly: the default lambda calibration only populates a 16x16 table. With
some custom boards 24 RPM bins, a `TEST_ENGINE` fixture otherwise divides by zero and returns
infinite fuel mass, which can silently satisfy floating-point equality checks.

If a fresh unit-test build fails with `can't create build/obj/*.o: No such file or directory`, create `build/obj`, `build/lst`, and `.dep` under `unit_tests/`, then rerun `make -j12`. A partially created `build/` directory can satisfy the current directory prerequisite without its object subdirectory existing (observed during the MCP4728 work, 2026-09-27).

When testing actuator init paths, remember that `EngineTestHelper` construction already runs `commonInitEngineController()` -> `initElectronicThrottle()`: with `TEST_ENGINE` (which defaults `etbFunctions[0]=DC_Wastegate`) DC hardware pool slot 0 is started *before* the test body runs, and the `DcHardware::isStarted` latch silently ignores any re-init with different settings. Call `resetDcHardwareForUnitTest()` / `resetIdleHardwareForUnitTest()` (both `EFI_UNIT_TEST` seams; also invoked by the `EngineTestHelper` constructor for cross-test isolation) before re-initializing with test-specific config. The idle stepper stack (`initIdleHardware()`, `StepDirectionStepper`, `DualHBridgeStepper`) compiles in unit tests; in that build `StepperMotor` is an alias of `StepperMotorBase` with no thread — tests drive it by calling `doIteration()` manually (see `test_idle_hardware.cpp`).

#### Troubleshooting test output

`RpmCalculator::setRpmValue()` invokes `periodicFastCallback()` when RPM changes
from zero to nonzero. This recalculates target lambda and other fuel state even
in a test that otherwise calls only one controller. Set controlled fuel inputs
after starting/restarting RPM, or use the recalculated target when checking that
a learned trim is held (see `ShortTermFuelTrimBehavior`).

For suspected test-order leaks, run the built binary directly from `unit_tests/`:
`build/rusefi_test --gtest_shuffle --gtest_random_seed=31337 --gtest_repeat=3`.
Record the failing iteration's seed and keep the same test selection when replaying;
changing `--gtest_filter` changes the shuffled order. `test.sh` accepts a name filter,
not arbitrary GoogleTest flags. `EngineTestHelperBase` rewinds simulated time to zero,
while `Sensor::resetRegistry()` only clears registry entries: a file-static
`StoredValueSensor` can retain a previous value/timestamp and appear fresh after the
clock rewind. Reset/invalidate the underlying object, not just its registration.

File-static `FrequencySensor` objects retain edge-timer and biquad history across
the fixture's clock rewind. That can give the next edge a zero elapsed interval,
feeding infinity and then NaN into the filter; invalidating the published value
does not clear this history. Call `resetHistoryForUnitTest()` once at fixture
setup, as in `OutputShaftSpeed.PulseInputTimeoutAndReconfiguration`. Do not reset
it again inside a production-reconfiguration test, which must exercise the real
init/deinit behavior. This test-clock issue does not establish a hardware fault.

For Valgrind, rebuild with `SANITIZE=no`; the normal non-Windows unit-test build
enables ASan. From `unit_tests/`, use `make clean`, `make -j12 SANITIZE=no`, then
`./run_with_valgrind.sh`. `make_for_valgrind.sh` selects the flag but does not clean
old objects, so running it alone after an ASan build can reuse incompatible objects.

`EngineTestHelper::applyTriggerWaveform()` also increments the global configuration version and notifies hardware controllers. Static ETB controllers can retain PID pointers into an earlier test's destroyed configuration when the next test skips throttle initialization (for example, without TPS sensors). A later configuration notification then reads the stale pointer in `Pid::isSame()`, detectable under Valgrind. For tests that only need trigger/cylinder geometry refreshed, use `engine->updateTriggerConfiguration()` directly; tests of global configuration changes still require ETB lifetime isolation. See the MAP sampling tests and the 2026-09-29 report.

Starter tests must explicitly clear `enginePins.starterControl` in setup and cleanup. `EngineTestHelper` resets injector/coil outputs and pin registrations, but an unassigned starter retains its logical output across tests; the next `doStartCranking()` then sees an already-engaged starter and skips new-engagement behavior.

To inspect what a test actually scheduled/executed (events, timings, sniffer/logic traces) call `setUnitTestCreateLogs(true)` (declared in `unit_tests/test-framework/engine_test_helper.h`) before constructing `EngineTestHelper` — typically from `main.cpp` or at the top of an individual test. When enabled, each test writes per-test artifacts (e.g. `unittest_<Suite>_<Name>_trace.json`, logic-data, and engine-sniffer files) into the `unit_tests/test_results/` directory (`TEST_RESULTS_DIR` in `unit_test_logger.h`); the absolute path is printed at process exit by `sayByeBye()`. This is the recommended way to diagnose unexpected scheduler/RPM/injection behavior instead of adding ad-hoc `printf`s.

See also unit_tests/test_results/readme.md for unit tests output.

`EngineTestHelper` uses Google Test suite/test names directly in artifact paths.
Parameterized names contain `/`; with test logging enabled, the missing parent
directories make the logic-data writer dereference a null `FILE*` on teardown.
Use explicitly named `TEST` cases sharing a helper when their traces are needed.

#### Replaying `.teeth` (rusEFI tooth logger) captures in trigger tests

`.teeth` files under `unit_tests/tests/trigger/resources/` are rusEFI's own tooth-logger exports, not logic-analyzer traces, and they carry two traps: (1) the logger records in bursts, so long captures contain periodic ~0.6 s holes with no edges at all - each hole costs one resync error that no gap window can remove, so assert error counts per clean section rather than a global zero; (2) the `Sync`/`TDC` columns are the recording ECU's own decoder state and serve as ground truth - if the unit-test error counter increments at the same timestamps the `Sync` column drops, the test reproduces the field behaviour and the remaining errors are in the signal, not the decoder. Captures longer than a few seconds overflow the 16 MB per-test log cap - wrap the test in `ScopedUnitTestCreateLogs logDisabler(false)` (see `test_real_genmax_24_2.cpp`, `test_real_bmw_e90_cam.cpp`).

**Cross-platform requirement**: Unit test code MUST build and run on all supported host platforms — Linux (GCC/Clang), macOS (Clang), and Windows (MSVC and MinGW). Avoid POSIX-only APIs (e.g. `realpath`, `PATH_MAX`, `dirent.h` without guards) unless wrapped in `#ifdef` guards or replaced by portable C++ equivalents. Prefer `std::filesystem` over POSIX path APIs.

MinGW can leave an ordinary cross-translation-unit call unresolved when the
implementation alone carries `PUBLIC_API_WEAK`, even with its object linked
directly. A two-file reproduction fails with MinGW GCC 13 and passes with Linux
GCC/Clang; making the definition strong fixes the MinGW link. Windows CI GCC
14.2 hit this when sensor tests first called `getAnalogInputDividerCoefficient`
directly (run 37217674429). Check weak/strong symbol linkage before adding mocks
or changing source lists. Preserve production board overrides when changing
weak definitions; migrate them to explicit board callbacks or narrowly scope
the host-build adjustment.

### Hardware CI settings-write timing

Hardware CI's F407 `HighRevTest` is sensitive to asynchronous settings burns: `setEngineType()` queues a forced save, while the Java helper resumes configuration changes after a fixed sleep. Passing master runs can already contain `Flash: validation failed`; do not treat that message alone as a new regression. In PR #10186, adding a 5 s settings retry backoff moved the next erase from the RPM settling period into the 40 s assertion window, producing `engine stopped`, ~1200 ms coil-overcharge warnings, and 6000 -> 0 RPM failures. Self-stimulation explicitly permits settings writes even on F4, where flash erase stalls execution. Check flash-write timing against the assertion window before investigating trigger decoding. The cause of the original validation mismatches was not established by those logs (concurrent mutation of the live configuration is a candidate).

### Hardware CI ST-LINK diagnostics

With st-flash 1.8.0, `Mass erase completed successfully` followed by `Failed to reset device` can still return exit 0: the erase result remains in `err` when reset failure jumps to cleanup (upstream `src/st-flash/flash.c`). An exit-code-only wrapper therefore cannot establish successful reset. Repeated `0 KiB flash` plus reset timeouts indicates invalid target discovery, even if the probe serial and chip ID are readable; check target power, NRST and SWD connections before blaming the firmware image. The zero size also makes the normal flash base fail st-flash's write-region bounds check (`Unknown memory region`).

### ChibiOS ADC linear-callback state

HAL 9.1 changed the non-circular (linear) ADC completion path in
`_adc_isr_full_code()`: the driver is returned to `ADC_READY` BEFORE `end_cb`
is invoked. HAL 8.4 set `ADC_COMPLETE` first and expected the callback to flip
it to `ADC_READY`. `adcIsBufferComplete()` == `(state == ADC_COMPLETE)`, so a
linear callback written for 8.4 that guards on `adcIsBufferComplete()` silently
never fires under 9.1.

m74_9 regression (2026-11-03): `slowAdcEndCB()` (slow ADC background chain) and
`knockCompletionCallback()` both guarded on `adcIsBufferComplete()`, so the slow
ADC (ADC1: TPS/pedal) did ONE conversion at boot and froze - P2135/P2137
(inconsistent) + P0643 (analog fault), while the fast ADC (ADC2, circular) and
ADC3 slow (CLT/IAT, blocking `adcConvert`) kept working. A linear callback that
chains another conversion must NOT guard on `adcIsBufferComplete()` or manually
assign the driver state: for a linear group the callback IS the completion
event, so call the I-class start API directly (see `slowAdcEndCB()` in
`firmware/hw_layer/ports/stm32/stm32_adc_v2.cpp`). The fast ADC uses
`adcCallbackShouldProcess(circular, ...)` which is the correct pattern.

### m74_9 / AT32: shared ADC1 (slow chain + knock) - "not ready" race

m74_9 software knock runs on ADC1 (`KNOCK_ADC == EFI_SLOW_ADC == ADCD1`): the knock
input PA0 (ADC1 IN0) is only reachable on ADC1, so the knock window must STEAL the
driver from the slow background chain (`onStartKnockSampling` does
`adcStopConversionI` + `adcStartConversionI` when the state is ACTIVE/COMPLETE).
Upstream master has no such path: its knock boards use a dedicated ADC3 and simply
cancel the window when the ADC is busy, and master's m74_9 has no software knock at all.

The steal is racy: if the slow chain's completion callback re-triggers
(`slowAdcStartCurrentBatch`) while the driver is ACTIVE under the knock group,
`adcStartConversionI` asserts "not ready" and the watchdog resets the ECU (random,
engine running, no console message before the reset). `slowAdcStartCurrentBatch()`
therefore guards on `state == READY || ERROR` and skips when the ADC was stolen -
`knockCompletionCallback` resumes the slow chain when the window ends. m74_9-only;
master does not need this guard.

### Simulator build feature flags

The simulator Makefile does not track changes to board-derived
`TS_PAGE_GUARD_DEFS` as object dependencies. When switching between board
configurations with different feature flags (for example, `EFI_LUA=FALSE` and
Lua enabled), run `make clean` in `simulator/` before validating the new build;
otherwise stale objects can make it appear to pass without compiling the new
configuration.

### Simulator Functional Test (local WSL quirks)

`./gradlew simulatorFunctionalTestLauncherWithSimulator` (repo root; also CI `build-simulator.yaml`, Linux-only) launches `simulator/build/rusefi_simulator` and talks TS protocol over TCP :29001. Two local traps, both hit 2026-08-25:

- **Anything already listening/connecting on :29001 corrupts the run.** Windows-side apps (e.g. `rusefi_dash.exe`) reach the WSL simulator via WSL2 localhost forwarding and auto-connect to every simulator the test launches; the launcher then fails with "No response from simulator". Check `tasklist.exe` for dash/console processes before debugging "mystery" connection failures.
- **Bench-pin timing asserts (`testPwmPin`, `testOutputPin`) are wall-clock based and flaky under WSL2 load** — a loaded machine fails a *different* pin test each run with duration mismatches. The FS-image / CAN / trigger asserts are deterministic; treat lone pin-duration failures locally as environmental and let CI arbitrate.

```bash
# Generate configs for a specific board
firmware/gen_config_board.sh <board>

# Generate all board configs
firmware/gen_config.sh

# Generate enum-to-string conversions
firmware/gen_enum_to_string.sh
```

## Architecture

### Directory Structure

- `firmware/config/boards/` - Hardware configuration and defaults for different ECU hardware. When adding or editing pin entries in board `connectors/*.yaml` files, follow the canonical `function:`/`type:` naming ("Pinout language conventions" - e.g. `Injector N`, `Smart Ignition Coil N`) documented in `firmware/config/boards/readme-boards.md`.
- `firmware/config/engines/` - Hardware-agnostic configuration for engines (orthogonal to what ECU you run)
- `firmware/controllers/` - Core control logic
  - `algo/` - Fuel, ignition, and air calculations
  - `actuators/` - Control for engine-asynchronous outputs like electonic throttle, idle, AC, boost, VVT, etc.
  - `engine_cycle/` - Control for engine-synchronous outputs like injection, ignition
  - `sensors/` - Input processing (ADC, thermistors, pressure)
  - `trigger/` - Crank/cam position decoding and sync
  - `can/` - CAN bus communication
  - `lua/` - Runtime scripting
- `firmware/hw_layer/` - Hardware abstraction layer
  - `ports/at32/` (Artery AT32F435) is not used at the moment: both AT32 boards (`at_start_f435`, `m74_9`) are disabled (`meta-info.disabled_env`), so no CI build exercises this port
  - AT32 uses STM32-named compatibility headers, but those names do not establish register semantics. For example, Artery CRM_CTRLSTS bit 25 is reserved even though the compatibility header defines RCC_CSR_BORRSTF there. Check the official Artery register layout before porting STM32 low-level code.
  - AT32 RTC backup registers are separate from backup SRAM: `EFI_BACKUP_SRAM=FALSE` does not mean the chip lacks RTC backup registers. Artery's AT32F435/437 SDK places ERTC at 0x40002800 and its twenty 32-bit data registers at offsets 0x50..0x9C, matching the compatibility header's RTC/BKP registers. This permits reuse of the STM32 `backupRamLoad`/`backupRamSave` implementation; the STM32 backup-SRAM object remains excluded on AT32. Persistence across actual power loss still depends on board backup power and clock configuration.
  - The AT32 ChibiOS port uses the older SPI API (`end_cb`) even with newer ChibiOS RT configuration versions: its hal_lld.h does not select HAL_LLD_SELECT_SPI_V2. Do not infer SPIConfig fields solely from the RT version.
- `firmware/libfirmware/` - Reusable library code
- `firmware/util/` - Self-contained utilities (no external dependencies)
- `unit_tests/` - Google Test suite
- `simulator/` - Windows/Linux firmware simulator

### Deep Dive AI Guidance
For detailed technical documentation intended for AI assistants, see:
- [Firmware Business Logic Testing](docs/firmware-business-logic-testing.md) - Host-test seams, fuel-trim and PWM behavior tests, A/C state ownership and LTFT persistence follow-ups.
- [Fueling System](docs/AI/fueling_system.md) - Mass-based fueling pipeline (17 stages).
- [Cold-start Logic](docs/AI/cold_start.md) - Priming, cranking-state hysteresis, mass tables, ASE/WUE overlap, cycle counters and sensor fallbacks.
- [Acceleration Enrichment](docs/AI/acceleration_enrichment.md) - Four selectable AE modes including Lua mass injection, independent wall wetting, TPS sampling, correction units, flex compensation and diagnostics.
- [Ignition System](docs/AI/ignition_system.md) - Timing calculation and spark scheduling.
- [Launch Control](docs/AI/launch_control.md) - Activation modes, RPM arming latch, pre-launch timing/skip ramps, full cuts, shared-clutch flat shift, fuel-trim learning and diagnostic limitations.
- [Rev Limiters](docs/AI/rev_limiters.md) - Constant/CLT hard limits, strict hysteresis, timing/fuel ramps, independent ETB taper, fault ceilings, cut priority and diagnostics.
- [Engine State Machine](docs/AI/engine_state_machine.md) - Operating-state classification, shift recognition and optional STFT region selection.
- [VVT Control](docs/AI/vvt_control.md) - Activation gates, oil-pressure base duty, scheduled P gain, integral bounds and diagnostics.
- [Engine Protection](docs/AI/protection_system.md) - LimpManager and cut logic.
- [Sensor Framework](docs/AI/sensors_system.md) - Sensor registry, conversion pipeline, redundancy and mocking.
- [Kick-Start Cranking](docs/AI/kick-start.md) - kickStartCranking mode: both coils charged off the trigger edge and fired a dwell-time later below 800 RPM, normal spark suppressed via ClearReason::KickStart.
- [Scheduling & Timing](docs/AI/scheduling_system.md) - Microsecond timer, event queue/executor, angle-based scheduling, periodic callback rates (fast 200 Hz / slow 20 Hz) and other fixed-rate loops.
- [Lua Scripting API](docs/AI/lua_scripting.md) - Custom Lua hooks (lua_hooks.cpp and friends) grouped by category, indexing conventions, how to add a hook.
- [Lua Implementation Injection](docs/AI/lua_implementation_injection.md) - Subsystem replacement vs. adjustment hooks, native consumers, phase limits, units, timeouts and reset behavior.
- [SD Card Logging](docs/AI/sd_card_logging.md) - SD thread mode state machine, .mlg/.teeth formats, f_expand pre-allocation.
- [Engine Sniffer](docs/AI/engine_sniffer.md) - Digital Sniffer, tooth/composite capture, RPM gates, formats, diagnostic artifacts, and relevant MCP tools and limits.
- [Lookups & Log Field Metadata](docs/AI/lookup.md) - The three generated per-field tables (config value_lookup, output_lookup, MLG log fields): shared codegen machinery, differing direction/naming/flash shape, EFI_LUA_LOOKUP gating, dead switch-variant ODR hazard.
- [Hardware Quality Control & Direct I/O](docs/AI/hardware-quality-control.md) - Bench test subsystem, direct pin console commands, CAN QC protocol (0x770000) for factory test rigs, smart-driver diagnostics, trigger self-stimulation, ETB bench/autocal.
- [Configuration Storage](docs/AI/configuration_storage.md) - Storage manager, INT_FLASH/MFS/SD backends, double-copy settings write, extra flash pages piggybacked on the settings sector.
- [Firmware Flash Usage](docs/firmware-flash-usage.md) - uaefi121 measurements, feature-removal tradeoffs, flash-region accounting, and reproducible size comparisons.
- [Hellen Board Mapping](docs/hellen-board-mapping.md) - Connector-pin -> hellen-one module -> STM32 pin mapping chain: meta headers (H144_/MM100_ namespaces), connector YAMLs + PinoutLogic codegen, resistor-based board ID; also how to recover the mapping from module schematic PDFs (pdftotext + Altium hidden-text artifacts).
- [Connector Artwork](docs/imagegen.md) - Photo-to-drawing workflow and shared pin coordinates. Image generation does not reliably honor requested canvas dimensions or pixel positions; align the export and measure the final terminal centers before updating YAML.
- [Connector Placement Overlays](docs/AI/connector-placement-overlays.md) - Add connector context in unused image space while preserving the canvas and terminal pixels so YAML coordinates stay valid; remeasure coordinates if they change.
- [Hardware Re-init & requiresPowerCycle](docs/hardware-reinit-and-power-cycle.md) - How Burn applies settings live (activeConfiguration diff, applyNewHardwareSettings stop/start), and the annotated list of reboot-only settings.
- [Board Configuration Override Hooks](docs/board-configuration-override-hooks.md) - custom_board_DefaultConfiguration vs ConfigOverrides vs fix_configuration vs validateConfig vs OnConfigurationChange: lifecycle timelines and decision guide.
- [Sensor Rate-of-Change Handling](docs/sensor-rate-of-change-filtering.md) - per-sensor inventory of low-pass cutoffs, ExpAverage smoothing, slew limiting and rate-based control inputs; notably there are NO rate-of-change plausibility warnings anywhere.
- [Java Gradle Structure Review](docs/java-gradle-structure-review.md) - Gradle subproject inventory, dependency graph, and known structural issues in `java_console/` + `java_tools/`.
- [Java Frontend App](docs/AI/frontend-app.md) - Console startup, ECU connection and data flow, main user workflows, and module boundaries.
- [TunerStudio User Folders](docs/AI/tunerstudio-user-folders.md) - Every read/write of `~/.efiAnalytics` and TunerStudio project folders: plugin install, ecuDef cache priming and fallback, project auto-creation, post-migration check, plugin tune/log access.
- [Console Pinout Tab](docs/AI/pinout-tab.md) - Connector YAML packaging, cache validation, pin rendering, tune assignments, and Tuning navigation.
- [PatchCordHelper Pinout Tool](docs/AI/pinout-helper.md) - Patchcord wiring matches, assembly steps, connector images, and generated instructions.
- [Java Connectivity & UI Unit Testing](docs/java-connectivity-ui-unit-testing.md) - Test approach for the console connectivity/flashing/session layer and Swing UI: established fake/seam patterns and a refactoring-cost-ordered test backlog.

### Console Swing invariant: one glass pane per frame

A `JFrame` has exactly one glass pane (`JFrame.setGlassPane` delegates to `getRootPane().setGlassPane`). In the console TWO subsystems both grab the main frame's glass pane: `MainFrame`'s `FrameOverlay`s (config error, unsaved-tune, firmware-update prompts) and `TabbedPanel.installGlassPane()` (the loading/updating/critical-error `statusGlassPane`). They only coexist because `installGlassPane` runs once early (on the tabbedPane's `SHOWING_CHANGED` `invokeLater`) and `showOverlay` save/restores `previousGlassPane`. Any `FrameOverlay` shown *during* start-up races that install and gets silently replaced by the invisible status pane while `activeOverlay` still points at the orphan - the overlay is logically "up" but never on screen (issue #10219, config-error overlay shown at connect time). If you add or move a start-up overlay, make it displacement-aware: re-assert when `frame.getGlassPane() != yourOverlay` (see `ConfigErrorOverlayController`'s `displaced` predicate). A single glass-pane arbiter would remove the whole class of bug.

### Swing startup readiness in tests

An enabled control can be a transient state between startup operations. In
`LLMTab`, opening a saved account enables controls before an `invokeLater`
starts model loading and disables them again. Separate EDT calls to observe
enabled and `doClick()` can therefore lose the click. The cancellation test
hit this in CI check 113887619777; wait for the fake transport's initial model
request plus enabled controls before clicking. That report was attached to
the Windows check suite, but its failing XML and logs came from the Linux
console workflow (run 37950058647); inspect the producing workflow rather
than inferring the host from the report association.

### Java tests run headless on CI

The console workflow's `./gradlew test` step runs on Ubuntu without
`xvfb-run`, so Java reports `GraphicsEnvironment.isHeadless()`; a Windows
desktop run is not headless. Drag and drop setup differs: headless Swing
installs no `DropTarget` (`getDropTarget()` returns null after
`setTransferHandler`), and `JList.setDragEnabled(true)` throws
`HeadlessException`. A synthetic mouse press on a `JTree` throws too: its
look and feel reads the toolkit's menu shortcut key, so send test clicks to a
plain component when only the press itself matters. Guard such calls, and
reproduce CI locally with `JAVA_TOOL_OPTIONS=-Djava.awt.headless=true ./gradlew :ui:test`.
`Component.dispatchEvent` does not deliver key or mouse events to a component that is not
displayed (key events are retargeted to the absent focus owner), so a test can silently exercise
nothing. Invoke the component's own listeners or bound actions directly (see
`SettingsSearchPopupTest.theTabBarBoxOpensTheSearchWithWhatWasTyped`).

### Option-pane dialogs keep their first size

`JOptionPane.showConfirmDialog` sizes its dialog once and does not grow it. If the content's
preferred size then increases (a row shown, a taller preview), `GridBagLayout` is short of space and
drops every row to its minimum size: a `JScrollPane` collapses to about one row. Keep such content's
preferred size constant while it is edited: give scroll panes a minimum equal to their preferred
size, reserve fixed-size slots for changing content, and switch alternatives with `CardLayout`
rather than `setVisible` (see `CustomIndicatorDialog`, `contentKeepsItsSizeWhileEditing`).

### Swing clicks on drag-enabled components

AWT sends no `MOUSE_CLICKED` once the pointer moved between press and
release, and `DragSource.getDragThreshold()` can be as small as 2 px
(measured on a Windows desktop), so on a drag-enabled `JList` a slightly
moving click starts drag and drop and never reaches the component as a
click. Act on release within a few pixels of the press, and treat a drag
dropped back on its origin row as a click (see `LogViewerPanel.rowMouse`
and `dropOnList`).

### Native Swing screenshots under WSLg

Xvfb without a window manager verifies shaped-window input but cannot reveal
compositor decorations. Under WSLg, Java Robot screen capture may return black
even while the windows are visible on Windows; capture the Windows desktop to
inspect those artifacts. Use the console's FlatLaf theme as well as the default
theme when testing detached windows.

### Key Concepts

- **Event-driven execution**: Trigger events from crank/cam sensors drive the main control loop
- **Angle-based scheduling**: Events scheduled by crank angle, not just time
- **Configuration-driven**: Board and engine parameters externalized; firmware adapts via configuration
- **Calibration Compatibility**: Maintaining [compatibility with older tunes](docs/calibration-compatibility.md) when adding new parameters.
- **ChibiOS RTOS**: Real-time operating system foundation
- **Config validate vs fix separation**: `validateConfigOnStartUpOrBurn()` is read-only validation; ALL configuration mutation on startup/burn belongs in `applyDefaultsOrFixAfterBurn()` (returns true if it changed anything). Board-specific fixes go in the `custom_board_fix_configuration` override (same changed-flag contract); `custom_board_validateConfig` must never mutate config.
- **No sensor has a value during init**: `initNewSensors()` only *subscribes* sensors to the ADC — the first sample arrives on a later slow-ADC callback. `initSensors()` runs a few instructions later on the same thread, so `Sensor::get()` on any ADC-backed sensor is still invalid for every `init*()` function. Code that needs a real reading at start-up must defer to the slow callback and latch there (worked example: `updateFixedBaroFromMap()` in `controllers/sensors/impl/map.cpp`). A `Sensor::get(...).value_or(someDefault)` at init time does not "read the sensor, with a fallback" — it latches the default, every single boot; that was issue #9744.
- **Engine modules**: Engine-asynchronous control logic derives from `EngineModule` and registers in the `type_list` in `firmware/controllers/algo/engine.h`. Before creating a module or making one compile-time optional, search the codebase for `[tag:disable_engine_module]` and read those comments — they document the module lifecycle and the TS-page guard-flag rules (a module that owns a TunerStudio page must have its `EFI_*` flag declared in the board `prepend.txt`, never in `board.mk` or `efifeatures.h`).

The files in `controllers/modules/generated/` currently contain TODO placeholders
for module-list generation: setting `MODULES_INCLUDE`/`MODULES_LIST` in a module's
makefile does not update them during `make`. Register new shared modules directly
in `engine.h` (include and type-list entry), as rolling launch and burst knock do;
use the module makefile for compiler include paths and source files.

#### Generated configuration layout

**Custom gauge lists and shared templates:** `TUNING_SECTION_FILE` overrides the inherited `[Tuning]` layout independently of `GAUGES_DECLARATIONS_FILE`. Hiding menu entries does not remove their page definitions. Guard optional shared gauge references with the matching `ts_show_*` flag in every include (boost curves and secondary panels included); keep `IniReferenceValidator` strict. Adding a declaration cannot repair a reference when `ignore_gauges.txt` subsequently removes that declaration.

For resizable TunerStudio table dialogs using `border` layout, place the main
table in `Center` and the settings/status panel in `East`. `West` keeps the
table's preferred width, leaving an empty center instead of expanding the table
when the window is widened (see the VE blend dialogs).

For Lambda/AFR views of a target adder, use one table editor and one display
alias per native table, switching its units and scale like the main target
table. Separate Lambda and AFR editors over overlapping calibration storage
can leave duplicate controls overlaid in TunerStudio.

- `firmware/integration/rusefi_config.txt` defines the parameters stored in persistent configuration (both "configuration", ie which pins do what, and the "calibration" or "tune", like the VE table, timing, etc.). This is the primary input that describes the main `engine_configuration_s` struct and the top-level persistent config layout.
- `firmware/integration/config_page_*.txt` files define additional TunerStudio memory pages, each containing its own struct (e.g. `page2_s`, `page3_s`, `page4_s`). These pages hold data that lives outside the main configuration image — for example, high-speed scatter offsets (`page2_s` / TS page 2), long-term fuel trim tables (`page3_s` / TS page 3), and secondary VE tables with blend controls (`page4_s` / TS page 4). The struct and file numbers match the TunerStudio page numbers.

- A board can append extra fields to `engine_configuration_s` by providing `board_engine_configuration.txt` in its board directory (picked up by `gen_config_common.sh`); e.g. the `can3BaudRate`/`can3RxPin`/`can3TxPin` fields exist only on boards that declare them there, guarded in shared C++ by `#if (EFI_CAN_BUS_COUNT >= 3)` with the count itself raised via the board's `prepend.txt`. Note: adding/renaming these board `.txt` inputs may not trigger config regeneration on the next `make` - `touch firmware/integration/rusefi_config.txt` to force it.
- **`board_config.txt` fields land in `persistent_config_s`, NOT `engine_configuration_s`** (verified in the generated structures: e.g. hellen's `boardUseTempPullUp` and m74_9's `ladaCanbusProfile` sit after `persistent_config_s`'s `engineConfiguration` member + TMF tables, at global offsets past the `sizeof(engine_configuration_s) == 4284` static_assert). Access them via `config->` (the `persistent_config_s*` from `engine_configuration.h`), while `board_engine_configuration.txt` fields are `engineConfiguration->`. The fw-m74.9 fork's generator appends both into `engine_configuration_s` - do NOT copy its accessor style. A board-only enum type for a `custom TYPE` declaration goes in the board's own `board_types.h` (shadows the `controllers/algo/board_types.h` placeholder because `$(BOARDINC)` precedes `$(ALLINC)` in `INCDIR`).


- A board can append extra fields to `engine_configuration_s` by providing `board_engine_configuration.txt` in its board directory (picked up by `gen_config_common.sh`); a board `board_config.txt` instead splices into the outer `persistent_config_s`, so its fields are reached as `config->foo`, not `engineConfiguration->foo` (the AlphaX `boardUse*PullUp` bits and `boardUseCanTerminator` live there). Per-board TunerStudio fragments exist for most template sections - see the `set_board_file` list in `gen_config_common.sh` (e.g. `board_constants_extensions.ini` for per-board `requiresPowerCycle`, `board_panel_can_main.ini` for the CAN dialog); e.g. the `can3BaudRate`/`can3RxPin`/`can3TxPin` fields exist only on boards that declare them there, guarded in shared C++ by `#if (EFI_CAN_BUS_COUNT >= 3)` with the count itself raised via the board's `prepend.txt`. Note: adding/renaming these board `.txt` inputs may not trigger config regeneration on the next `make` - `touch firmware/integration/rusefi_config.txt` to force it.

- Both `rusefi_config.txt` and the `config_page_*.txt` files are processed by the Java tool at `java_tools/configuration_definition` to generate several outputs. It is critical that these match, so that each part of the system can communicate and agree about the in-memory config format.
  - C/C++ headers in `firmware/controllers/generated/` — the main config produces `engine_configuration_generated_structures.h`, while each config page produces a corresponding `page_N_generated.h`.
  - Along with `firmware/tunerstudio/tunerstudio.template.ini`, generates the ini file used by TunerStudio to communicate with the ECU. All tuner-adjustable parameters **MUST** appear in these input files to be useful.
- `firmware/integration/LiveData.yaml` defines objects processed by the same tool to be transmitted from the ECU about the current state of the world. For example sensors, output values, and intermediate calculations useful for logging.
- **Sharing string constants between .txt / .ini / Java** (`VariableRegistry`): a quoted `#define NAME "value"` in a definition/prepend `.txt` becomes a `public static final String` in the generated `VariableRegistryValues.java`, and can be referenced as `@@NAME@@` (verbatim, keeps quotes) or `@#NAME#@` (quotes stripped) in the `.txt` struct definitions and `tunerstudio.template.ini`. Use `@#NAME#@` where a bare identifier is needed — struct/bit field names and `{ }` indicator expressions (see `OUTPUT_CHANNEL_SD_*`). Put such defines in `firmware/integration/rusefi_config_shared.txt`: it is the only prepend read by *both* the main config pipeline (`gen_config_common.sh` — template .ini + `VariableRegistryValues.java`) and the LiveData pipeline (`LiveData.yaml` `prepend:` entries — `output_channels.txt` and friends). Comments (the `;text` part) stay templated in generated C headers and are expanded only for TS output, so don't expect `@@...@@` in comments to resolve in `*_generated.h`.

LiveData scalar field names do not support `@#NAME#@` substitution (the parser rejects the line before expansion); use the literal field name and reserve that syntax for supported bit fields/template expressions. A shared string constant can still give Java the same channel name.

Code generation is integrated into the Makefile for all four delivery units: each firmware board build, unit tests (`unit_tests/`), the simulator (`simulator/`), and the Java tools. Running `make` in any of these automatically regenerates the required configuration headers and INI files — there is no reason to invoke `gen_config_board.sh`, `gen_config.sh`, or `gen_enum_to_string.sh` directly. Do not attempt to commit any generated files.

Internal extra-page storage is intentionally disabled for every STM32F7 build without `EFI_FLASH_USE_1500_OF_2MB`, not just the usual dual-bank 2 MB runtime layout. Bank mode and flash size are detected only at runtime, while `storage_flash.cpp` uses a conservative compile-time guard. On the typical dual-bank layout the current roughly 17 KB settings write erases only 32 KB, so it does not prepare the fixed extra-page offsets at 72/76 KB for piggyback writes. Such builds require a ready alternate backend (normally SD or MFS), otherwise extra pages return to defaults after reboot. Older comments about those offsets overlapping the backup described the former roughly 65 KB persistent container and are no longer true.

Do not `git checkout`/revert build-regenerated files (e.g. `firmware/controllers/lua/generated/value_lookup_generated.cpp`) to "clean up" the working tree after a build: some checked-in copies are stale relative to the checked-in config inputs, and the checkout stamps the file newer than its generator inputs, so the next `make` considers it fresh, skips regeneration, and the build fails on missing struct members. Leave them modified (just never commit them); if already reverted, recover with `touch firmware/integration/rusefi_config.txt` or `make clean`.

### Compiler Flags

- C99 with GNU extensions for C code
- C++20 for firmware code
- C++17 (minimum) for unit tests and host-side tooling; portable C++17 features such as `std::filesystem`, `std::optional`, `std::string_view` and structured bindings are preferred over platform-specific APIs to keep unit tests cross-platform (Linux/macOS/Windows-MSVC/MinGW)
- No RTTI, no exceptions (`-fno-rtti -fno-exceptions`)
- LTO enabled by default
- Warnings-as-errors differ per compiler: unit tests build under both GCC (Linux/Windows CI) and clang (macOS CI, or `make CC=clang` locally), and each catches things the other silently accepts (e.g. clang's `-Wunused-but-set-variable`/`-Wdynamic-class-memaccess`; GCC 13 and clang 18 both *suppress* `-Wtype-limits`-style tautological-comparison warnings inside template bodies, so a finding reported by one CI compiler may be unreproducible locally). Before declaring a warning fix complete, build unit tests with both: `make -j12` and `make clean && make CC=clang -j12`. GCC-only flags in `firmware/rusefi_rules.mk` must stay behind its `USE_CLANG` guard; `unit_tests/unit_test_rules.mk` sets `USE_CLANG` from clang auto-detection *before* including the shared rules — keep that ordering.

### Build Conditionals

Key preprocessor flags that control compilation. These three are **mutually exclusive** — any given translation unit is compiled in exactly one of these modes:

- `EFI_PROD_CODE=1` - Production firmware build (cross-compiled for STM32, ChibiOS available, real HAL).
- `EFI_SIMULATOR=1` - Desktop simulator build (`simulator/`), ChibiOS available via the simulator port.
- `EFI_UNIT_TEST=1` - Host-side Google Test build under `unit_tests/`. No ChibiOS, no real HAL — runs as a plain native binary on Linux (GCC/Clang), macOS (Clang) and Windows (MSVC and MinGW).


### CRITICAL: the firmware build passes `-DEFI_UNIT_TEST=0` on the command line

`defined(EFI_UNIT_TEST)` is therefore **always TRUE in every build** (firmware, simulator AND unit tests). Any guard written as `#if !defined(EFI_UNIT_TEST)` is dead code everywhere - use the VALUE `#if !EFI_UNIT_TEST` (or `#if EFI_UNIT_TEST == 0`). Learned the hard way 2026-08-22: the m74_9 storage-deferral gate was written as `#if EFI_SHAFT_POSITION_INPUT && !defined(EFI_UNIT_TEST)` and never compiled - the LTFT saves kept writing to the internal-flash MFS every ~5 s while the engine ran, and the 2.4 s GC erase stalled the CPU mid-run (C9002/C9007 + engine stopped). Same for the older settings-gate in storage.cpp: `(EFI_STORAGE_INT_FLASH == TRUE) || defined(EFI_UNIT_TEST)` is active on m74_9 (INT_FLASH=FALSE) purely because defined() is true - that one happens to be wanted, but it was not what the condition says.


#### Adding feature flags used by shared code

The firmware, simulator, and unit tests have independent feature definitions.
Adding a default to `firmware/config/stm32f4ems/efifeatures.h` covers its F7/H7
inheritors, but does **not** cover `simulator/simulator/efifeatures.h` or
`unit_tests/efifeatures.h`. When adding a flag used in shared `#if` expressions,
give it an explicit value in each applicable feature header, including `FALSE`
for unsupported hardware. Check other standalone port headers when applicable.
Do not suppress `-Wundef` or replace the guards with `#ifdef` to hide a missing
definition.


#### Using `EFI_UNIT_TEST` in code

- `#if EFI_UNIT_TEST` — include a host-only path: stub out HAL/ChibiOS/board-specific calls, expose extra accessors for tests, or substitute portable C++ for embedded primitives.
- `#if !EFI_UNIT_TEST` — exclude code that cannot compile on the host (board pin macros, ChibiOS threads/HAL, MCU registers, etc.).
- For three-way splits, combine with `EFI_PROD_CODE` / `EFI_SIMULATOR` rather than negating one flag.
- The flag is set by `unit_tests/Makefile` (and the unit-test CMake/IDE projects). It is **never** set by board `compile_*.sh` scripts or the simulator build.

#### Cross-platform requirement under `EFI_UNIT_TEST`

Any code reachable from a unit-test build (`unit_tests/` itself, plus firmware sources guarded by `#if EFI_UNIT_TEST` or compiled unconditionally into the test binary) **must build on all four host toolchains**: Linux GCC/Clang, macOS Clang, Windows MSVC, Windows MinGW. Prefer portable C++17 (`std::filesystem`, `std::string`, `std::string_view`, `std::optional`, structured bindings) over POSIX-only (`realpath`, `PATH_MAX`, `dirent.h`) or Win32-only APIs. Guard any unavoidable platform-specific call with an explicit `#ifdef`.

#### Relationship to test infrastructure

`EFI_UNIT_TEST` is the *compile-time* gate; the *runtime* test scaffolding it enables lives in `unit_tests/test-framework/` — most notably `EngineTestHelper` and `setUnitTestCreateLogs(true)` (see the "Troubleshooting test output" section above).

## Source Control Hygiene

- **Never commit or push — only a human does either.** Both `git commit` and `git push` (to any remote, any branch) are reserved for the human. Leave changes uncommitted in the working tree and summarize what changed; the human commits and pushes.
- **Git add is allowed; stage new files immediately**: When you create a new source file (C/C++ headers/sources, Java/Kotlin sources, unit tests, scripts, build files, resources, docs, etc.), run `git add <path>` as part of the same change so it shows up in `git status` / `git diff` and is not lost on the next clean or branch switch.
- Do not stage `docs/report.md` (local commit-message preparation only), build artifacts or generated files (see "Do not attempt to commit any generated files" above), IDE-local files, or user-specific configs. The report is excluded from the new-file staging rule even if it is already tracked.

## Coding Style

- Always use curly brackets for `if` statements, even for single-line blocks.
- Reflection is prohibited in Java unit tests — add an explicit `...ForUnitTest`/`...ForTests` seam on the production class or widen a member to package-private instead (see [Java Connectivity & UI Unit Testing](docs/java-connectivity-ui-unit-testing.md)).

### Documentation cross-reference tags

Use searchable comment tags to connect pieces of a non-obvious invariant,
workaround, protocol, or coordinated change that ordinary symbol references
do not reveal. A tag can link firmware, Java, build/config inputs, tests, and
documentation, or separated stages within one file.

- **Syntax and names:** For new topics use `[tag:lower_snake_case]`, with a
  descriptive name for the specific relationship. Put the literal marker in
  the file's normal comment syntax (`//`, `/* */`, `#`, `!`, or `;` as applicable).
  These are search anchors; they do not enforce consistency by themselves.
- **Reuse before inventing:** Search for an existing topic and reuse its exact
  spelling, including case and separators. Existing names such as
  `[tag:lambdaTable]`, `[tag:QC_firmware]`, and `[tag:multi-step-lua-alloc]`, and
  the legacy `search:openblt_version` marker remain valid. Adding a differently
  spelled alias splits the search results. If a rename is necessary, update
  all source, test, documentation, and tooling references together; follow the
  generated-file rules below for generated copies.
- **Explain the connection:** At least one tagged comment must explain the
  shared rule, why it exists, and what breaks if the pieces diverge. At each
  other site, briefly explain its role or point to that explanation by
  file/symbol. A bare tag or issue number is insufficient; an issue link can
  supplement the explanation. Keep one main explanation and short references
  rather than duplicating a long account at every site.
- **Cover the relevant pieces:** Place the same marker next to each independently
  maintained part that must be reviewed together, including existing regression
  tests that protect the rule. Add it to related documentation when useful.
  Tag the relevant test or block rather than an entire unrelated suite; adding
  a tag alone does not require a new test.
- **Keep topics focused:** Prefer a specific invariant over a broad feature
  label. Existing broad groups such as `[tag:offline_tune]` can be reused, but
  introduce a narrower topic when a distinct relationship needs its own search
  results. Avoid tagging every call site or routine code whose relationship
  is already clear from symbols.
- **Maintain the whole group:** Before changing tagged behavior, read all hits
  and check whether the linked code, tests, and explanations still agree.
  Preserve meaningful markers when moving code and remove obsolete references
  when their relationship disappears.
- **Generated files:** Add or edit tags in generator/template inputs. Generated
  copies are useful for tracing output, but repeated hits are not independently
  maintained links. Do not hand-edit or stage generated outputs.
- **INI templates and flash limits:** Keep comments and tags minimal in all
  `.ini` templates and included fragments to conserve microcontroller flash.
  Avoid verbose explanations, repeated comments, and redundant tags; keep
  detailed rationale in source code or documentation. This limit takes
  precedence over the tag-coverage guidance above.

Search from the repository root with a fixed string (the brackets are literal):

```bash
rg -n --hidden -F --glob '!.git/**' '[tag:ts_page_table]' .
rg -n -F 'search:openblt_version' firmware CLAUDE.md .claude
```

For a shorter source review, add `--glob '!firmware/tunerstudio/generated/**'`
to the first command. Good worked examples are `[tag:disable_engine_module]`
(main explanation in `firmware/controllers/core/engine_module.h`) and
`[tag:ts_page_table]` (firmware identifiers/sizes, Java generator, board flags,
INI template, and generator tests).

For user-visible diagnostics that identify a tune setting, follow
`[tag:user_facing_ini_labels]`: use the corresponding human-readable .ini field
label, with setting/dialog context for ambiguous labels, so the user can find
the control. The main explanation is in `firmware/controllers/core/error_handling.h`;
issue [#10363](https://github.com/rusefi/rusefi/issues/10363) links the
`accelEnrichmentMode` diagnostic to its "Accel Enrichment Mode" label in
`firmware/tunerstudio/tunerstudio.template.ini`.

## Embedded Code Practices

For H7 ADC mux work, verify DMA placement against the linked ELF and MPU settings,
not just the `NO_CACHE` name: H743 and H723 use different non-cacheable regions.
Build commands, host callback tests, and hardware checks: [H7 ADC mux](docs/h7-adc-mux.md).

- **Static allocation only**: Embedded firmware uses only static memory allocation. No heap usage (`new`, `malloc`, `std::vector`, `std::string`, `std::map`, etc.) is permitted in production firmware code. Use fixed-size containers like `cyclic_buffer` from `rusefi/containers/cyclic_buffer.h` instead. Memory is limited and fragmentation must be avoided.
- **Performance matters**: This is a hard real-time application. Fuel and ignition events must fire at precise crank angles. Avoid unnecessary computation in hot paths. Use lower priority threads for expensive computation.
- **No exceptions**: C++ exceptions are disabled. Use return values or error codes for error handling. rusEFI distinguishes three kinds of errors — `warning()` (recoverable runtime), `configError()` (recoverable bad tune) and `firmwareError()` / `criticalError()` (unrecoverable). See the header comment in `firmware/controllers/core/error_handling.h` for when to use which.
- **No RTTI**: `dynamic_cast` and `typeid` are unavailable.
- **Interrupt safety**: Be mindful of code that runs in interrupt context vs. thread context. Use appropriate synchronization primitives.
- **Stack usage**: Keep stack allocations small. Large arrays should be static or global, not local variables.
- **Null-pointer derefs on STM32 look like wild-pointer bus faults, not faults near 0**: address 0x0 is the readable ITCM alias of flash (the vector table — the bootloader's on OpenBLT boards), so reading through a null struct pointer *succeeds* and returns flash image content; only a *subsequent* hop through that junk faults, with BFAR = junk_value + member_offset. Decoding rule for HardFault dumps: if `faulting_reg + ldr_offset == BFAR` and the reg value is not a valid RAM/flash *pointer*, check whether the reg value equals the flash *content* at `0x00000000 + ldr_offset` — that proves a null-head/null-pointer walk, not memory corruption (this is exactly how issue #9435, the `TriggerScheduler::cancel` null-head `LL_DELETE2` walk, was decoded). Related: rusEFI's vendored utlist `LL_DELETE2`/`LL_APPEND2` dereference the list head without a null check on their search-loop branches.
- **Text-logging line buffers are not guaranteed null-terminated - never `strlen` them**: `efiPrintf` formats into a 256-byte `LogLineBuffer` with `chvsnprintf` (which always terminates at or before `buffer[size-1]` and returns the *untruncated* length); any longer line (a big Lua `print()`, a long `%s`) is truncated. `priv::terminateLogLine()` re-adds the trailing `LOG_DELIMITER` while preserving the terminator, and `LogBuffer::writeInternal()` bounds its read with `memchr(..., maxLength)`. The pre-#10159 code overwrote `buffer[255]` with the delimiter, so the flusher's `strlen` walked out of the `lineBuffers[]` array and rebooted the ECU under heavy Lua printing. Keep both invariants when touching `loggingcentral.cpp`.
- **Stack overflow on F4 is silent and hits the neighbour below**: ChibiOS puts `thread_t` at the *top* of a `THD_WORKING_AREA`, the stack grows down to `wabase`, and `CH_DBG_ENABLE_STACK_CHECK` only compares SP against `wabase` when that thread is switched *out* - a deep call that returns before the next context switch is never detected, and the bytes it clobbered belong to whatever `.bss` object the linker placed just below (often another thread's working area, whose `thread_t` sits at its top). A corrupted `thread_t` gives a garbage SP on the next switch, the exception-entry push faults, the core locks up and IWDG resets with no cookie: "watchdog reset, no report". `THD_WORKING_AREA(x, N)` is N + 188 (`thread_t`) + 204 (FPU ext+int context) + 128 (`PORT_INT_REQUIRED_STACK`); `threadsinfo` reports the fill-pattern watermark measured from `wabase`. The stack-usage workflow (`.github/workflows/firmware-stack-usage.yaml`, `docs/firmware_stack_usage.md`) only sees threads tagged `RUSEFI_STACK_ROOT*`; an untagged `ThreadController` (e.g. `DtcManager`) is invisible to it.
- **No float→int64 conversions**: CI (`firmware/check_illegal_conversion.sh`) fails any board image containing `__aeabi_f2lz`. The usual trigger is adding a float time offset to an `efitick_t` timestamp (e.g. `timestamp + MS2NT(floatMs)` — `MS2NT` promotes the int64 to float and back, losing precision). Use `sumTickAndFloat(timestamp, MSF2NT(floatMs))` (or `USF2NT` for µs) from `firmware/util/efitime.h` instead; see `spark_logic.cpp` for the idiom.

## Console keyboard shortcuts

Console calibration dialogs use ScrollablePanel, which tracks viewport width
but not height. A table can therefore retain its preferred height inside a
much taller viewport. Space-dependent table UI must consult the outer
JViewport extent (and table offset within its view), not just the table's own
height; re-evaluate after ancestor resize/layout as well as local resize.

- Whenever Console keyboard shortcuts are added, changed, or removed, update the user-facing legend in `java_console/ui/src/main/java/com/rusefi/ui/console/ShortcutsDialog.java` in the same change. Describe the action, focus/context restrictions, and relevant modifiers; keep the corresponding button/menu tooltips and accelerators consistent with the legend.

## Console theme files

The console's FlatLaf look is defined in `java_console/ui/src/main/resources/com/rusefi/ui/theme/`
(`[tag:console_theme]`, registered in `UiHelper.configureLaf()`): `FlatLaf.properties` for
sizes/shapes shared by all themes, `FlatLightLaf.properties` and `FlatDarkLaf.properties` for
palette variables and colour keys. Do not put colour keys in the shared file: FlatLaf's built-in
`FlatLightLaf.properties` assigns most of them and wins. Add new look settings there rather than
as `UIManager.put` calls, so they follow the active theme.
Users pick the theme in File > Appearance (Light, Dark, Follow system; `ConsoleTheme`,
`[tag:console_dark_mode]`). It is read once in `UiHelper.configureLaf()` and applies on the next
start, because many panels read their colours when they are built; `-Dconsole.theme=dark|light`
overrides the saved choice. Every new colour key goes into both theme files (`ThemeParityTest` checks
equal key sets and contrast). `LightThemeSnapshotTest` pins every resolved light colour, so a
refactor of the theme files must leave it green; an intended light change updates
`light-theme-snapshot.txt` from the copy the failing run writes to `ui/build/console-theme/`.
FlatLaf's Linux defaults make `TitlePane.closeHoverForeground` and
`TitlePane.closePressedForeground` aliases of `TitlePane.foreground`; on other
platforms they remain stock white. `LightThemeSnapshotTest` derives the Linux
expectations from the pinned title colour and omits these aliases from its
replacement snapshot, so the same baseline works across platforms.
`tint()` mixes with white and glows on dark backgrounds: the dark file uses `shade()` instead.
Hard-coded `Color` values in `ui/src/main/java` are counted by `HardcodedColorRatchetTest`
(`[tag:fixed_color]`): take colours from the theme, or mark one that must look the same in every
theme with that tag and a reason; lower `hardcoded-colors-baseline.txt` when removing them.
Colours inside images are invisible to that test: load the `icons/tuning/*48.png` icons through
`TuningIcons.load`, which lightens them in the dark theme (`TuningIconsTest` checks their contrast).
Java's logical `Font.MONOSPACED` renders as Courier New on Windows; use `ConsoleFonts.mono()` for
monospaced console text. Toolbar controls share `JoinedButtons.HEIGHT` so a row lines up.
For a rounded panel, set a `FlatLineBorder` with an arc: `FlatPanelUI` then paints the background
rounded too. Do not also set `FlatClientProperties.STYLE` (`arc`) on the panel, because applying a
style drops a border set earlier (see `WizardStyle.styleRounded`).
On Windows 10+ FlatLaf resizes custom-decorated windows through its native window border,
which it skips for `setUndecorated(true)` windows; its Swing resizer is only installed when
the native border is unsupported. An undecorated FlatLaf dialog is therefore a fixed size on
Windows: leave it decorated and let FlatLaf apply the decorations (`DetachedPanelTitleBar`).

## Java Version Constants


- `UiVersion.CONSOLE_VERSION` (`java_tools/version/src/main/java/com/rusefi/UiVersion.java`) is NO LONGER bumped by hand: `:version:generateUiVersion` (see `java_tools/version/build.gradle`) generates `GeneratedUiVersion.java` with today's date (`YYYYMMDD`, Europe/London - same timezone as `gen_signature.sh`) at build time, and `UiVersion` just delegates to it. Every Gradle build therefore carries the current build date; the generator only rewrites the file when the date actually rolled over, so same-day builds stay incremental and the first build after midnight recompiles everything that inlines the constant. Rebuilding `:ui:shadowJar` (or `make` in firmware) is all that is needed to refresh the console date - never edit `UiVersion.java` or `GeneratedUiVersion.java` by hand.
- `Autoupdate.AUTOUPDATE_VERSION` in `java_console/autoupdate/src/main/java/com/rusefi/autoupdate/Autoupdate.java` is a separate, manually managed version for the updater executable. Bump it (same `YYYYMMDD` format) only when the change affects updater behavior, i.e. code that runs inside `rusefi_autoupdate.exe`.

## Build date stamping (firmware / console / msq)

- The firmware signature date (`TS_SIGNATURE`, `branch.YYYY.MM.DD.board.hash`) refreshes automatically on every `make` (no `make clean` needed): `$(SIG_FILE): .FORCE` runs `gen_signature.sh`, which rewrites the file only when the date rolled over, and that triggers config regeneration.
- `gen_config_board.sh` now also stamps every `*.msq` in the board folder (`firmware/bin/stamp_msq_signature.sh`): after config gen it rewrites `signature=`/`firmwareInfo=`/`bibliography author=` in the board's default tune to the just-generated signature, again only when changed. This keeps checked-in default tunes (e.g. `config/boards/m74_9/21129.msq`) openable - a stale msq signature is exactly what produces "No INI file available for this tune" (the console resolves the ini by the msq signature and a dev-branch ini is not on rusefi.com).
- ini_database cache staleness: `~/.rusEFI/ini_database/<hash>.ini` entries are keyed by config hash only, so a rebuild on a later day (same hash, newer date) can leave a cached ini whose embedded `signature=` diverges from the ECU's. `SignatureHelper.downloadIfNotAvailable(p, signature)` now validates the cached ini's embedded signature against the requested one and DROPS the entry when the hashes match but the full signature diverged (the "dates diverged" case). A DIFFERENT embedded hash is kept: that is a deliberate manual-picker import (the user pointing at a newer/older ini than the ECU runs), and dropping it would re-trigger the pick-on-every-start loop.
- ini resolution chain (`RealIniFileProvider.provide`): bundled ini (one level up) -> current folder -> current folder RECURSIVELY (depth 3, hidden dirs skipped, `IniLocator.findIniFileRecursively`) -> bundled root recursively -> ini_database cache/download -> manual picker. Any ini found locally is remembered by copying it into the cache keyed by the requested signature hash, so the next start resolves instantly.
- The STARTUP model (`IniFileState` constructor -> `PrimeTunerStudioCache.findLocalIniFile`) used to search only the top level of "." and of `ini_file_path` (default "..") - when the console runs from a folder whose ini sits in a nested subfolder (an unzipped bundle dir, e.g. `artifacts/rusefi.snapshot.m74_9/`), the startup model was null: gauges kept raw key names, the front-page indicator panel (`TuningPane.buildFrontendIndicatorPanel`) never appeared, and the UI depended on a connection-status rebuild to repair itself - the "restart the console several times until values appear" behavior. Fixed 2026-08-22: `findLocalIniFile` now falls back to the same recursive depth-3 search as the connect-time provider, and `TuningPane` rebuilds the indicator panel on connect. Note the startup model is signature-agnostic (first `rusefi*.ini` found wins) - in a repo checkout it may load the WRONG board's model until connect replaces it with the signature-matched one.
- The board bundle ships default tunes in `tune/` (`$(FOLDER)/tune`, real copies via `cp`, see `TUNE_FOLDER_TARGETS` in bundle.mk) so the bundled tune and ini of one build always match each other.
- A stale enum label in a saved msq (e.g. `verboseIsoTp="true"` after the bit labels changed to "no"/"yes") surfaces as `IllegalArgumentException: <field>: Enum name not found "..."` on tune load - scan every msq constant against the new ini before declaring a tune compatible (the console's `Msq.applyOnto` skips incompatible values, `asImage` throws on the first one).

## Console-over-CAN "no data" vs ECU-side ISO-TP stall (diagnosis recipe)

When the console shows no gauge values / raw gauge names / no indicators while commands and the Messages pane still work, do NOT start with the ini code: the ini auto-discovery logs everything needed. Check `artifacts/logs/` for (a) `Got [signature]` + `connectAndReadConfiguration: completed successfully` (link fine), (b) `IncomingDataBuffer ... Got only N byte(s) while expecting M` (the ECU's ISO-TP response stalled mid-stream - an ECU-side TX stall, the branch's long-running bug, recovered by ECU power cycle), (c) `Skipping non 720 packet` + `Total rate`/`isotp rate` counters (transport alive). A headless probe with the same console jar (PCanIoStream + BinaryProtocol.requestOutputChannels, run from the same cwd as the console) proves the data path independently of the UI. Since 2026-08-21 SensorGauge logs `Gauge resolved: <name> channel=... title=...` at INFO, so a genuine UI-side ini problem shows up directly in the log.
- `verboseIsoTp = yes` in the tune floods the TS text channel with one `*** INFO: CanTsListener decodeFrame N` line per CAN frame during any ISO-TP exchange - measurable overhead and log spam; enable only while diagnosing the CAN link.


TunerStudio's bundled runtime is Java 8. Gradle's Java 11 toolchain with
source/targetCompatibility=8 still permits newer JDK API calls, producing
Java 8 bytecode that crashes at runtime. The INI module uses --release 8 and
has a java8Test task; pass -Pjava8Executable=<TunerStudio runtime8/bin/java.exe>
to test with the installed runtime. The plugin launcher compares both exact
file size and timestamp against the server, so a locally rebuilt cached body
JAR is replaced on the next online plugin launch until the fix is published.

Java sources are compiled as UTF-8 via `options.encoding` in the root `build.gradle`
(`[tag:java_source_encoding]`, guarded by `SourceEncodingTest`). Without it, Windows
builds garble non-ASCII literals. On a Windows checkout, `SensorLoggerTest` (temp
directory still locked at cleanup), `FirmwareSourceCodeDownloaderTest` (two
rollback-failure cases that expect an `IOException` Windows does not raise) and
`CalibrationPanelWorkspaceTest` fail independently of the change being tested.
`ConsoleThemeTest` asserts light-theme colours but `UiHelper.configureLaf()` honours the saved
console theme, so with "Follow system" on a Windows desktop in dark mode it fails; run the Java
tests with `-Dconsole.theme=light` (e.g. in `JAVA_TOOL_OPTIONS`) to pin the theme.


The standalone updater overwrites its own JAR during extraction. Classes first
used after that point can fail to load even though they are packaged correctly.
Installed launchers use `installation.properties` and bypass the default launcher
lookup, so they do not necessarily preload the same classes as extracted bundles
(#10368: `OsUtil`). Resolve launch-time dependencies before extraction; test in a
fresh JVM so earlier tests cannot hide lazy-loading failures.


## MCP Servers

rusEFI provides two MCP (Model Context Protocol) servers for LLM-driven tooling over stdio JSON-RPC:

- **`:mcp_ecu`** (`java_console/mcp_ecu`) — `EcuMcpServer`: connect to an ECU, upload/download Lua scripts, send commands, and capture ECU messages. Entry point: `com.rusefi.mcp.EcuMcpServer`.
- **`:mcp_can`** (`java_console/mcp_can`) — `CanSnifferMcp`: read-only CAN bus sniffing via PCAN (default) or built-in SLCAN (`--backend slcan`, optional `--port`), with connect, read packets, wait for packet, and status tools. Entry point: `com.rusefi.mcp.CanSnifferMcp`.

## Serial Connectivity

`LinkManager.close()` disconnects but is also used before reconnecting the same
manager; it is not terminal disposal. Discovery creates disposable managers
through `BinaryProtocolExecutor`, so per-manager workers must release idle
threads without shutting down the reusable communication executor. A daemon
thread still consumes native resources and can exhaust macOS's thread limit.
See `LinkManagerThreadLifecycleTest` for repeated-probe and worker-restart coverage.

Console output channels are polled selectively: only names subscribed through
`SensorCentral.addListener` (active tokens) are requested. Subscribe with the
output channel name (`GaugeModel.getChannel()`), never the gauge name; a
gauge-name subscription requests nothing and the widget only appears to work
while another widget polls the same channel. `GaugesPanelLayoutTest.hasDemand`
checks the requested set.

All rusEFI serial connections use the USB CDC (Communications Device Class) profile. Baud rate is irrelevant and never a concern — the USB serial profile handles throughput natively regardless of any baud rate setting in host software or code.

### SLCAN CAN sniffer on the second VCP

Boards built with `HAL_USE_USB_CDC_2` (uaefi pro, purple-gateway) expose an SLCAN (Lawicel ASCII) CAN sniffer on the **second** USB VCP (`CanSniffer` on `SDU[1]`) — full doc: `firmware/controllers/can/can_sniffer.md`. Non-obvious traps (each verified on hardware 2026-08-23):
- Both VCPs share one composite USB identity — identify the sniffer port by probing (`V` command), like the console's `SlcanTab` does; do not trust `/dev/ttyACM*` ordering.
- `O` (open) is refused with BELL unless an `S0`..`S8` was accepted since the last close, and `C` clears that state — the (re)open sequence is always `C`/`S6`/`O`.
- Defaults stream **only the ECU's own TX** (`canSnifferN_listenOurs` on, `canSnifferN_read` off, `canSnifferTxBus` None): a live bus shows zero foreign frames until `canSnifferN_read` is enabled in the tune. An ID inventory identical to the ECU's own TX schedule means the `read` flag is off, not that the bus is dead.

### USB Mass Storage SCSI (known Wireshark false-positive)

When sniffing the ECU's USB link, Wireshark flags the SCSI `Mode Sense(6)` (opcode 0x1a) replies as *"Malformed Packet: SCSI: length of contained item exceeds length of containing item."* This is **not** bad wire data. The reply is a valid but *short* Caching mode page (page code 0x08, `PageLength = 0x0a`) instead of the SBC-2 mandated 0x12; Wireshark's dissector decodes the full 20-byte caching-page layout, overruns the buffer, and raises the exception. Windows accepts the reply and the device works. The response is hardcoded in the ChibiOS-Contrib USB-MSD SCSI target (`os/hal/src/hal_usb_msd.c`, a submodule usually not checked out), used by `firmware/hw_layer/mass_storage/mass_storage_device.cpp`. Treat it as cosmetic unless a host actually rejects it.

### Console .ini resolution / cache ("no dialog on connect, dialog when opening .msq")

The rusEFI console resolves the TunerStudio `.ini` by the ECU's signature in this order
(`RealIniFileProvider.findAutomaticIni`): (1) `IniFileReader.INI_FILE_PATH` = `System.getProperty("ini_file_path", "..")` = the console's PARENT dir; (2) the current dir `.`; (3) the local cache `~/.rusEFI/ini_database/<hash>.ini` or a rusefi.com download; (4) TunerStudio's own cache `~/.efiAnalytics/TunerStudio/config/ecuDef/`. A stale `<board>.ini` left in the parent/home dir (e.g. `~/rusefi_m74_9.ini` from an older branch) is matched FIRST and shadows the freshly generated one — the classic symptom is a new TS dialog/menu showing when opening a `.msq` but missing on ECU connect. Fix: delete the stale `~/<board>.ini` + `~/.rusEFI/ini_database/*.ini` + `~/.efiAnalytics/TunerStudio/config/ecuDef/*<board>*.ini`, place the fresh `.ini` where the console looks, and reflash so the ECU reports the matching signature.

### CDC console and MSD share ONE composite USB device — SD mode switch can drop the console link

The USB serial console (CDC) and the SD-card USB mass storage are **interfaces on a single composite `USBD1` device**, not separate devices. The config descriptor is fixed at 3 interfaces — MSD IF0 + CDC-control IF1 + CDC-data IF2 (`firmware/hw_layer/ports/stm32/serial_over_usb/usbcfg.cpp`, `NUM_INTERFACES`/`DESCRIPTOR_SIZE`); MSD is always enumerated whenever `HAL_USE_USB_MSD` is built in. Switching the SD card between PC/MSD and ECU/logging does **not** re-enumerate USB — `attachMsdSdCard`/`deattachMsdSdCard` (`mass_storage_init.cpp`) only hot-swap LUN1's backing block device (real SD card ↔ null device `ND1`) on the already-running MSD controller.

Consequence (observed, `SdEcuPcCycleSandbox`): switching **PC/MSD → ECU** yanks the mounted mass-storage medium out from under the host. Windows' usbstor stack recovers by resetting/re-enumerating the whole composite device; the firmware then takes `USB_EVENT_RESET`/`SUSPEND`, whose handler calls `sduSuspendHookI(&SDU1)` (`usbcfg.cpp`), tearing down the CDC channel. The console link drops host-side (`write failed: wrote 0 but expected 11`, port closes) even though the SD switch itself succeeded firmware-side. So a console-driven SD-mode soak cannot span multiple cycles over one connection — either address it firmware-side (return SCSI "medium not present"/unit-attention for an orderly host eject instead of swapping to a dead LUN) or reconnect the host link after each switch.

**MSD thread wedge → periodic CDC disconnects (confirmed on hardware + USBPcap, 2026-07)**: if the host abandons a mass-storage command mid-data-phase (cancels its IN URB without sending a Bulk-Only Mass Storage Reset — Windows usbstor does exactly this), the MSD thread blocks forever: `lib_scsi` `data_read10` → `scsi_transport_transmit(_wait)` → `usbTransmit`/`usbTransmitWait`, which is `osalThreadSuspendS` with **no timeout** (`firmware/ChibiOS/os/hal/src/hal_usb.c`). The existing `m_botResetPending`/`transportAbandoned()` escape hatch only fires on the class-specific BOT reset request, which Windows does not send in this scenario. A wedged MSD thread never re-arms the bulk-OUT endpoint, so every subsequent CBW NAKs forever; usbstor then resets the whole composite device on a ~20 s timeout cycle, cancelling the CDC IRPs each time — the user-visible symptom is *recurring CDC console/TS disconnects*, with MSD as the hidden culprit. Diagnose with console `sdinfo`: `MSD: executing opcode 0x28 for <huge> ms` = wedged (diagnostics from `MassStorageController::printDiagnostics`). Wire-level signature (USBPcap): all-endpoint `USBD_STATUS_CANCELED` storms, a CBW submit whose IRP survives ~20 s then cancels, no CSW/STALL ever returned.

## MPU Guard Pages (ChibiOS PORT_ENABLE_GUARD_PAGES on F7)

Enabling guard pages is NOT just the two `chconf.h` defines — four coupled constraints, all learned the hard way (FOME hit every one; see docs/report.md 2026-08-05):

- **32-byte alignment of `__main_thread_stack_base__` is load-bearing.** ChibiOS `mpuSetRegionAddress`/`mpuConfigureRegion` write the address raw into MPU RBAR, whose bits [4:0] are the VALID/REGION selector fields — a misaligned base silently programs a *different region number*, so the guard lands nowhere useful and stale mappings persist. The ChibiOS `rules_stacks.ld` only `ALIGN(8)`s `.mstack`/`.pstack`, so alignment is inherited from the RAM region origin: this is why `_OpenBLT_Shared_Params_Size` in the F7/H7 linker scripts must be 32 (not 16) — bootloader builds offset `ram0` by that amount. `THD_WORKING_AREA` threads are safe (`PORT_WORKING_AREA_ALIGN` becomes 32 automatically).
- **The bootloader must clear the MPU before jumping to the app** (`__cpu_deinit` in `openblt_chibios.cpp`): it builds with the same `chconf.h`, so it enables guard pages too, and the app would fault before its own `port_init` runs.
- **Every fault handler must `mpuDisable()` first** (`MemManage_Handler_C`, and since #10160 also `HardFault_Handler_C`/`UsageFault_Handler_C` - see the escalation bullet below), else saving fault state double-faults into a silent lockup — masking the two failures above as a mystery hang.
- **Nothing may read a thread's `wabase` directly** — the first `PORT_GUARD_PAGE_SIZE` (32) bytes are no-access even to privileged code (`AP_NA_NA`); see `CountFreeStackSpace` in `eficonsole.cpp` (simulator port has no `PORT_GUARD_PAGE_SIZE`, hence the 0 fallback there).

Region assignment on F7: nocache = `MPU_REGION_6` (`mcuconf.h`), guard = `MPU_REGION_7` (`chconf.h`) — keep them distinct; the guard region is reprogrammed on every context switch (`__port_set_region`), so any other user of that region number is clobbered continuously.


## Microsecond Scheduler Invariant (TIM5/other OC timers)

`hwTimerCallback` in `microsecond_timer_stm32.cpp` **disables the compare notification (CC1IE) before** invoking the callback; `setHardwareSchedulerTimer()` -> `portSetHardwareSchedulerTimer()` (`pwmEnableChannelNotificationI`) is the **only** code that re-enables it. Therefore nothing in the scheduler path may early-return before the arm: a `hasFirmwareError()` gate there (removed 2026-08-11) silently killed the whole event scheduler (soft PWM, watchdog buddy, every scheduled event) on the first ISR after any `firmwareError()` - deterministic brick-until-reboot, WDT firing 2 s later. Engine safety after a fatal error is NOT supposed to come from stopping the scheduler: `firmwareErrorV()` calls `getLimpManager()->fatalError()` which cuts ignition/injection/ETB/trigger input, and `EtbController::setOutput()` gates on `allowElectronicThrottle()`. Bench-calibration failures (ETB TPS autocal) are `warning()`-level, not `firmwareError()`.

### Boot-time prime / soft-PWM drop: TIM5 first compare never fires (2026-12-07, OPEN - hardware-level, NOT a code bug)

**Symptom.** The priming pulse (and, by the same mechanism, every soft-PWM output scheduled at key-on) does NOT fire on the very first boot (power applied / firmware flash reset), but DOES fire on a subsequent power-cycle / re-ignition. User words: "power applied -> no pulse; turn off/on -> pulse fires. The pulse must fire from boot."

**Confirmed by temporary instrumentation (since removed).** At boot the chain is:
```
PRIME_SCHEDULE delayMs=600.0   <- PrimeController::onIgnitionStateChanged() ran and called getScheduler()->schedule()
PRIME_SCHEDULED=1              <- schedule() returned TRUE, task accepted into the queue
(no PRIME_ENTER)               <- onPrimeStart() never ran - the scheduled callback was dropped
```
So the task IS inserted into the queue and the compare is armed, but the callback never executes. `single_timer_executor.cpp:76-92` (`schedule` -> `onInserted` -> `scheduleTimerCallback`) is logically correct; `getTimeNowNt()` is `WrapAround62(TIM5->CNT)` (`efitime.cpp:19-21`), so `compare = (uint32_t)(getTimeNowNt() + 600ms)` is always `CNT + 2.4M` - the arm value is right.

**Ruled OUT by code (verified, not guessed):**
- `hwStarted == false` at schedule time: `initSingleTimerExecutorHardware()` runs at `hardware.cpp:301` (before `initRtc()` at `:305` and before the first slow callback), and `initMicrosecondTimer()` sets `hwStarted=true` (`microsecond_timer.cpp:293`).
- First CC1IE/NVIC arm broken: `initMicrosecondTimer()` calls `validateHardwareTimer()` (`microsecond_timer.cpp:271-288`), which schedules a 10 ms event, sleeps 12 ms and asserts it fired during a WFI sleep - the first arm works.
- RTC `setTimeNowUs()` ("Time is changed to ...") corrupts the tick: `getTimeNowNt()` is purely TIM5-CNT-derived and RTC-independent; `WrapAround62::update()` keeps the low 32 bits == TIM5 CNT always.
- SysTick-ISR slow callback vs `CriticalSectionLocker`/priority: the boot prime is actually scheduled from the MAIN THREAD (the first `PeriodicTask()` runs synchronously in `initPeriodicEvents()`), and `isLocked()` is true in both thread and ISR contexts (`chSysLock`/`chSysLockFromISR` both set `lock_cnt=1`). No `reentrantFlag`-stuck path.
- Late `initRtc()` -> backup-domain reset clears TIM5 clock/sleep-gate: m74_9 uses LSI (`mcuconf.h:109 STM32_RTCSEL_LSI`), so `hal_lld_rtc_fixup()` compiles to the WEAK no-op (`rtc_helper.cpp:32-34`); the `RCC->BDCR |= BDRST` body sits under `#if STM32_RTCSEL == LSE` (`stm32f4xx_rtc.cpp:33`) and `stm32f4xx_rtc.cpp` is NOT even compiled for AT32. The only real BDRST runs in `halInit()` (`hal_lld.c:60-64`) BEFORE `pwmStart()` - it cannot clear a not-yet-set bit.
- Any other late TIM5 disruptor: full grep of the boot path for `RCC->APB1ENR/APB1LPENR/APB1RSTR/BDCR` and `rccEnable/Disable/ResetTIM5` found NOTHING that writes TIM5's clock bits after `pwmStart()`.

TIM5 is genuinely 32-bit (`PMEN` set, `hal_pwm_lld.c:607-611`), so the TMR2 "missing PMEN" class does not apply.

**Conclusion.** The scheduler software is correct; there is no software clock-gate and no logic bug. The failure is a HARDWARE-level TIM5 CC1/compare/clock fault on the first boot (same undocumented-silicon family as the TMR2 saga - see the TMR2 sections). It is not confirmable from source.

**Master-merge verification (2026-12-07, git archaeology - the master merges did NOT regress the scheduler).** The user's suspicion was that recent merges from `master` broke the planner. Verified against git: `git merge-base HEAD origin/master` == `8bf90d9b30` == the tip of `origin/master` (master is fully merged - every master commit is an ancestor of HEAD). `single_timer_executor.cpp` and `hardware.cpp` are **byte-identical** to `origin/master` (0 lines of diff). The two merges (`56b4e1198d`, `883c2bb7f4`) brought master's scheduler cleanly; the only functional master change to the prime path is a guard *inside* `onPrimeStart()` (`isPrimeInjectionPulseSkipped() || !isInjectionEnabled || !allowInjection()`), which sits DOWNSTREAM of the lost callback and skips every boot (not just the first) - it cannot explain a callback that never runs. The non-master diffs in `microsecond_timer.cpp`/`microsecond_timer_stm32.cpp` are all m74_9-local: the `460fb51cbf` revert (restores master's scheduler), diagnostics, and a safety fix that REMOVES master's `hasFirmwareError()` early-return from `setHardwareSchedulerTimer()`. CAVEAT for future rebases: `origin/master` still contains that `hasFirmwareError()` gate (upstream PR #1964) - rebasing this port onto a newer master could silently reintroduce the brick-until-reboot behavior described at L940. No master change explains the boot-prime drop; the hardware-level conclusion stands.

**Decisive hardware evidence still needed.** At the moment the prime is overdue, read `SCHEDULER_TIMER_DEVICE->CNT` twice across a ~100 ms `chThdSleepMilliseconds` (a real WFI window) plus `RCC->APB1LPENR` bit 3 (`TIM5LPEN`) and `TIM5->DIER/CCR1/CCMR1/CCER`. A small `cnt` delta vs the expected ~400000 proves a sleep-gate; `TIM5LPEN==0` names it directly. The existing WDT dump (`microsecond_timer.cpp:136-169`) already reads CNT/DIER/SR/CR1/CCR1/CCMR1/CCER and `APB1ENR`, but OMITS `APB1LPENR`, and its trigger uses the (possibly gated) `nowNt` - so a sleep-gated TIM5 self-suppresses the watchdog (the blind spot that keeps this silent).

**Co-affected boot-time events** (same executor, so same drop): `watchDogBuddyCallback` (1 s self-reschedule), and every soft-PWM output (`pwm_generator_logic.cpp` `togglePwmState` -> `m_executor->schedule`) - fuel pump, ETB dither, idle valve/IAC, fan, tachometer, boost/VVT solenoids. NOT affected: the L9779 WDA feed (moved off TIM5 to free-running TMR7, 2026-08-31).

**Recommended fix (verified 2026-12-07, all three parts confined to `firmware/hw_layer/microsecond_timer/microsecond_timer.cpp`).** (1) Add `RCC->APB1LPENR` + `RCC_APB1LPENR_TIM5LPEN` (bit 3, confirmed present in the AT32 CMSIS header the build uses, same `#if defined(AT32F4XX) || defined(STM32F4XX) || defined(STM32F7XX)` branch as the existing `APB1ENR` read) to the WDT register dump. (2) Make the WDT inactivity trigger wall-clock-independent: replace `nowNt > lastSetTimerTimeNt + MS2NT(2000)` with `chVTTimeElapsedSinceX(lastSetTimerSystime) > TIME_MS2I(2000)` where `lastSetTimerSystime = chVTGetSystemTimeX()` is set in `setHardwareSchedulerTimer()` and `initMicrosecondTimer()`; this removes the blind spot where a gated TIM5 freezes both sides of the comparison and self-suppresses the watchdog. (3) Self-heal in the WDT freeze branch (thread context, idempotent, gated by `m_errorReported`): re-assert `rccEnableTIM5(true)` only on hard evidence (`tim5en==0 || tim5lpen==0 || cnt2==cnt1`). VERIFIED nuance: the LLD already calls `rccEnableTIM5(true)` at `pwmStart()` (`hal_pwm_lld.c:678`) and no firmware path clears the bit afterward, so a software sleep-gate is ruled out - the sleep-gate theory is only consistent as a HARDWARE one-shot fault on first boot. Therefore land parts (1)+(2) first to capture the decisive evidence (`tim5lpen`, `cnt` delta, `dier/ccr1`) on the failing boot, then pick the matching self-heal: gated clock -> `rccEnableTIM5(true)`; stale compare (`ccr1 <= cnt`, CNT advancing) -> `SCHEDULER_TIMER_DEVICE->EGR = STM32_TIM_EGR_CC1G`; dropped `CC1IE` -> `pwmEnableChannelNotificationI(&SCHEDULER_PWM_DEVICE, 0)` (respect the EGR-after-re-enable invariant at `microsecond_timer_stm32.cpp:36-44`).

## Spark/injection-vs-CKP latency: the <= 1-tooth scheduling lead is the structural bottleneck (2026-08-29 analysis)

Every engine command (dwell start `scheduleSparkEvent`, spark fire `scheduleEventsUntilNextTriggerTooth`, injection start `InjectionEvent::onTriggerTooth`) is converted angle->time at the tooth IMMEDIATELY before the event angle (`isPhaseInRange` = [currentPhase, nextPhase)). Lead = 0..1 tooth = 0..166 us @6000 rpm on 60-2. The software chain must fit inside that lead:

- EXTI fast IRQ timestamp (prio 0, ~2-3 us) -> handoff ISR (prio 4): decodeTriggerEvent (44 us avg, tails to ~1 ms measured on the car) + post-decode listeners (rpm/oneDegreeUs, spark logic, fuel, queue processing ~10-30 us) -> TIM5 executor (prio 3, 1-2 us entry).
- Typical chain ~65 us => worst-case 2.3 deg @6000 (event angle right after a tooth), average over random tooth alignment ~0.5 deg; a 1 ms tail = up to 36 deg late (event fires immediately at scheduling time, 6 teeth of backlog per ms tail).
- L9779 VRS conditioner adds a CONSTANT 0.43 deg (Tfilter = Tn/32 + Td_off ~4% T) - same for the stock ECU, not a differentiator.
- Injection END = start + PW in the TIME domain: a late start shifts the whole pulse; fuel MASS is computed one cycle earlier (720 deg pipeline) - an accel lag that is tuning, not scheduler.
- The stock ME17 fires edges from HARDWARE compare outputs of angle-clock timers (GTM): tooth IRQs only update the angle clock, outputs fire with ~1-5 us constant latency. rusEFI has no hardware output compare on this AT32 port - software chain + short lead IS the difference. ICU option B (TIM13 capture) does NOT fix this; it only shaves the 2-3 us timestamp jitter.

On-car measurement (all exists): `lockstats` after a hard pull prints `sched exec ... late>=10us maxLateUs`, per-kind lines (dwell/spark/overdwell/fuel), `triggerIsr`/`trgPreDecode`/`trgDecode`/`trgPostDecode` histograms, `triggerMaxDuration`/`maxEventCallbackDuration`. spark/fuel `late>=10us > 0` and `maxLateUs` in the hundreds of us = confirmed.

Proposed fix (IMPLEMENTED 2026-08-29 as the TMR2 angle clock, see the section below): convert the queued angle events to time ONE TOOTH EARLIER (lead 2 teeth = 333 us @6000) and fire them from a hardware compare. The prediction error over 12 deg is negligible: `oneDegreeUs` is a 90-deg moving average (`InstantRpmCalculator`), first-order accel lag at 4000 rpm/s over 12 deg ~= 0.003 deg. Still open: localize the 1 ms tails via trgDecode vs trgPostDecode (m74_9 gap-validation code vs spark/fuel listeners), and note the executor preempts the handoff (WDA feed ~100 us every ~105 ms) adding up to 100 us to the in-flight tooth.

### Hardware angle-clock firing: BLOCKED by the board pins (2026-08-29 analysis)

What it would take to fire spark/injection edges in hardware like the stock ME17 (GTM angle clock + compare outputs), and why it cannot work on the unmodified m74_9 board:

- Stock scheme: one angle-clock timer (ARR reloaded per tooth from the measured tooth duration) + OC compare channels per output; software preloads the compare values 1+ teeth ahead; edges fire in hardware with 1-5 us constant latency.
- m74_9 output pins (buzzed on the board): ignition IGN1..4 = PF12/PF13/PF14/PF15 (plain GPIOs to the L9779 pre-drivers), injectors IN1..4 = PE11/PE10/PE9/PE8. Timer AFs: PE9 = TIM1_CH1 and PE11 = TIM1_CH2 only; PE8/PE10 and ALL FOUR ignition pins have NO timer AF (F4 reference: PF12-15 = FSMC). So a classic angle-clock+OC scheme is IMPOSSIBLE for ignition and covers only 2 of 4 injectors on the stock board - the stock harness cannot be rewired.
- The only hardware path for arbitrary pins: a DMA->GPIO_BSRR "pattern player" driven by a per-tooth reloaded timer (2 DMA streams: GPIOF for coils, GPIOE for injectors; pattern buffers prepared one tooth ahead, double-buffered; the 60-2 gap = one long tick). Effort: a new driver (timer + DMA + GPIO), gap/accel handling, bench validation - weeks, high regression risk.
- CRITICAL: the DMA refill must still complete before the next tooth - the SAME lead constraint the software scheduler has. Hardware removes only the executor entry (1-2 us) + callback (2-5 us) + event quantization, ~5-10 us of the ~65 us typical chain. It does NOT remove the decode latency and does NOT relax the lead.
- Conclusion: the stock's advantage is ~90% the multi-tooth scheduling lead + its software preloading compares ahead, not the hardware edge itself. The software "schedule one tooth earlier" fix captures the same timing benefit at ~1/50th the effort/risk. Revisit the DMA scheme only if residual jitter (multispark, knock-window precision) still matters after the software fix + tail localization.

### Angle-clock: three dedicated APB1 timers (REFACTORED 2026-09-01); original single-timer design documented below

**CURRENT ARCHITECTURE (2026-09-29, single-timer consolidation - SUPERSEDES the 2026-09-01 three-timer layout):** ONE timer, one channel per event TYPE (see the 'Single 32-bit timer consolidation' section above for the implemented state). TMR2 (32-bit, PMEN, VectorB0, IRQ 28, prio 3): CC1=dwell, CC2=spark, CC3=injection open, CC4=injection close. TMR3/TMR4 are free; the TIM5 CC2 injection-close mini-queue is gone from this board's image. History below (2026-09-01 three-timer layout):** One timer per event type, one channel per cylinder (channel = cylinderIndex). Zero noChannel arm failures - each channel is always free (previous event fired 720 deg = ~150 ms ago). Zero TIM5 fallback with stale basis for the critical paths.
- **TMR2** (32-bit, VectorB0, IRQ 28, prio 3): dwell starts    [cyl 0..3 = ch 0..3]
- **TMR4** (16-bit, VectorB8, IRQ 30, prio 3): spark fires     [cyl 0..3 = ch 0..3]
- **TMR3** (16-bit, VectorB4, IRQ 29, prio 3): injection starts [cyl 0..3 = ch 0..3]

All three on APB1, same TIMCLK1 = 288 MHz, same PSC measured at init. rccEnableTIMx(**true**) - sleep-gate fix (lp=false clears APB1LPENR, stops counter in WFI). mcuconf.h: `STM32_TIM3_SUPPRESS_ISR TRUE`, `STM32_TIM4_SUPPRESS_ISR TRUE` so PWM/ICU LLDs don't claim VectorB4/B8; ICU TIM4 stays TRUE so LLD compiles (SENT=FALSE, icuStart never called). AngleBasedEvent.cylinderIndex (int8_t, -1=unknown) for O(1) cancel: `TriggerScheduler::cancel()` -> `angleClockCancelSpark(event->cylinderIndex)`. 16-bit timers degrade at < ~200 rpm (delay > 8 ms -> signed 16-bit check fails -> TIM5 fallback); no impact on normal operation 200..7000 rpm. Injection END stays TIM5 time-based (startTime + PW).

**FINAL ARCHITECTURE (2026-09-01, all bugs fixed, car validated at 6000 rpm):** Event scheduling chain in `mainTriggerCallback` (ordered by elapsed time from tooth edge):
- **~8 µs elapsed**: `scheduleEventsUntilNextTriggerTooth` - flushes angle queue, arms spark from previous cycle on TMR4 or TIM5 (current + early window). This runs FIRST to minimize arm elapsed time.
- **~13 µs elapsed**: `handleFuel` - injection arm on TMR3 via `angleClockArmInjection` (scheduleEarly or scheduleNow).
- **~33 µs elapsed**: `scheduleDwellEarlyIfDue` - arms dwell on TMR2 via `angleClockArmDwell`; queues spark to angle queue (for the pre-arm no-op path).
- **~250 µs elapsed (scheduling teeth only)**: `onTriggerEventSparkLogic` - TIM5 fallback for any missed dwell; `angleClockRefresh` re-anchors all armed channels.

**Physical event ISR chain:** TMR2 fires dwell -> `turnSparkPinHighStartCharging` -> coil ON + **`angleClockArmSparkFromNow(cyl, nowNt, sparkDwell_nt)`** (re-arms TMR4 from actual charge moment) + overdwell rescue on TIM5. TMR4 fires spark -> coil discharge -> spark. TMR3 fires inj open -> `turnInjectionPinHigh` -> injector opens + **`scheduleInjectionCloseHW(cyl, nowNt, PW_nt)`** (arms TIM5 CC2 32-bit mini-queue). TIM5 CC2 ISR (`hwInjectionCloseCallback`) -> finds due slot -> `turnInjectionPinLow` -> injector closes + `update()`. (Note: `angleClockArmInjectionFromNow` for CLOSE was tried and reverted - TMR3 is 16-bit and fails for PW > 8ms; injection close is always on TIM5 CC2.)

**trgPostDecode 50-100 µs scheduling teeth**: Arms happen in first 8-33 µs. The remaining 50-87 µs is post-processing that does NOT affect physical timing - TMR2/3/4 are already armed. **IMPLEMENTED (2026-09-01 night 10):** angle queue spark path eliminated under EFI_ANGLE_CLOCK - savings ~18 µs on scheduling teeth (87->69 µs), also eliminates the no-op TMR4 pre-fires. Changes: `scheduleSparkEvent` no longer calls `scheduleOrQueue` under `EFI_ANGLE_CLOCK` (spark is never queued); `scheduleEventsUntilNextTriggerTooth` no longer has an `EFI_ANGLE_CLOCK` block arming TMR4 from the queue (only VVT/AuxActor events remain in the angle queue). With the angle queue empty for spark, `sparkFiredNoOpBeforeDwell` is now dead code under EFI_ANGLE_CLOCK (it is harmless but can be cleaned up in a future pass).
**trgPostDecode scheduling-tooth budget (car data 2026-09-01, three-timer build, 800-6000 rpm):** Scheduling teeth = ~6-7% of all teeth (4 scheduling windows per 58-tooth 60-2 revolution). The 50-100 µs bucket in lockstats tracks scheduling teeth exactly: at 800 rpm idle `trgPostDecode 50-100=~8%` matches 4/58*2=~6.7%. On scheduling teeth the arms complete at 8-33 µs; the remaining 50-87 µs is analytically composed of: `scheduleEventsUntilNextTriggerTooth` (flush empty queue) ~5 µs, `handleFuel x4 cylinders` (isPhaseInRange + TMR3 arm) ~20 µs, `scheduleDwellEarlyIfDue` + `scheduleSparkEvent` (TMR2 arm + `scheduleOrQueue` lock) ~35 µs, `onTriggerEventSparkLogic` (TIM5 fallback checks) ~10 µs, `angleClockRefresh` (4-channel re-anchor) ~10 µs, other ~7 µs. `immediate=N` counter in lockstats (events past-due at refresh) is driven by this 87 µs gap: at 7000 rpm the refresh runs after 87 µs of a 147 µs tooth, so some CCRs have already matched. Non-scheduling teeth stay <50 µs.
**injCC2 `scheduled/fired` startup gap (normal transient):** At engine start `injCC2 scheduled > fired` by up to ~50 is normal. The CC2 ISR fires one close at a time; at cranking multiple cylinders open faster than CC2 drains them. Gap converges to `scheduled==fired` within a few seconds of stable running. `scheduled - fired` at the snapshot instant = pending closes in the queue (max 4 in sequential steady-state). A monotonically GROWING gap is the `pendingCount` bug (slot overwrite) that was fixed 2026-09-01 - overwriting a slot lost the old close, `overlappingCounter` stuck at 1, injector stayed open, `update()` never called, cylinder stopped injecting.
**MAP does not bottleneck fuel scheduling:** MAP is sampled by the fast ADC at ~6 kHz. Fuel mass (`InjectorModelBase::getInjectionDuration`) is recomputed in `periodicFastCallback` at 200 Hz using `mapAveraged` from the 20 Hz slow loop - a one-engine-cycle-ahead pipeline (720 deg lag). This is normal for all speed-density ECUs. `onTriggerTooth` uses the pre-computed PW without any MAP re-read; MAP measurement cannot delay any tooth callback.
**Causality clarification (the window-vs-injection overlap question):** the averaging window of cylinder N and that same cylinder's injection DO overlap in time (the window sits at ~samplingAngle during N's intake, the injector fires around the same region) - but the fuel for THAT injection is never computed from the window being collected right then: `periodicFastCallback` (200 Hz, engine2.cpp getInjectionMass -> getInjectionDuration) reads the LAST COMPLETED window; the currently-collecting window only feeds the NEXT recalculation. So speed-density is predictive-by-one-window/one-cycle; the air of the current intake is by definition measured only after it exists. Transients are handled by TPS-AE and wall fuel, not by the window. For the shared-plenum 21129 all four windows measure nearly the same pressure, so which cylinder's window is 'last' is immaterial (the MapFast/MapFast2 even/odd rotation matters only for dual-bank/ITB).

**`angleClockArmSparkFromNow` / `angleClockArmInjectionFromNow`**: both use `targetAngle=780.0f` as a sentinel (> cycleDeg(720)+MAX_LEAD_DEG(30)=750) - the per-tooth refresh always skips these channels (remainingAngle(780) = 780-currentPhase > 60 > MAX_LEAD_DEG for any currentPhase in [0,720)). This prevents the refresh from re-anchoring time-domain (not angle-domain) CCRs.

**ROOT CAUSE of the old single-pool failure**: at a scheduling tooth up to 3 events arm simultaneously (dwell + spark + injection for the same cylinder) while 1-2 channels from the previous tooth are still armed -> noChannel -> TIM5 fallback with stale cranking basis -> spark fires ms late -> overdwell rescue (2.5x dwell = 7.5 ms) beats spark -> C935x. Measured: overdwell n=50 (~90% sparks stolen), immediate=222/447 (50% events past-due at refresh). Fixed by fixed channel assignment.
**HIGH-RPM DWELL ARM FAIL (2026-09-01, fixed):** above ~4000 rpm, all dwell arms fail: lateArm=ALL. Root cause: angleClockArmDwell was called at the END of onTriggerEventSparkLogic (~250 us elapsed since the tooth edge). At 7000 rpm the 6 deg early window = 143 us < 250 us elapsed -> tick already past -> fails. Fixed by scheduleDwellEarlyIfDue() called at the BEGINNING of mainTriggerCallback (~30 us elapsed), same timing as the spark arm in scheduleEventsUntilNextTriggerTooth. At 7000 rpm: margin = 571 - 120 = 451 ticks >> ARM_MARGIN.
**DWELL lateArm TAXONOMY (2026-09-03 session, analyzed):** `angclk dwell fired=25412 lateArm=36299 spark fired=61711 lateArm=0 inj fired=49353 lateArm=284` over 20 min of driving (avg ~1550 rpm, peaks 3452+). Durable facts: (1) `sched dwell n` == `angclk dwell lateArm` EXACTLY - every failed TMR2 arm produces exactly one TIM5 "dwell" fallback event (`engine->scheduler.schedule("dwell", ..., chargeTime)` in scheduleSparkEvent); same 1:1 for inj (`sched fuel n=284` == inj lateArm). (2) angleClockArmDwell fails in exactly 2 places: armGuard (basis <= 0, or target > MAX_LEAD_DEG=30 = stale phase) and the tick-past check `(int32_t)(atTick - TMR2->CNT) < ARM_MARGIN_TICKS(4us)` - the second one is the only dwell-specific, rpm-dependent mechanism: it fails when the handoff elapsed time exceeds the remaining lead. (3) WHY INJ IS IMMUNE: InjectionEvent::onTriggerTooth arms BOTH windows (early [next,nextNext) AND current [current,next)) in ONE call at ~13 us elapsed -> tick-past essentially never fails. Dwell splits them: early window in scheduleDwellEarlyIfDue (~30-60 us elapsed, remaining 6-12 deg -> cannot fail below ~7000 rpm), current window in onTriggerEventSparkLogic AFTER engineModules.apply_all (~100-250 us elapsed, remaining 0-6 deg -> fails fraction ~= elapsed/6deg: ~0-10% at 800 rpm, 25-60% at 2500, 35-85% at 3450). (4) The current window is only REACHED when the early window arm at tooth T-1 was skipped (early window at T-1 covers exactly [currentPhase(T), nextPhase(T))): rpm==0 storm-flap teeth (the rpm==0 early return in mainTriggerCallback sits BEFORE scheduleDwellEarlyIfDue), first cycle after (re)sync, schedule not ready / NaN dwell. The nextNextPhase==nextPhase guard does NOT fire on m74_9 (findNextTriggerToothAngle skips RiseOnly duplicates + caller uses +2). (5) Session trend matches: 18:54 snapshot (3 h mixed incl. idle) 21% lateArm vs 19:14 snapshot (20 min drive) 59%. (6) Engine HEALTHY despite 59%: TIM5 fallback chargeTime = edgeTs + angleOffset x oneDegreeUs (0-6 deg lead), spark is always re-armed from the actual charge moment (angleClockArmSparkFromNow -> spark lateArm=0), zero C935x/C9002/C9012, single C9009 false positive (charged=0 bail=no). The loss is precision (2-tooth lead -> 0-1 tooth lead + executor lateness, 67% of TIM5 dwells >=10us late, max 118 us) = the old FALSE-build behavior for those events. FIXED (2026-09-03, commit 51637606bd4 + 3d9a8fafa91): (a) scheduleDwellEarlyIfDue moved BEFORE the rpm==0 gate in mainTriggerCallback (right after angleClockOnTooth); getCachedRpm() called twice (cheap field read). Under EFI_ANGLE_CLOCK, scheduleSparkEvent has UNUSED(rpm)/UNUSED(dwellMs) so passing rpm==0 on flap teeth is safe. (b) Current-window [currentPhase, nextPhase) was added to scheduleDwellEarlyIfDue in commit 51637606bd4, then REMOVED in commit 3d9a8fafa91: scheduleDwellEarlyIfDue runs on ALL teeth including storm noise teeth (8400+/sec vs 2300/sec normal); the current-window check matched noise teeth with P=3.3% causing false arms -> TMR2 fires early -> spark fires -> prepareCylinderIgnitionSchedule clears dwellStartArmed=false -> real scheduling tooth re-arms -> double scheduling -> 2x lateArm rate (measured: fired+lateArm=17956 / 233s = 77/s vs expected 38.3/s at 1150 rpm = exactly 2x). Current window stays ONLY in onTriggerEventSparkLogic (protected by rpm==0 gate = only real teeth). With fix A alone, flap teeth get the early arm -> dwellStartArmed=true at next tooth -> onTriggerEventSparkLogic's current-window is already blocked. Expected result: dwell lateArm ~=0 in stable running (confirmed: snapshots 3-8 all show 0%); storm period shows reduced (not zero) lateArm from decode-stall failures and isReady=false fallbacks. lockstats counter reset: angleClockResetStats() called at END of each lockstats command -> each snapshot = delta since previous lockstats call. Dwell charging time: fully accounted for - dwellAngle = sparkAngle - dwellAngleDuration, where dwellAngleDuration = getDwell_ms() / oneDegreeUs. getDwell() uses dwellTable (ms vs RPM). Spark late at high RPM: with lateArm, TIM5 executor fires up to maxLateUs late (observed 118 us = 2.44 deg at 3000 rpm); with 0% lateArm (TMR2 hardware compare), spark fires with no executor latency.
**DWELL lateArm fired->0 (2026-09-19, INSTRUMENTED):** a NEW signature distinct from the 2026-09-03 59% steady-state issue: `dwell fired=20380 lateArm=0 -> 13594/16198 -> 0/24364` over ~8 min (spark fired == dwell fired + dwell lateArm throughout, so the engine runs; only the TMR2 dwell arm degrades to 100% TIM5 fallback; a 6424 rpm excursion at 13:24:08 sat between snapshots 1 and 2). Discriminator that rules OUT hardware: the SECOND lockstats line was identical across all three snapshots - psc=71 (correct), nvic T2/T4/T3=3 (correct), maxLateUs=71/69/79 us (NOT ~2^32 -> no race/wrap), initRate=40001/40006 (0.0125% measurement skew; a real TMR2 clock drift would surface as maxLateUs growth, which is absent). Since spark/inj share s_ticksPerDegree/s_currentPhase and stay healthy (spark lateArm=0, inj lateArm~1%), a dwell fired=0 is dwell-specific LOGIC (wrong window/phase or caller-vs-angle-clock phase divergence), NOT a timer/priority/clock/race issue. INSTRUMENTED (commit 60be3511d4a): s_lateArmDwell split into s_lateArmDwellGuard + s_lateArmDwellTickPast, plus a DwellArmRefusal snapshot (branch 0=no basis/1=stale phase/2=tick-past, window 0=early/1=current, cyl, target/caller/current phase, cycleDeg, ticksPerDegree, remaining, atTick, CNT); lockstats now prints `angclk dwell lateArm split: guard=%u tickPast=%u` and `angclk dwell refusal branch=... win=... cyl=... target=... callerPh=.../... curPh=... cycle=... tpd=... rem=... atTick=... cnt=... tot=...`. Next car lockstats names the exact branch and the phase divergence for a targeted fix.
**DWELL lateArm ROOT CAUSE FOUND (2026-09-20): TMR2 counts ~140000x too slow at runtime.** The 09-19 split telemetry resolved it: every refusal is branch=2 (tick-past), guard=0, phase healthy (curPh==callerPh), but the refusal snapshot's cnt (TMR2->CNT) advances only ~28-40 Hz while atTick (NT-derived) advances at 4 MHz (cnt 15403->24203->59012 over 308/875 s vs atTick +1.23e9/308 s). So the dwell timer TMR2 crawls ~140000x below 4 MHz at runtime while TIM5/TMR3/TMR4 run 4 MHz; atTick is always 10-15 min ahead of the slow counter -> int32 wrap -> tick-past fails -> TIM5 fallback -> random no-load misfire (timer intermittently freezes 100% lateArm / recovers 0%). Only dwell is affected because only it computes an absolute 32-bit tick from NT and compares against TMR2->CNT (spark is "from now" 16-bit, injection 16-bit both-windows). Root cause is a TMR2-specific clock gate (same class as the APB1LPENR sleep-gate saga) despite rccEnableTIM2(true) - either the flashed build predates the fix or APB1ENR/APB1LPENR TIM2 bits are cleared at runtime. ADDED angleClockTimerDiag() (lockstats 'tim2clk' line: EN/LPEN/CEN/PSC bits + TIM2->CNT vs NT over 100 ms) to name the gate on the next dump. BINARY + SOURCE CHECK (2026-09-20): the fix IS in the flashed image (initAngleClock inlined into main, `orr #1` on APB1LPENR=0x60 for TIM2LPEN, not `bic`), and NO source path clears TIM2's clock or reconfigures the APB1 timer bus after boot - the only rccEnableTIM2/3/4 call sites are angle_clock.cpp (all lp=true), TIM2 is unused by PWM/GPT/ICU (mcuconf FALSE), nothing writes TIM2->CR1/PSC/SMCR (SMCR never written; l9779.cpp only reads TIM2 for pins), the rccEnableTIM2(FALSE) hits live in ChibiOS-Contrib (hal_qei/timcap/eicu) which is NOT built (CHIBIOS=ChibiOS fork, its LLDs all lp=true), and the only runtime RCC->CFGR write (m74_9AdcDivTest, bits[18:16]=ADC divider) does not touch PPRE1[12:10]. So the TMR2 slowdown is NOT in this tree - it is CRM/hardware-level clock gating or peripheral-state corruption outside the source; the tim2clk line (EN/LPEN/CEN/PSC + T2d vs NTd over 100 ms) is the discriminator.
**TMR2 sleep-gate CONFIRMED + counter reverses (2026-09-20 18:41-19:00 car session):** the tim2clk discriminator ran. Every snapshot shows EN=1 LPEN=1 CEN=1 PSC=71 (so no source clear - the RCC layout is confirmed correct, APB1LPENR@0x60 TIM2LPEN=bit0), yet T2d over the 100 ms sleep is ~3600-5500 (40-55 kHz) vs NTd ~=400000 (4 MHz) - TMR2 is gated in WFI sleep despite LPEN=1. Two more findings: (1) one snapshot (18:46:09) showed T2d=0xFFFF172D=-59603 - the 32-bit counter REVERSED ~60k ticks in 100 ms (a reset/discontinuity, not a clean prescaler error); (2) the refusal cnt is non-monotonic (52967 -> 12873 -> 50532) - TMR2->CNT resets periodically, not a slow continuous crawl. Dwell failure mechanism: atTick (NT domain, 4 MHz) grows while cnt stays small; once atTick-cnt > 2^31 (~537 s = ~9 min) the int32 comparison wraps negative -> every arm is tick-past -> matches the timeline (lateArm=0 for ~10 min, then ~50% -> 100% -> 20%). Only dwell is exposed (absolute 32-bit tick vs CNT); spark/inj are 16-bit "from now" (immune). ADDED (this session): angleClockTimerDiag() now also dumps SMCR/CR2/APB1RSTR and measures TIM2->CNT over BOTH a 100 ms sleep AND a 100 ms busy-wait - the next lockstats decides sleep-gate (sleep T2d << busy T2d) vs always-slow clock (both low). Fix candidates once confirmed: (a) relocate dwell to TIM5 CC3 (shares the non-sleep-gated NT counter; the CC2 injection-close mini-queue already lives there); (b) prevent WFI while the engine runs.
**TMR2 sleep-gate REFUTED - ~68 kHz even awake (2026-09-20 21:11-21:26 car session):** the busy-wait probe (CPU NEVER in WFI) is decisive: busy T2d = 6787 (== ~68 kHz) in three snapshots while NTd = 400000 (4 MHz), so TMR2 counts ~59x slow EVEN WHEN AWAKE - the WFI sleep-gate theory is WRONG. Sleep T2d (3109-5900) is below busy T2d, so sleep adds a second smaller penalty on top of the base crawl. getTimeNowLowerNt() == TIM5->CNT (microsecond_timer_stm32.cpp), so the busy-wait is a real register spin. Two more facts: busy T2d is EXACTLY 6787 three times (deterministic to the tick, no clean 6787/400000 divisor - unexplained), and one snapshot (21:26:45) showed busy T2d = -58662 (counter reversed MID-busy-wait). No CRM timer mux exists: AT32 MISC1 (0xA0) has only HICKDIV/HICK_TO_USB/HICK_TO_SCLK/CLKOUTx DIV - AT32_TMRCLK1 = PCLK1x2 for TMR2/3/4/5/6/7/12/13/14, same for all. TMR3/TMR4 (16-bit) and TIM5 (32-bit) run 4 MHz with the same initTimerRegs() config, so it is not a shared config bug. Conclusion: TMR2's clock degrades at runtime (4 MHz at boot -> ~68 kHz later) by a TMR2-specific hardware/CRM mechanism that is NOT sleep gating, NOT a mux, NOT a firmware write; the counter also resets. TMR2 is UNUSABLE as the dwell angle clock. FIX DIRECTION (not implemented): relocate dwell off TMR2 onto TIM5 CC3/CC4 (TIM5 IS the NT domain, 4 MHz, unaffected; injection-close already on CC2; dwell then uses atTick==NT directly so the int32 tick-past wrap cannot happen). ADDED (this session): angleClockTimerDiag() dumps ARR/DIER/CCER to test the ARR-corruption hypothesis (a small ARR would explain the counter resets).
**TMR2 slow-clock is NOT a code bug - exhaustive audit (2026-09-20):** challenged the "hardware mechanism" conclusion by auditing every write path that could slow TMR2 at runtime. All ruled out: (1) no runtime TIM2 register write (only initAngleClock at boot touches CR1/PSC/SMCR/ARR/CNT; arm/refresh write only SR/DIER/CCR; l9779.cpp only READS TIM2/TIM5/TMR7); (2) no runtime CRM write that touches timers - m74_9AdcDivTest writes only ADC divider [18:16] and restores, and osc_detector.cpp (OscDetector/reprogramPll) is DEAD CODE on m74_9 because board.h defines STM32_HSECLK=8000000 so ENABLE_AUTO_DETECT_HSE stays undefined (whole body inside #if ENABLE_AUTO_DETECT_HSE); (3) no timer clock mux (AT32 MISC1 0xA0 has no timer bits; AT32_TMRCLK1 = PCLK1x2 for all APB1 timers); (4) DBGMCU freeze at 0xE0042000 inert (freeze-on-halt only, no debugger on car, and TMR3/TMR4 carry the same freeze bits yet run 4 MHz); (5) TIM2 unused by GPT/PWM/ICU (mcuconf FALSE); (6) fork stm32_clock_init runs once at boot with correct APB1 (TIM5 4 MHz / USB 48 MHz / CAN / ADC all correct). CONCLUSION: the 4 MHz -> ~68 kHz TMR2 degradation is not produced by rusEFI or ChibiOS source - it is either an AT32F435 silicon/CRM errata (errata sheet, separate from the datasheet feature list, not in-tree) or analog/power-domain peripheral corruption (L9779 SBC is the board regulator with documented VDD5_OV/V3V3_UV reset events; the counter resets/reversals are consistent with that). FIX (robust regardless): relocate dwell off TMR2 onto TIM5 CC3/CC4 (NT domain, 4 MHz, unaffected; atTick == NT with s_dwell_off == 0 removes the int32 drift class).
**ERRATA CHECKED - no TMR2 clock item (2026-09-20):** the errata sheet (at32ferrata.txt, ES0003, v2.0.16, 2026-04-14) has no timer-clock limitation. TMR section = 3 items only (DMA request clear [fixed], encoder-mode overflow [fixed], brake input invalid when TMREN=0 [open]); PWC section = 8 Deepsleep/standby/LDO/VBAT items (m74_9 only enters SLEEP/WFI, never Deepsleep - SLEEPDEEP never set); the ERTC item (APB1 held ~4 ERTC clocks during register writes) stalls DMA, not the timer counter. So neither datasheet nor errata nor source explains the 4 MHz -> ~68 kHz TMR2 degradation - an undocumented silicon behavior (or a board-specific L9779 power-domain effect) is the remaining candidate. Next data point (already built): tim2clk ARR dump (small ARR = register corruption; ARR=0xFFFFFFFF = slow clock).
**ROOT CAUSE FOUND + FIXED - missing PMEN bit made TMR2 16-bit (2026-09-20, RETRACTS the hardware/errata conclusion):** the ARR dump read `ARR=0000FFFF` (not 0xFFFFFFFF), so the counter wrapped at 65536 (16.384 ms), not 2^32. This corrects the whole part-4/5/6 "slow clock / hardware" theory - TMR2 was ALWAYS running 4 MHz; the "busy T2d ~6787" = 400000 mod 65536 = 6784, the "reversal" = a mid-measurement wrap, and the refusal cnt < 65536. ROOT CAUSE is a code bug: the AT32F435 TMR2/TMR5 are 32-bit only when PMEN (CTRL1/CR1 bit 10, "plus mode enable") is set; the fork's STM32F4-derived TIM_CR1 defines stop at CKD (bits 9:8) so bit 10 has no name, and initTimerRegs() set CR1 = CEN without PMEN -> TMR2 ran 16-bit (PR/CNT/CCR truncate, ARR=0xFFFF). The ChibiOS-Contrib PWM LLD sets it (`if (pwmp->has_plus_mode) tmr->CTRL1 = AT32_TMR_CTRL1_PMEN;` before the PR write). ACCUMULATIVE because dwell arms an absolute 32-bit NT tick; with the 65536 wrap, atTick - CNT exceeds 2^31 after ~537 s (~9 min) -> int32 wraps negative -> tick-past -> matches the "works ~10 min then degrades" timeline. FIX (firmware/hw_layer/angle_clock/angle_clock.cpp): added `#define STM32_TIM_CR1_PMEN (1U<<10)` and set it for DWELL_TIMER in initTimerRegs() BEFORE the ARR write, and keep it set across the PSC re-program stop/start in initAngleClock (CR1=0 there would drop it). TMR3/TMR4 stay 16-bit. Car check: tim2clk must now read ARR=FFFFFFFF and busy T2d ~400000. **CAR-CONFIRMED 2026-09-20 (22:29-22:44): ARR=FFFFFFFF, busy T2d=399993 / sleep T2d=398858 (== NTd ~400000 in both), and dwell lateArm=0 for the whole session - including at atTick=3.42e9, past the 2^31 wrap point where the old build began the ~9-min tick-past onset (lateArm=5 there, refusal rem=0.1 deg = a genuine tooth-edge handoff, not the wrap). The fix is validated; the residual C9009 warnings are the known rpm-flap false positives (charged=0 bail=no), unrelated to dwell.**
**C9353 ORDERING BUG (2026-09-01, fixed):** when dwell falls back to TIM5 (arm failed), TMR4 spark fires at its CCR before TIM5 dwell executes. sparkFiredSinceCharge=true (from prev cycle) -> spark no-op. TIM5 dwell fires -> rescue armed -> no TMR4 event remains -> C9353. Fix: fireSparkAndPrepareNextSchedule records the no-op as sparkFiredNoOpBeforeDwell=true; turnSparkPinHighStartCharging detects this and re-arms the spark on TIM5 at sparkDwell from actual charge start.
**PSC ROUNDING BUG (2026-09-01, fixed - car stopped starting):** initRate=40000/40003: (72*40000/40003)-1 = 71.997 -> integer truncation -> 70. With PSC=70, TMR2 runs 1.4% faster than TIM5; offset drifts 56k ticks/s; after ~10ms all arm checks fail -> all events on TIM5 stale-basis -> poor/no combustion (psc=70 confirmed in lockstats). Fix: round-half-up formula (72*ac + nt/2)/nt - 1. For 40000/40003 = 71. Correct. TMR2/3/4 share APB1 TIMCLK1 with TIM5 -> with same PSC the rates are identical; measurement noise was rounding DOWN one step.
**scheduleEventsUntilNextTriggerTooth MOVED EARLY (2026-09-01): spark queue is now flushed at ~8 us elapsed (BEFORE scheduleDwellEarlyIfDue, first call in the tooth body) instead of ~55 us (after handleFuel). At 8 us elapsed the TMR4 arm success threshold is remaining > 0.5 deg at 7000 rpm (vs > 2.3 deg originally). Both early-window and current-window sparks now get TMR4 arm attempts: current-tooth window sparks (previously always TIM5 via scheduleByAngle) now try angleClockArmSpark first and fall back to TIM5 only for events right at the tooth edge (< 0.5 deg remaining). This nearly eliminates sched_spark > 0 (rough running) across all rpm. Safety: scheduleEventsUntilNextTriggerTooth processes the angle queue from previous teeth; scheduleDwellEarlyIfDue (called after) adds the current cycle's spark for future processing.
**sparksRemaining check removed from wasNoOp re-arm (2026-09-01, fixed - stall with multispark):** the old `if (wasNoOp && sparksRemaining == 0)` gate blocked the re-arm when multispark was enabled (sparksRemaining > 0 at charge time). Rescue won -> C9353 -> stall every time a current-window spark went to TIM5 with multispark. Fix: removed the sparksRemaining gate; fireSparkAndPrepareNextSchedule handles sparksRemaining internally.
**TIM5 CC2 injection-close mini-queue (Option B, implemented 2026-09-01):** NT ticks == TIM5->CNT (1:1, same 4 MHz APB1 counter). CCR2 = (uint32_t)fireAt_NT directly - no offset conversion. CC2 callback (`hwInjectionCloseCallback`) plugged into existing pwm_lld_serve_interrupt dispatch (was nullptr). 4-slot mini-queue (one per cylinder). scheduleInjectionCloseHW(cyl, nowNt, delayNt, action) called from turnInjectionPinHigh at actual open moment. rearmCC2() finds earliest pending slot, sets CCR2, enables CC2IE, uses EGR CC2G if past-due (same pattern as CC1G in executor). No race (no pre-schedule in onTriggerTooth for sequential), no 8ms overflow (32-bit), PW accuracy ~1 us. timerConfig CC1=hwTimerCallback + CC2=hwInjectionCloseCallback; CCMR1 sets OC2M=1 (software comparator, no pin). timerConfig changed from constexpr to const (cross-TU function pointer). **2026-09-23 +1 SHIFT SIDE EFFECT (race fixed, commit 45ff67e1df4's ladder): TMR3 open ISR became prio 4, ABOVE the prio-5 CC2 ISR, breaking the old 'all injection ISRs at one priority, no lock' invariant - the open ISR could preempt the CC2 dispatcher mid rearmCC2/slot update. Fix: hwInjectionCloseCallback now holds CriticalSectionLocker (BASEPRI 3 masks the prio-4 open ISR); scheduleInjectionCloseHW stays lock-free (its callers are prio 4 or the already-locked executor); cancelInjectionCloseHW takes its own section (no caller yet, any-context-proof).**
**`angleClockArmInjectionFromNow` UNUSABLE for injection CLOSE (2026-09-01, reverted):** TMR3 is 16-bit (wraps at 16.384ms). The arm check `(int16_t)(PW_ticks)` fails for PW > 8ms (half counter period) since (int16_t) interprets values > 32767 as negative -> arm always fails -> injectors broken. Spark works because sparkDwell < 8ms always. Injection PW can be 2-15ms -> fails at medium load. Future: would need a 32-bit timer. The injection close stays on TIM5 (timing error ~20 us = 0.4 deg at 7000 rpm, mass unaffected).
**INJECTION DOUBLE-FIRE RACE (2026-09-01, fixed - engine ran badly):** angleClockArmInjectionFromNow pre-scheduled TIM5 END in onTriggerTooth AND also armed TMR3 close in turnInjectionPinHigh. When the injection was past-due (immediate-fire via refresh), TIM5 fired the END before TMR3 fired the START -> turnInjectionPinHigh opened the injector AGAIN -> double open-close = double injection. Measured: inj fired ≈ 2x dwell, engine rich, stall. Fix: remove TIM5 END pre-scheduling for sequential mode under EFI_ANGLE_CLOCK. END is ONLY armed from turnInjectionPinHigh at actual open moment. Key rule: never pre-schedule an event on TIM5 when its action will also be re-armed from inside a TMR ISR. Priority note: at the time TIM5 and TMR ISRs were co-equal (3); since the 2026-09-23 +1 shift TMR3 (4) PREEMPTS TIM5 (5), which is what forced the CC2-queue critical section described in the bullet above.
**wasNoOp root cause and final fix (2026-09-01): angle-queue TMR4 spark fired before TMR2 dwell during rapid acceleration.** Root cause: at tooth T-1 the dwell CCR was set with a low-rpm basis (large delay); at tooth T+k the spark was armed with a high-rpm basis (small delay); TMR4 fired first. The "only earlier" refresh skip (remaining > MAX_LEAD_DEG when rpm jumped) prevented the dwell CCR from being re-anchored. Fix: new `angleClockArmSparkFromNow(cyl, nowNt, delayNt, action)` called from `turnSparkPinHighStartCharging` AFTER the coil starts charging. It cancels any stale angle-queue TMR4 arm, cancels any TIM5 fallback, and re-arms TMR4 at `nowNt + sparkDwell_nt` - guaranteeing coil-charged-before-fire at any rpm. Sentinel `targetAngle=780.0f` (> cycleDeg+MAX_LEAD_DEG=750) makes the refresh always skip this channel. Result: sched_spark=0, dwell==spark, overdwell=0 at ALL rpm including 6000+. **RETRACTED (2026-09-01 21:55 car session): sparkFiredNoOpBeforeDwell must NOT be removed until the angle queue spark path is fully eliminated from `scheduleDwellEarlyIfDue`.** While `scheduleOrQueue` still arms TMR4 from the angle queue, there remains a scenario on rapid deceleration where the angle-prediction tick is BEFORE the current CNT (the predicted spark time has passed) -> TMR4 fires immediately as a no-op (coil uncharged) -> dwell fires later -> no spark pending -> coil overcharge -> C9353. Without the re-arm in `sparkFiredNoOpBeforeDwell`, the rescue fires at 2.5x dwell and the engine misfires. The 21:55 session confirmed this: removing sparkFiredNoOpBeforeDwell caused high inj lateArm, engine ran poorly, stalled. The mechanism stays until the angle queue is genuinely empty under EFI_ANGLE_CLOCK.
**scheduleDwellEarlyIfDue SPARK OMISSION (2026-09-01, fixed - car stopped starting):** old code armed TMR2 and set dwellStartArmed=true WITHOUT calling scheduleSparkEvent. onTriggerEventSparkLogic saw dwellStartArmed=true -> skip entire cylinder. Spark NEVER queued -> TMR4 NEVER armed -> dwell fired, spark=0, rescue fired, C9352/C9353, engine dead. Fix: scheduleDwellEarlyIfDue calls full scheduleSparkEvent() (made non-static), which arms TMR2 AND queues spark for TMR4.

### Single 32-bit timer consolidation (IMPLEMENTED 2026-09-29, see docs/report.md 2026-09-29; analysis that preceded it kept in the bullets)

User-proposed refactor: remove the TIM5 CC2 injection-close mini-queue (make it independent) and collapse dwell/spark/injection-open/injection-close onto ONE 32-bit timer; the 4-channels-per-timer layout is overkill because only 4 event TYPES exist and they run per-cylinder round-robin with gaps; minimize planner and ISR time.

- **EVENT TIMELINE FACT (from 21129.msq - the load-bearing datum for any such design):** firingOrder 1-3-4-2 -> TDC 0/180/360/540. `injectionTimingMode=End of injection` + `injectionPhase=-400` -> close(N) = TDC(N)-400 (close 320/500/680/140), open(N) = close(N) - PW_angle (idle ~10-14 deg, 6000 rpm ~150 deg). Dwell start = TDC - advance - dwellAngle (idle advance 18-35, dwell ~14-19 deg). The four event types form a TIGHT CLUSTER every 180 deg: [open(N) ~T-52, dwell(N+2) ~T-41, close(N) = T-40, spark(N+2) ~T-25] relative to TDC(N). So close(N) and dwell(N+2 in firing order) are ~1 deg apart (the tune ends injection right when the next coil starts charging) and open(N)/dwell(N+2) are ~10 deg = ONE tooth apart; at 6000 rpm the open drifts ~150 deg earlier and the cluster breaks apart.
- **The gaps between events are REAL but SMALLER than the arming horizon (1-2 teeth + 6 deg LOOKAHEAD) - so 2+ events are always armed/pending simultaneously. A single-channel 'chain' (each event arms its successor) therefore CANNOT serve this tune**: (A) idle - dwell fires and arms spark, but the handoff-armed open/close of a DIFFERENT cylinder fire in between -> every injection falls back to TIM5; (B) high load - the close chain is pending 150 deg while the handoff needs the next dwell -> dwell falls back. A software 'deferred slot' fix = 2 slots of state anyway.
- **RECOMMENDED: ONE timer (TMR2, 32-bit, prio 3), 4 channels BY EVENT TYPE - CC1=dwell (angle, refreshed), CC2=spark (from-now at dwell fire), CC3=injection open (angle, refreshed), CC4=injection close (from-now at open fire, nowNt + PW).** TMR3/TMR4 freed; injection_close_hw.{h,cpp} DELETED from the m74_9 image (kept for time-based builds behind !EFI_ANGLE_CLOCK - other boards still close via the TIM5 CC2 mini-queue). Max pending in sequential mode = 2 (one angle event + one time chain); per-type busy-check routes wasted-spark/batch/multispark/trailing/simultaneous/stage-2 to TIM5 fallback (never hits on m74_9). Wins: refresh 12->4 channels (2 real, armedMask early-out = free on the ~93% non-scheduling teeth), close rises prio 5->3 (the most blocked path) and loses the +1-shift critical section (all 4 types share one vector, no mutual preemption), the 16-bit PW>8ms exile reason disappears, close GAINS a TIM5 fallback it never had (today a CC2 failure = injector stuck open). Honest floor: the dominant handoff cost left is the window scans + injector model (~35 us on hit teeth) - not angle-clock overhead.
- **IMPLEMENTED 2026-09-29 (files + validation):** angle_clock.{h,cpp} rewritten (s_ch[4] by type, armDwell/armInjection by angle with busy-check, armSparkFromNow/armInjectionCloseFromNow, angleClockRefresh over 2 channels + s_armedMask early-out, TWO-PASS dispatch() - all due channels released before ANY action executes, so a re-arm from inside an action can never hit a busy channel, incl. the exactly-100%-duty close/open same-tick corner - per-type fired/lateArm/busy counters, DwellArmRefusal without cyl, tim2clk diag kept); injection_close_hw.{h,cpp} gated to !EFI_ANGLE_CLOCK (m74_9 image has NO CC2 queue symbols - nm-verified); microsecond_timer_stm32.cpp CC2 callback + CCMR1 OC2M guarded to !EFI_ANGLE_CLOCK; fuel_schedule.cpp turnInjectionPinHigh arms close via angleClockArmInjectionCloseFromNow + TIM5 executor fallback (#else keeps scheduleInjectionCloseHW); spark_logic.cpp from-now arms without cyl + overFireSparkAndPrepareNextSchedule cancels the spark channel directly; trigger_scheduler.cpp cancel() reverted to queue-only, AngleBasedEvent.cylinderIndex REMOVED (event_registry.h + the FALSE-build assignment in spark_logic.cpp); main_trigger_callback.cpp armInjection without cyl; board_configuration.cpp lockstats new format (angclk dwell/spark/open/close fired/lateArm/busy, nvic T2 only, no injCC2 line); mcuconf.h + interrupt_priority.h ladder comments updated. Validation: compile_m74_9.sh BUILD SUCCESSFUL; unit tests GCC 1169/12 + clang 1169/12 (the documented pre-existing 12, nothing new); NOT bench/car-tested. GETCHA hit while validating: the m74_9 board build and the unit_tests build SHARE firmware/controllers/generated/ - the board build regenerates page_4_generated.h with the 30-column VE_RPM_COUNT/IGN_RPM_COUNT layout, the unit_tests build then SKIPS regen (file newer than inputs) and fails the page4_s static_assert (1268 vs 2220) because the unit tests compile with the DEFAULT 16-column defines; recover with `touch firmware/integration/rusefi_config.txt` (+config_page_4.txt) before the unit_tests make (the ping-pong is pre-existing - both flows regenerate the shared dir, never commit the generated files).
- **RISKS carried over: TMR2 death = all 4 types to TIM5 fallback at once (vs only dwell today); one long ISR body blocks all 4 types (no regression vs today); keep the load-bearing invariants (ordered arm, channel released before execute, 780 sentinel, NO cancel on rpm-flap, rescue at actual charge 2.5x dwell, rccEnableTIM2(true)+PMEN, never pre-schedule a TIM5 event whose action is re-armed from a TMR ISR). Cancel becomes by-type (at most one pending per type); AngleBasedEvent.cylinderIndex can be dropped.**

### TMR2 free-running in its own time domain + executor "fire mask" removed (IMPLEMENTED 2026-09-29, see docs/report.md 2026-09-29)

The user directive "tmr2 must not depend on tim5 in any way" is implemented in two parts:

- **Part A - the angle clock is now purely TMR2-domain.** The fast EXTI IRQ (prio 0) captures TMR2->CNT (angleClockNow()) back-to-back with the NT timestamp into the ExtiQueueEntry (the entry had padding, zero RAM cost; ~100 ns on the ~2-3 us fast-IRQ budget). The TMR2-domain edge tick threads through ExtiCallback -> shaft_callback -> hwHandleShaftSignal -> handleShaftSignal -> TriggerCentral::handleShaftSignal -> mainTriggerCallback -> angleClockOnTooth(edgeAcTick). Arms and the refresh compute atTick = s_edgeAcTick + delay directly. The from-now arms take uint32 nowAc = angleClockNow() (TMR2's own counter, read inside the TMR2 ISR that just fired from it - the exact charge/open anchor). angleClockTickForNt() and s_timerOff are DELETED from the image. Synthetic edge sources (trigger emulator self-stim = the bench path, comparator/ADC inputs, unit tests) pass angleClockSyntheticEdgeTick() - a header inline that reads TMR2->CNT on the angle-clock build and returns 0 elsewhere. The ONE remaining TIM5 touch is the boot-time PSC measurement in initAngleClock() (fuse-incident protection; it makes the NT-computed ticksPerDegree numerically identical to TMR2 ticks) - not a runtime dependency; angleClockTimerDiag keeps its NT cross-check as diagnostics. The TIM5 fallback on arm failure stays (safety net, not a dependency). INVARIANT: never re-add a TIM5->CNT read or an NT conversion to the angle-clock arm/refresh/ISR path - the fast-IRQ capture pair is the whole interface between the two domains.
- **Part B - the TIM5 executor no longer masks the TMR2 fires.** onTimerCallback used to hold CriticalSectionLocker (BASEPRI 3) across executeAllPendingActions() + scheduleTimerCallback() - masking prio 3..15 for the whole 50-100 us batch (the measured 60-70 us fire mask, `angclk maxLateUs` 66-128 us on the car). Now: EventQueue::popDue() (due-check + spin + unlink + action-out, NO execute; executeOne refactored on top, behavior-preserving) is called under a SHORT CS (~100 ns) and the callback body executes OUTSIDE the lock; scheduleTimerCallback takes its own short CS (head-read + CCR re-arm atomic vs concurrent insert); schedule() scopes its CS to insertTask only; the isLocked() "stolen lock" check is gone. Concurrency verified: queue edits atomic on both sides; reentrantFlag semantics unchanged; concurrent insert between the final pop and the re-arm self-heals (the inserter's own scheduleTimerCallback + the EGR CC1G past-due check); cancel() of the in-flight element early-returns on the moved-out action. Accepted costs: executor callback bodies are now preemptable by prio-3/4 (batch wall stretches slightly; executor events are prio 5, engine-async); the popDue spin holds the CS for up to m_lateDelay (8 us) per event, typically 0. Residual TMR2 mask sources: the handoff's own short CS sections (~us) and the fast EXTI (2-3 us) - bounded, pre-existing. **CAR-CONFIRMED 2026-09-30 (six lockstats windows, ~800-1400 rpm, see docs/report.md 2026-09-30): angclk maxLateUs = 9-14 us in clean windows (was 66-128 us with the mask), dwell/spark/open lateArm = 0 steady-state, tim2clk exact everywhere (sleep T2d~NTd~399k, busy 400000, ARR=FFFFFFFF PMEN holds, PSC=71), nvic ladder all want-match; the fallback accounting is airtight (sched fuel n == close lateArm + open lateArm exactly: 775=705+70, 593=566+27, 382=347+35; sched dwell n == dwell lateArm: 3=3, 2=2). The residual 67-71 us maxLateUs in the decel windows is the prio-4 handoff's own length (fires at 3 wait for a running decode) - the lever is postDecode, not the executor.**

- **CLOSE-CHANNEL BUSY CLASS (new telemetry, car 2026-09-30): `angclk close lateArm=busy` (705/566/347 per window) appears ONLY inside the C9009 double-schedule storm windows (counter-fall==1, rpm falling ~1388->1340).** busy = the previous close still pending on CC4 when the next open fires = the injection analog of the spark double-schedule (the storm re-fires the whole cycle in adjacent slots, compressing the opens). Every busy close falls back to TIM5 1:1 and the injector still closes (close total == open total exactly in every window) - the only cost is executor precision (up to ~130 us) for ~5-10% of closes inside the storm. The class predates this change (C9009 root documented 09-20..24) and was invisible before: the injection close used to live on the TIM5 CC2 mini-queue with no busy concept. It is now a live indicator of the standing open item: why the whole cycle double-fires under decel (armedAt-passed next-cycle re-schedule).
- **CLOSE-BUSY = TWO MECHANISMS (2026-10-09 analysis, the 09-30 "only inside the storm" claim is INCOMPLETE):** 9 windows across 3 sessions showed busy at 0.2-22.6%, scaling with rpm. (1) **duty overlap**: busy requires PW > the 180-deg open spacing = duty > 25% (NOT 50% - duty = PW x rpm / 120000, the 720-deg cycle; my earlier 50%/61-73% figures in chat were 2x wrong, corrected 2026-10-09); with the m74_9 tune (174 cc/min, lambda 0.837 at high load) WOT PW = ~15.7 ms at 2750 rpm = duty ~36%, ~15 ms at 5600 = ~70% - above duty 25% the opens of ADJACENT cylinders overlap by physics (the stock does the same), busy rate = (PW-I)/I; needs REAL load in the window. (2) **double-open re-arm** (the injection analog of the dwell Mode B): after open(N) fires, the injectionStartArmed guard passes a window match when CC3 is free AND armedAt passed; a phase re-anchor (gapCorr step on rpm drop) moves the current window onto the FIXED injectionStartAngle right after the open -> re-arm of the SAME cylinder BEFORE its close -> the second close collides with the pending first one. Each = +1 excess open (data: 0.5-1.9%) and explains the idle/mid windows. DURABLE: CC4 was occupied ONLY while an injector is genuinely still open - close total == open total exactly in all 9 windows, no stuck injector.

### Injection close BACK on the TIM5 CC2 mini-queue (IMPLEMENTED 2026-10-09, user directive Option A - REVERSES the close half of the 09-29 consolidation)

- The single TMR2 CC4 close channel could not hold overlapping closes (busy at PW > 180-deg spacing = duty > 25%; W2 showed 20857 busy in one 16-min window). The whole close now lives on the TIM5 CC2 4-slot mini-queue (injection_close_hw.{h,cpp}), one slot per cylinder - overlap is absorbed as pendingCount>1 in a slot, busy as a CLASS IS GONE by construction (a lost close would need duty > 100%).
- Change set: injection_close_hw.{h,cpp} un-gated (was #if !EFI_ANGLE_CLOCK; now all prod builds - non-angle-clock boards get the bit-identical code they already had); microsecond_timer_stm32.cpp CC2 callback + CCMR1 OC2M un-guarded; fuel_schedule.cpp turnInjectionPinHigh calls scheduleInjectionCloseHW for ALL builds (single arming point, anchored to the actual open moment; the "never pre-schedule a TIM5 event whose action is re-armed from a TMR ISR" invariant holds); angle_clock lost the close entirely: ANGLE_CLOCK_CH_CLOSE/angleClockCancelClose/angleClockArmInjectionCloseFromNow REMOVED, s_ch and the telemetry arrays [4]->[3], CC_IF_MASK 3 bits, dispatch loops 3 channels (CC4 free on TMR2).
- PRIORITY/EXCLUSION (already proven in the 3-timer era): the CC2 ISR shares the TIM5 vector (prio 5); the open writer is the TMR2 ISR at prio 3. hwInjectionCloseCallback holds CriticalSectionLocker (BASEPRI 3) across its slot/CCR updates + the action bodies - the TMR2 open ISR cannot tear the queue; scheduleInjectionCloseHW is lock-free (its callers run above the CC2 ISR). THE COST (accepted): the close action (~40 us incl. InjectionEvent::update) now runs under the CS and at prio 5, so TMR2 fires are masked while a CC2 entry executes (~4 x 40 us per cycle at high rpm = ~2%) and close timing loses the prio-3 hardware-compare precision (maxLate ~100-200 us on the TIM5 batch class, ~1% of a 15 ms PW).
- RAM: ram0 on m74_9 has ~36 bytes of headroom AFTER this change; to fit: InjCloseSlot stores InjectionEvent* (4 B) instead of action_s (8 B) - the action is re-created at dispatch (action_s::make<turnInjectionPinLow>(event)); the CC2 telemetry counters are packed into ONE word (two 16-bit saturating halves, scheduled=fired equality survives saturation); the angle-clock late-capture ring 8->6 entries. The closePW busy histogram from earlier 2026-10-09 was REMOVED (busy is gone by construction - the queue makes the discriminator moot).
- Lockstats: per-type angclk lines now print dwell/spark/open only; NEW line 'injCC2 scheduled=%u fired=%u (close on TIM5 CC2 mini-queue)' (per-window, reset with lockstats via resetInjectionCC2Counters). scheduled == fired in stable running; a duty-overlap window shows the same equality (the queue fires every close). Validation: compile_m74_9.sh BUILD SUCCESSFUL (ram0 196572/196608); unit tests compile+link cleanly; NOT bench/car-tested - the car verdict is the next lockstats: expect close to disappear from angclk, injCC2 scheduled==fired exact, and sched fuel n (TIM5 executor fuel events) to drop to just the open tickPast fallbacks (no more close fallbacks).

### Angle-clock on TMR2 (IMPLEMENTED 2026-08-29, history below)

Correction to the "hardware is blocked" conclusion: a GTM-style OC-on-output-pin scheme IS blocked, but the stock (Cortex-M dump I865LB52, no GTM exists on this MCU) must use the other mechanism - and that one is fully implementable on the m74_9 pins: an angle-clock timer whose OC channels work as PURE SOFTWARE COMPARATORS (CCxE=0, CCxIF interrupt fires at CNT==CCR without touching a pin), the ISR writes the GPIO edge (PF12-15 / PE8-11 via L9779). No AF needed on the output pins. Dump hint: the TMR2 base 0x40000000 appears 68x in the stock dump vs single digits for all other timers - TMR2 (32-bit, 4-ch) is exactly the right timer for an angle clock with compare events.

IMPLEMENTED design (firmware/hw_layer/angle_clock/angle_clock.{h,cpp}, gate EFI_ANGLE_CLOCK - TRUE only on m74_9). **STATUS 2026-08-31 (FINAL v2): RE-ENABLED with the oneDegreeUs basis - the same 90-degree-window rpm average the proven time-based path uses (no EMA added anywhere).** The saga's last two legs: (a) the per-tooth basis (toothDurations[0]) was fundamentally wrong at cranking - the compression speed oscillation makes the last completed tooth a ~2-3x-stretched predictor, so the catch fires armed ~3-12 deg late, the charge-anchored rescue discharged first (C935x), the rescue's wrong-angle spark + cancelled fire broke the first-combustion gap ratio -> C9002 -> stall ("catches once and stalls", "угол зажигания прилетает не вовремя"); (b) with any late fire, the 1.5x-dwell rescue STOLE the fire (rescue tick < fire tick) - the FALSE build's rescue is anchored on the SAME basis as the fire (chargeTime + 1.5x dwell), so it can only fire when the fire is genuinely lost. FINAL FIX (this commit): angleClockOnTooth is fed US2NT(oneDegreeUs) (spin-up = the InstantRpmCalculator's ~90-deg tooth window, running = the full-cycle average; the rpm==0 gate guarantees it is valid), the fire/dwell fallbacks use the same basis, the toothDurations[0] computation + its 4x-band/ceiling clamp are REMOVED from handleShaftSignal, and the rescue margin is 2.5x dwell (a fire late by <=1.5x dwell always wins; a genuinely lost/stuck fire is still bounded at 2.5x dwell). The refresh stays: with the smooth basis it just tracks the rpm change (only-earlier re-anchor is then a no-op-sized correction). The earlier "oneDegreeUs fired ms-late and blew the fuse" claim predates the charge-anchored rescue and the armed-channel fixes - with those in place the oneDegreeUs basis is exactly what the working FALSE build converts angles with. History: the first re-enable reproduced the 14:13 fuse incident at the first crank - the log showed all four coils overcharging in the SAME millisecond, which nailed three real defects (now fixed in code, unvalidated on the car): (1) the armed tick was computed from oneDegreeUs, the 90-deg rpm average, which lags by revolutions at the catch - every armed event fired ms-late; (2) trigger_scheduler.cpp's early branch cancelled the overdwell rescue (engine->scheduler.cancel(sDown) on the same eventScheduling the overdwell lives on, [tag:overdwell]) - an angle-clock fire had NO overcharge cap; (3) the TMR2 ISR executed stale events unconditionally - a late charge start is what piles all coils onto one instant. The 4-channel limit split the catch's converging events between TMR2 and TIM5 and scrambled dwell/fire ordering (C9012).**
- **THE REDESIGN (2026-08-31, this commit) - angle-domain arming + per-tooth refresh, no rpm gate:** channels store {action, kind, targetAngle} instead of a bare tick. The handoff feeds the freshest angle->time basis via angleClockOnTooth() - NT ticks per degree of the LAST completed tooth, measured in TriggerCentral::handleShaftSignal from the decoder's toothDurations[0] divided by the real tooth span (phase pair, so the gap tooth carries its true ~18 deg; the span crosses the cycle boundary correctly). angleClockArm() arms by ANGLE (AngleClockKind::CoilFire = fire/spark, executes even late; AngleClockKind::Start = dwell/injection start, dropped when late), refuses targets >30 deg away (stale phase basis after desync). angleClockRefresh() at the end of every mainTriggerCallback re-anchors ALL armed channels from the fresh data - the prediction error is then bounded by one tooth of acceleration (a few % even at the 250->1500 catch) at ANY rpm; a CoilFire whose angle has arrived is armed for immediate firing, a late Start is cancelled. The TMR2 ISR additionally drops Start events >1 ms late (gross ISR stalls only - normal prio-3 lateness is us). angleClockCancelAll() runs on rpm==0 and firmwareError. The overdwell rescue is KEPT on the TMR2-armed fire path; idempotency via IgnitionEvent::sparkFiredSinceCharge (set at fire, cleared at charge start): if the angle-clock fire ran first the rescue no-ops, if the arm was lost the rescue discharges at 1.5x dwell and cancels the armed compare via TriggerScheduler::cancel -> angleClockCancel. The fire fallback (arm failed) and the dwell-start/rescue anchor use the same fresh basis; the FALSE build stays bit-identical (oneDegreeUs-based) to the proven time-based path. Validation: TRUE and FALSE firmware builds OK (nm: TRUE has angleClockArm/OnTooth/Refresh/VectorB0, FALSE has zero angle-clock symbols); unit tests 1169/1169 (test_angle_clock.cpp now tests the ticksPerDegree basis). NOT car-tested: the verdict is the first crank (C9351-4, angclk dropped=, dwelloverchargecounter).
- **BENCH SELF-STIM CAUGHT TWO MORE (fixed 2026-08-31 late evening): (1) garbage first-tooth basis, (2) stale rescue anchor.** The bench run reproduced the overcharges: C9351-4 at 8.1/213/264 ms, C9012, angclk noChannel=126, maxLateUs ~2^32. Fix 1: the fresh basis (lastToothTicksPerDegree) is sanity-clamped to a 16x band around the rpm average in handleShaftSignal (after the rpm update) - the first tooth pair after a long pause carries the decoder's 10 s clamp and armed far-future ticks that stuck all four channels and wrapped the uint32 delay. Fix 2: the overdwell rescue is now anchored at the ACTUAL charge moment (turnSparkPinHighStartCharging, 1.5x the planned dwell on the event's dwellStartTimer, only when sparksRemaining==0 - the restrike scheduling reuses that struct), the fire cancels it, and the rescue also cancels a pending time-based fallback fire (the C9012 double-fire source). The schedule-time rescue anchor remains ONLY in the FALSE build. NEVER anchor a safety event to a prediction that a later refresh can invalidate - anchor it to the actual moment it protects.
- **BENCH RE-RUN (2026-08-31 16:00, commit b4ef06789de): the charge-anchored rescue bound every overcharge to EXACTLY 4.5 ms (1.5x the 3 ms dwell) - the fuse mechanism is dead.** Three follow-ups fixed: (1) noChannel ~115 - the relative 16x basis clamp cannot see the 10 s decoder clamp when the rpm average is stale (NaN at the first teeth); added an ABSOLUTE 5 ms/deg ceiling (~32 rpm equivalent) in angleClockOnTooth and on the stored field, bounding any armed delay to 150 ms. (2) maxLateUs ~2^32 - the refresh re-anchored a channel whose old CCR had matched while the TMR2 ISR was masked by a chSysLock section of the same handoff, so the pending ISR measured late against the NEW far-future ccr; the refresh now SKIPS channels with a pending CCxIF (they re-anchor next tooth). (3) C9012 - a fire arriving after the rescue had discharged the coil; fireSparkAndPrepareNextSchedule no-ops on sparkFiredSinceCharge. The angle-clock build remains TRUE in the tree (bench-validated); the car verdict is still pending.
- **THE CAR DEFECT (2026-08-31 evening, this commit): the 16:00/16:08/16:09 cranking logs are the CAR, not the bench - the "bench self-stim" reading was WRONG (user correction).** Every attempt showed C9012 once early, then all four coils C9351-4 ~4.5 ms within the same 3-4 ms, then C9002, engine stopped - "events arrive late". Root cause: mainTriggerCallback's rpm==0 early-return called angleClockCancelAll(), and this car's catch trigger storm flaps SensorType::Rpm 0/300+ at ~1 kHz (long-documented), so every flap cancelled the armed TMR2 events: armed CoilFires -> charged coils discharged by the 4.5 ms rescues instead of their fires (the C935x cluster); armed dwell Starts -> uncharged coil + stale dwellStartArmed -> the cycle's fire hit a dead coil (C9012); plus the storm basis saturated the 4 channels (noChannel=115..156) so the rest drained in TIM5 bursts. FIXES in this commit (all EFI_ANGLE_CLOCK-guarded, FALSE bit-identical): (1) angleClockCancelAll() REMOVED from the rpm==0 and firmwareError handoff paths - armed events fire at their bounded ticks by time, exactly like the time-based build, and the charge-anchored rescue + the m74_9 ignition gate cover the rest; (2) angleClockRefresh LEAVES armed channels alone on a phase-basis jump (desync) instead of cancelling - the armed tick is absolute time; (3) the refresh re-anchor is race-proof vs the prio-3 TMR2 ISR (save old ccr, re-read SR after the write, restore old ccr when the match landed in the window - kills the ~2^32 maxLateUs wrap; note the TMR2 ISR CAN preempt the handoff even under chSysLock, kernel prio 3 > 4, so the earlier "masked by chSysLock" reading of that race was imprecise - the window is just the few cycles before the preempting ISR runs). **DURABLE INVARIANT: never cancel armed angle-clock events on an rpm flap or sync event - armed events must fire by time regardless of sync/rpm exactly like the time-based build; the bounded ticks (angle-domain + 5 ms/deg cap) and the charge-anchored rescue are what make late firing safe, cancellation is what made it destructive.**
- **THE DEGENERATE EARLY WINDOW (2026-08-31, this commit): self-stim arms were ~100% refused - every refusal was the dwell start, called with the dwell angle BEHIND the phase by one dwell duration (the arm runs at the spark moment).** Root cause: on useOnlyRisingEdges wheels prepareEventAngles stores the falling edge at the preceding rise's angle, so eventAngles has consecutive duplicates [X, X, X+6, X+6, ...] and findNextTriggerToothAngle(i+1) returns the SAME phase as nextPhase -> nextNextPhase == nextPhase. isPhaseInRange(dwell, nextPhase, nextNextPhase) then hits its 'next <= current' branch (afterCurrent || beforeNext degenerates to `test >= next || test < next` = true for ANY finite angle) and the dwell/injection early window matches EVERY tooth: arm refused everywhere, the TIM5 fallback scheduled the charge one full cycle late (691 deg = dwellAngle + 720) at the SAME engine angle - invisible on the clean-basis bench, but the car's storm-garbage basis extrapolates those 691 deg into the fuse-class overcharge. The fire arm ALREADY had the `nextNextPhase != nextPhase` guard; the fix adds the same guard to the dwell and injection early windows, which then fall back to the current-tooth window (the FALSE-build path). Diagnostic that found it: arm-failure telemetry split (attempts/refuse/noCh) + the last-refusal snapshot (target, stored phase, caller phase/next, remaining, callback address) - one lockstats names the caller and proves whether the feed or the window diverged. Note findNextTriggerToothAngle's `+1` convention is unsound for useOnlyRisingEdges wheels (the caller passes i+1 but the angle at i+1 duplicates i); restoring a true one-tooth-ahead window on such wheels needs findNextTriggerToothAngle to skip duplicate angles, not just the current tooth's - left for a follow-up. Validation: compile_m74_9.sh BUILD SUCCESSFUL (one build, TRUE; nm has all 5 symbols); unit tests 1169/1169. Car verdict still pending: first crank must show no C935x cluster, no C9012, noChannel~0, maxLateUs microseconds.
- TMR2: 32-bit, free (GPT/PWM/ICU all FALSE), IRQ 28 = VectorB0 wired in the port, PSC programmed from a MEASURED rate -> exactly 4 MHz ticks (0.25 us = NT tick). OCxM=1, CCxS=0, CCxE=0, ARR=0xFFFFFFFF.
- **THE TMR2 CLOCK RATE IS MEASURED AT INIT, NOT ASSUMED (fixed 2026-08-30 after the fuse incident).** The fork claims TIMCLK1 = PCLK1 * 2 = 288 MHz for all APB1 timers, but the AT32F435 does NOT double every APB timer clock (TMR10 on APB2 measured 144 MHz vs the claimed 288). initAngleClock() starts the counter at the provisional PSC=71, busy-waits 10 ms of NT time, divides the two counter deltas and re-programs the PSC so acDelta == ntDelta - the counter always ticks at the NT 4 MHz rate on any silicon, and the boot log prints the measured ratio. **The first car start with the assumed 288 MHz doubled every dwell (both the dwell start and the fire armed on the 2x-slow counter): all four coils overcharged ~8 ms (2x the ~4 ms cranking dwell) at the catch and blew the 15A ECU fuse. The NT domain (TIM5) was NOT affected - its 4 MHz is validated by tooth physics/rpm readings.** The bench never caught it: without an engine only the ISR mechanics fire, the absolute timing error is invisible.
- **FREE-RUNNING counter, NO per-tooth CNT reset, and the fast EXTI ISR is NOT touched.** Events are armed as ABSOLUTE ticks: atTick = angleClockTickForNt(edgeTimestamp) + angleClockDelayTicks(angleFromNow, oneDegreeUs). NT<->TMR2 conversion = constant offset measured at init AFTER the PSC re-programming (both free-run at 4 MHz; DBGMCU freezes TMR2 with TIM5 on core halt so the offset survives debugger halts). 32-bit wrap (~1073 s) absorbed by unsigned tick arithmetic.
- WHY NOT the originally planned per-tooth reset (CNT=0/ARR=predicted in the fast IRQ): an event armed for tooth N+1 as fraction x ARR is REACHED by CNT while it still counts tooth N -> spurious early fire, unless the prio-0 fast IRQ also clears CCxIFs and toggles channel IEs every edge (fast IRQ grows from ~2-3 to ~4-5 us, edge interval is 68-83 us at 6000-7000 rpm on 60-2). The free-running absolute-tick scheme has identical timing quality (prediction error over one extra tooth is negligible) and zero fast-IRQ cost.
- **FREE-RUNING ABSOLUTE + FRESH BASIS (Option B, IMPLEMENTED 2026-09-25, REVERTED 2026-09-26 - see docs/report.md 21st entry)**: the 90-deg rpm average (oneDegreeUs) LAGS instant rpm under transients, so the arm prediction is stale → refresh finds past-due events and fires 'immediate' (23:45 window: immediate=346, 7% of dwell). Option B changes ONLY the basis feed from oneDegreeUs to the fresh per-tooth basis (lastToothTicksPerDegree = toothDurations[0] / real span), with a cranking gate: below cranking rpm uses smooth oneDegreeUs (compression stretches the last tooth 2-3x, causing the 2026-08-31 C935x catch overcharge cluster if fresh basis is used there); above cranking uses the per-tooth basis which measures the actual tooth that just completed. Math: for an event at target angle A in [currentPhase(T-1), nextPhase(T-1)), atTick = edgeTimestamp + (A - currentPhase) * lastToothTicksPerDegree — equivalent to the per-tooth reset formula but with TMR2/TMR3 free-running absolute (no CNT reset, no fast-IRQ work, no IE toggling). Scope: only the basis feed changes; arming/refresh/rescue/ISR priority/ladder untouched. Load-bearing risks: the cranking gate is mandatory (verified 2026-08-31 failure); span computation placed BEFORE m_lastToothPhaseFromSyncPoint update in handleShaftSignal (uses previous tooth's phase = correct); the removed 4x-band clamp is NOT restored (never clamp a live measurement toward a stale derived value); lastToothTicksPerDegree is 0 until the first tooth pair of a sync decodes (can't happen above cranking rpm since rpm==0 gate ran first). FIRST CAR CAPTURE (00:24/00:25, 2026-09-26, ~927 rpm idle, report.md 15th): NO regression - dwell/spark lateArm 0/0, spark==dwell exact, injCC2 exact, no C9009/C935x/C9002, tim2clk healthy; quiet-idle immediate (1.36%/0.61%) is inside the pre-option-B quiet band (0.32-2.12%) so no idle verdict. POST-TRIP CAPTURE (00:34, 2026-09-26, ~1447 rpm avg, 401k teeth, report.md 16th): immediate=278 = 2.01% of dwell - an ORDER of magnitude below the pre-B flap 7.04% but NOT ~0; the cleanest evidence the fresh basis helps transients is the inj tickPast RATE 0.430/s (09-24 oneDegreeUs) -> 0.094/s (00:34 fresh) = ~4.6x lower. The residual ~2% is the BOUNDARY-EVENT + HANDOFF-LATENCY class (branch=2, NOT a basis problem): m74_9 dwell/inj START angles land AT tooth boundaries by construction; when the early window at T-1 misses, the current-window arm runs with rem~0 and ANY handoff latency (~100-250 us on scheduling teeth) leaves the event past-due at refresh -> immediate. A fresh basis cannot fix an event whose angle is already at the current phase when the arm executes - the lever is the recorded LOOKAHEAD (arm early-window targets up to K deg past nextPhase so boundary events catch at T-1), not the current-window arm and not the basis. The 23:45 7.04% flap immediate = basis lag (fixed, tickPast rate 4.6x down) + boundary events at rem~0 (unfixed, the remaining ~2% floor). **LOOKAHEAD IMPLEMENTED (2026-09-26, report.md 17th, commit after 1a199b3b770): early-window upper bound extended by ANGLE_CLOCK_LOOKAHEAD_DEG = 6.0 in all three sites (InjectionEvent::onTriggerTooth, onTriggerEventSparkLogic, scheduleDwellEarlyIfDue) via isPhaseInRange(target, nextPhase, nextNextPhase + K); K = one 60-2 edge (720/116 ~ 6.2), armed target at T-1 sits ~18.4 deg past phase < MAX_LEAD_DEG 30; guards (dwellStartArmed/injectionStartArmed+armedAt) + refresh + charge-anchored rescue unchanged. Telemetry: `angclk lookahead dwell=N inj=N` in lockstats (counts early-window arms in [nextNextPhase, nextNextPhase+K)). FIRST CAR CAPTURE (2026-09-26 00:47-00:49, report.md 18th): ENGAGED - lookahead inj is 1:1 with dwell fired (572/860/2255 vs 573/861/2255) proving EVERY START event passes through the extended band; no regressions (dwell/spark/inj lateArm 0, spark==dwell exact, injCC2 exact, tim2clk healthy); idle immediate 11/6/3 (0.7-1.9%, 0.13% best ever in the transient window). DRIVE verdict still pending - expectation immediate -> ~0 (was 278 = 2.01% at 00:34) with lookahead counters > 0; if it does NOT move, the early arm at T-1 is skipped for another reason (isReady=false/NaN dwell/storm flap) - the 09-23 open item resurfaces. TELEMETRY FIX (report.md 18th): the first capture showed lookahead dwell EXACTLY 2x dwell fired while inj was 1:1 - angleClockNoteLookaheadDwell in onTriggerEventSparkLogic sat BEFORE the dwellStartArmed guard, re-counting the arm scheduleDwellEarlyIfDue already made+recorded earlier in the same tooth (arming itself was never doubled - dwellStartArmed blocked the real scheduleSparkEvent). Fixed: the recording moved AFTER the guard; lookahead dwell should now read ~1:1 with fired. If the 09-03 double-schedule signature returns (fired+lateArm ~2x), confine LOOKAHEAD to the two real-teeth sites (drop scheduleDwellEarlyIfDue).**
- **ARM IS EDGE-ANCHORED + the 'arm at PREDICTED tooth entry' option (2026-09-26, ANALYSIS ONLY, see docs/report.md 22nd entry - NOT implemented)**: today the arm never fires 'at the edge', it fires IN the handoff that the edge wakes (~8-33 us after, one tooth AHEAD at [next,nextNext)+LOOKAHEAD, anchored on the ACTUAL fast-EXTI s_edgeTimestamp). Residual immediate (~2%) / inj tickPast (~0.7%) = boundary START targets at rem~0 that miss the T-1 early window and die in the current-window arm under handoff latency. User proposal: arm on the PREDICTED entry of the target tooth (edgeTs + N x avgTooth) to extend the horizon to 2-3 teeth and remove handoff latency from the boundary path. Analysis verdict: direction sound, three landmines make it a BAND-TOLERANCE problem, not a basis swap: (1) cranking gate mandatory (last tooth is 2-3x stretched - the Option B lesson); (2) refresh only-earlier cannot push a CCR later, so a LATE real edge (decel/stretched gap) strands an early-armed tick -> early fire; the fix is a bounded later-move WITHIN the prediction-error band (a few deg), argued as re-anchor not cancel (storm invariant); (3) s_edgeTimestamp is the only exact reference, never replace it wholesale - extend the WINDOW with predicted anchors, keep the actual-edge commit. Distinct from the (13th) per-tooth CNT-reset design (which re-zeros the counter in the fast IRQ); this keeps the free-running absolute tick scheme and just widens the scan horizon.**
- 4 OC channels, one armed event per channel. Arming order in the handoff (prio 4) is race-proof against the prio-3 ISR preempting mid-arm: clear stale CCxIF -> write future CCR -> store action -> enable CCxIE (CNT cannot reach the future CCR in that window; the ISR never executes a channel with an empty action). The ISR releases the channel BEFORE executing the action so a re-arm from inside the action is safe. angleClockArm() returns false when the tick already passed (handoff ran late - counted 'lateArm') or all channels busy ('noChannel') - the caller falls back to scheduleByAngle on TIM5.
- TMR2 ISR at priority 3 (EFI_IRQ_ANGLE_CLOCK_PRIORITY, the top kernel priority - above the handoff at 4 and the TIM5 executor at 5 since 2026-09-28): SR -> which channel -> execute the action. ISR, angleClockArm and angleClockTickForNt are TRIGGER_RAM_CODE (.fast_text) on m74_9.
- Programming ONE TOOTH AHEAD: TriggerScheduler::scheduleEventsUntilNextTriggerTooth(rpm, edgeTimestamp, currentPhase, nextPhase, nextNextPhase) arms events due in [nextPhase, nextNextPhase) on TMR2 and DELETEs them from the angle queue; the overdwell TIM5 event is cancelled at arm time (same contract as the old due-tooth branch). TriggerScheduler::cancel() also calls angleClockCancel(event->action) to kill an already-armed compare. nextNextPhase comes from findNextTriggerToothAngle(index+1) with the same gap-anchor correction, computed in TriggerCentral::handleShaftSignal; the branch is skipped when nextNextPhase == nextPhase (single-tooth triggers, where the range test is meaningless).
- DWELL START and INJECTION START also fire one tooth ahead (2026-08-29 follow-up): onTriggerEventSparkLogic / InjectionEvent::onTriggerTooth use the dual window - [nextPhase, nextNextPhase) early (angle clock first, TIM5 fallback) plus the old [currentPhase, nextPhase) kept for the first cycle after a (re)sync, when the angle can already be inside the current tooth (a shifted-only window would fall between the checks and never catch it). Double-hit guard: IgnitionEvent::dwellStartArmed (cleared in prepareCylinderIgnitionSchedule at spark fire - the next dwell window is always after the fire, so no overlap hazard) and InjectionEvent::injectionStartArmed + armedAt (a window match is suppressed only while the armed target is still in the future; once the target passed, a match is the NEXT cycle - at high duty the next window arrives BEFORE the injection end recomputes the angle, and the pre-existing behavior schedules with the stale angle; the flag is also cleared in InjectionEvent::update() = new schedule cycle, which covers the mode-transition/queue-wiped case). Injection END stays time-based (start + PW). The early window is compiled out under !EFI_ANGLE_CLOCK, so other boards keep the old single-window behavior exactly.
- Fallback: current-tooth events (post-resync, tails, no free channel, armed-too-late) stay on the TIM5 time path; multispark (time-based) stays on TIM5; TIM5 keeps serving WDA/soft-PWM/TS. Still on TIM5 by design: multispark, injection ends, knock windows, MAP averaging windows.
- C++ gotcha: CH_IRQ_HANDLER expands to 'extern "C" void VectorB0(void)' in C++ mode and GCC rejects a section attribute BEFORE the linkage specifier - spell the handler out as 'extern "C" { TRIGGER_RAM_CODE void STM32_TIM2_HANDLER(void) {...} }'.
- **DUE EVENTS FIRE, NEVER CANCEL (2026-09-01):** angleClockRefresh arms a due event (tick passed at the refresh) for IMMEDIATE firing for BOTH kinds - the old "late Start is dropped" cancel was the first-cycle starvation: the time-based build fires a due dwell/injection via its due-tooth scheduleByAngle even when the handoff runs late, so a cancelled Start = no charge (C9012 at the fire) + no fuel for the first cycle -> the engine spun and stopped. A late charge start is not a fuse risk (the 2.5x-dwell charge-anchored rescue bounds any charge). The drop telemetry (s_droppedCount) had been DEAD since the ISR-drop removal - drop=0 proved nothing; immediate=N in the angclk lockstats line is the live counter.
- lockstats prints (new three-timer format): 'angclk dwell fired=N lateArm=N  spark fired=N lateArm=N  inj fired=N lateArm=N' and 'angclk maxLateUs=N immediate=N initRate=N/N psc=N nvic T2=N T4=N T3=N (want 3)'.
- HONEST LIMIT: the angle clock doubles the programming slack but does NOT cure the 1 ms tails - a 6-tooth tail still misses the arming of the teeth it spans (those events fall back to TIM5 with the old lateness). Tail localization (trgDecode/trgPostDecode) is still open.
- **angleClockRefresh COST STRUCTURE + pending skip-write (2026-09-25 analysis, report.md (10th))**: refresh runs on EVERY tooth (both mainTriggerCallback exits: rpm==0 flap L419-421 and normal L470-476), 12 channels (4x dwell TMR2/32b, 4x spark TMR4/16b, 4x inj TMR3/16b). Cost is dominated by PERIPHERAL traffic on ARMED channels (SR read + CCR write + SR re-read every tooth), NOT by the free-channel `!c.action` early-out. STEALTH FACT: in steady rpm the only-earlier anchor gives newTick ~= oldCcr, so the code rewrites the SAME CCR (and runs the race-check) uselessly every arm->fire window; on rpm==0 flap teeth the basis is unchanged so flap refresh also recomputes with the same basis (the 8c flap overhead). RECOMMENDED (behavior-preserving, ~15 lines, angle_clock.cpp only): skip-write - if `anchor == oldCcr && oldCcr - CNT >= ARM_MARGIN_TICKS` return BEFORE the SR read and CCR write. Branch correctness: steady (skip, ISR fires standing CCR), accel (anchor!=old -> write earlier, the point of only-earlier), decel (skip -> keep earlier), due-now (condition false -> immediate path as before), desync (MAX_LEAD exit first), pending ISR (nothing written, safe). Secondary: sentinel fast-path - check from-now sentinel targetAngle > 750 before the SR read. NOT recommended: armed-bitmask (9 maintenance sites, loop already cheap) or deferring refresh off every tooth. Does NOT fix the 100-250 us tails (refresh worst-case ~10-30 us); it trims the ~29 us fixed tax + flap overhead. IMPLEMENTED 2026-09-25 (report.md (11th)) with three lockstats-window counters printed as `angclk refresh skip=%u write=%u pending=%u (12ch/tooth; skip=steady no-op)`: skip-write gate returns BEFORE the SR read + CCR write when `anchor == oldCcr && oldCcr - CNT >= ARM_MARGIN_TICKS` (steady rpm = the common case), the SR-pending check moved after the anchor computation (a pending channel now skips too - nothing written either way, the ISR fires the standing CCR), due-now/normal branches keep the exact old race-check restore. Read: skip dominates in steady rpm (millions over a drive); write > 0 only on accel/decel teeth; pending = channels the TMR ISR is about to fire. Sentinel fast-path still not done. CAR-VALIDATED 2026-09-25 (report.md (12th), 4 windows ~800-1150 rpm): disposed/tooth (channels reaching skip/write/pending) = rock-stable 0.134-0.137 across all windows -> refresh's real per-tooth cost was always tiny, avg postDecode stays 34-37 us (no speedup, no regression, as predicted). The 23:45 idle-flap window (2x C9009 =4 benign just before) is the dynamic end-member: skip 71.6%, write 24%, pending 4.3%, immediate=346 (7% of dwell fired past-due vs 1.8% quiet), all lateArm=0 - the flap's angle-clock cost, bounded. C9009 x2 = the counter-fall==4 benign flap mode (charged=0 bail=no, sparkCounter-fall==cylinderCount). Does not fix the 1 ms tails. - **angleClockRefresh re-anchor DEADBAND + jitter/maxPullUs (2026-09-26, report.md (19th))**: the skip/write/pending split above could not tell basis-jitter pulls from a genuinely stale arm basis - with LOOKAHEAD, disposed/tooth rose 0.135 -> 0.205 and write/disposed sat 17-22 %% in ALL windows (00:47-00:53) with "write > 0 only on accel/decel" plainly wrong: every write IS an only-earlier pull, and sub-us basis jitter inflated it. Now the normal re-anchor (refreshChannel32/16) computes pull = oldCcr - anchor, records maxPullTicks, and keeps the armed CCR (counted jitter) for pull <= US2NT(2) = 2 us (0.08 deg @7000 - the "armed tick slightly late vs freshest basis" population); write now = real corrections only (> 2 us). Semantics (`angclk refresh skip=%u write=%u jitter=%u pending=%u maxPullUs=%u`): jitter dominates + maxPullUs a few us = scheduler fine, the old write was basis jitter; write high + maxPullUs large = arm basis genuinely stale -> next lever is the ARM side (fresher basis at arm time / arm closer to event), not refresh. The deadband is NOT an allow-to-be-late lever - the charge-anchored rescue + spark-re-arm-from-charge bound any Start-late consequence.
- **FIRST-TEETH BASIS TRAP (2026-08-31, SUPERSEDED by the FINAL v2 fix): the band clamp keyed on a live rpm average was symptom treatment - the whole per-tooth basis (toothDurations[0]) and its clamp were REMOVED when the angle clock moved to the oneDegreeUs basis.** The trap it addressed: at the first tooth pairs after a pause `oneDegreeUs` was stale (huge - 10 s decoder clamp), so `lastToothTicksPerDegree > rpmTicksPerDegree * 4` clamped a REAL tooth basis (~0.67 ms/deg at 800 rpm) UP to the stale average / the 2 ms/deg ceiling - the first catch's dwell+fire armed ~3x late. Never clamp a live measurement toward a stale derived value; and never build a one-shot prediction on a single raw tooth at cranking - the compression oscillation is 2-3x there.

## ISR priority ladder (AT32 m74_9) - CURRENT ARRANGEMENT (2026-09-28): TMR fires 3 > handoff 4 > executor 5

CAR-CONFIRMED 2026-09-28 (idle lockstats): nvic line reads want 0/4/5/12/12/7 exactly,
angclk nvic T2=3 T4=3 T3=3, injCC2 TIM5=5; angclk maxLateUs 7-66 us with dwell/spark
lateArm=0 and inj tick-past ~0/s at idle - fires no longer wait for the decode. The
mid-rpm (1300-3500 rpm) decel band tick-past re-check is still open.

CURRENT (since 2026-09-28, user directive): the TMR2/3/4 angle-clock fires sit
at the TOP kernel priority 3, the trigger handoff one notch below at 4, and the
TIM5 executor below both at 5. This is the inverse of the 2026-09-23 +1 shift
(handoff 3 > fires 4) and restores the pre-09-23 intent that the fire ISRs are
the top kernel priority. Rationale: the fires are the REAL-TIME product (dwell
start / spark / injection-start pin edges) - they must fire with only NVIC entry
latency (~1-2 us), never waiting for the decode. The decode is a producer that
tolerates a short preemption: at 3 the fires preempt the handoff mid-decode, so
a fire is never delayed by the ~44-250 us decode/trgPostDecode. THE TRADE (the
fires-above-handoff cost): the handoff pays the fire's run time (~10-25 us) for
every collision - an arm landing past its tick (the tick-past / lateArm class),
worst on scheduling teeth where the arm runs in the first ~33 us and a fire can
overlap it. The fires are anchored 'from now' at arm time, so the dwell->spark
interval survives, and the overdwell rescue + charge-anchored spark re-arm bound
the consequence (watch lateArm/tickPast + maxLateUs in the next lockstats;
expect maxLateUs to stay low - a fire ISR has no decode to wait for).

Arm-atomicity under fires-above-handoff: a fire preempting the handoff mid-arm
cannot corrupt the arm sequence. (a) a different-TIMER fire is trivially safe
(separate peripherals); (b) a SAME-timer fire touching a DIFFERENT channel
writes disjoint DIER/SR bits and a disjoint CCR - no lost RMW; (c) same-channel
re-entry at arm time is impossible - the channel was released by the previous
fire and the caller only re-arms it the next cycle 720 deg later (angle_clock.cpp
header has the full analysis). The ISR also releases a channel before executing
the action, so a re-arm from inside the action is safe.

**The 60-70 us fire mask = the executor's kernel CS, and the fix design (analysis 2026-09-29, NOT implemented - docs/report.md 2026-09-29):** the CS IS the kernel lock - `CriticalSectionLocker` -> `chSysGetStatusAndLockX` -> `chSysLockFromISR` -> `port_lock()` = `__set_BASEPRI(CORTEX_BASEPRI_KERNEL = 0x30)` (ARMv7-M chcore.h; CORTEX_PRIORITY_BITS=4, the at32 chconf.h sets no CORTEX_* overrides) -> masks 3..15 for the WHOLE 50-100 us batch (`onTimerCallback` holds it over `executeAllPendingActions` + `scheduleTimerCallback`). There is NO shallower-lock API: chSysLock/chSysLockS/X all funnel into the same `port_lock()`; a raw `__set_BASEPRI(0x40)` is invisible to `lock_cnt`/`isLocked()`/restore. FIX = pop-under-short-CS + execute-outside-lock (~60-100 lines in single_timer_executor.cpp + one EventQueue method): the CS spans only the unlink/re-arm (~100 ns), fires are unmasked during callback bodies, residual maxLateUs = fast EXTI + same-prio fire serialization (single-digit..~25 us); cost = the batch wall stretches by overlapping fire bodies at mid/high rpm (accepted). The 'stolen lock' check becomes a per-callback `lock_cnt` balance. Shallow-BASEPRI option REJECTED: a fire could tear the unlink (`m_head` advanced, `current->next` not yet nulled) while its own `insertTask` runs lock-less seeing BASEPRI!=0 - viable only after the fires stop schedule/cancel (overdwell/fallback -> TIM5 CC3 one-shot, the 'MAX' end state). Accepted micro-risk: `endAveraging` writes injectionMass then basis (2-instruction gap) vs the handoff's `refreshInjectionMassForCylinder` read -> ~1e-7/s one-event double-window application, bounded by design.

Full ladder (16 levels total, 4 priority bits, 0 = highest; kernel BASEPRI=3
masks 3..15, so only the fast capture may live in 0-2):

| Prio | IRQ / vector | Role |
| --- | --- | --- |
| 0 | EXTI9_5 (23) | raw crank-edge capture (fast IRQ, ~2-3 us) |
| 3 | TMR2 (28) / TMR4 (30) / TMR3 (29) | angle-clock fires: dwell start / spark / injection start |
| 4 | I2C1_EV (31) | trigger decode + angle-clock arming ("handoff") |
| 5 | TIM5 CC1/CC2 (50) | executor: injection close, overdwell rescue, MAP/knock windows, soft PWM, watchdog buddy |
| 6 | TMR7 (55) | L9779 WDA feed (~100 us SPI burst per ~28 ms) |
| 7 | ADC1/2 (18), ADC3 (17) | slow ADC (CLT/IAT/lambda/VBATT) |
| 8 | TIM6 | fast-ADC trigger GPT |
| 9 | SysTick | system tick (core SysTick, SYSTICKv1 ST driver) |
| 10 | SDIO (49) | SD card |
| 11 | SPI1 (35) | L9779 SPI (thread-side polled) |
| 12 | CAN1 TX/RX0/RX1 (19/20/21) | dash CAN + ISO-TP console + OpenBLT |
| 13 | USART (39) | LIN master (USART3) |
| 15 | USB OTG (67) | CDC console + USB MSD (composite) |

No ISR: IWDG (reset only), TIM12 ETB PWM (STM32_TIM12_SUPPRESS_ISR). TIM8 PWM
is enabled but has no active channels (vector claimed at LLD default 7, never
fires). Sources: the EXTI/handoff/TIM5/TMR/WDA rows live in
`at32/interrupt_priority.h` + the rusEFI nvicEnableVector call sites; the
rest is hardcoded in `at32/cfg/mcuconf.h` (banner comment at the top of its
IRQ block documents the same ladder). The bootloader builds with the SAME
headers/mcuconf. Car ground truth: `lockstats` -> `nvic: exti= handoff= tim5=
canTx= canRx0= adc= (want 0/4/5/12/12/7)`, `angclk ... nvic T2= T4= T3= (want
3)`, `injCC2 ... nvic TIM5= (want 5)`.

2026-09-23 ARRANGEMENT (superseded by the 2026-09-28 swap, kept for the rationale): the handoff sat at the TOP kernel priority 3 (CORTEX_MAX_KERNEL_PRIORITY), at 3 ALONE, the TMR2/3/4 angle-clock fires one notch below at 4, and the TIM5 executor below both at 5. Rationale (user directive, after the 09-22 raise was found NOT to take effect: `m74_9_boardConfigOverrides` still hardcoded the handoff to 4 and silently put it co-equal with the executor): the handoff must never be delayed by anything that can queue work against it - at 3 it is only ever delayed by a RUNNING fire (4, ~10-25 us) or the fast EXTI (0, ~2-3 us); it can no longer wait for the executor. A fire pending during a running handoff then WAITS for the decode instead - `angclk maxLateUs` may grow to the decode duration (~44-250 us on scheduling teeth), the documented trade info (fires below the handoff); the fires are anchored 'from now' at arm time so the dwell->spark interval survives, and the overdwell rescue + charge-anchored spark re-arm bound the consequence (watch maxLateUs in the next lockstats). Concurrency stayed safe because BOTH directions hold `CriticalSectionLocker` (BASEPRI = CORTEX_BASEPRI_KERNEL masks priorities 3..15 on this port: CORTEX_FAST_PRIORITIES=2, MAX_KERNEL=3, SIMPLIFIED=FALSE).

2026-09-22 ARRANGEMENT (superseded, kept for the rationale): the trigger handoff sat at the TOP kernel priority 3 (CORTEX_MAX_KERNEL_PRIORITY), co-equal with the TMR2/3/4 angle-clock ISRs, and the TIM5 executor BELOW at 4. Rationale: with the angle clock, the time-critical commands (dwell start / spark / injection start) fire from TMR2/3/4, not from TIM5, so the 08-23 dispatch-determinism argument for the executor no longer applies to them; and the `angclk inj/dwell lateArm split guard=0 tickPast=100%` data proved the executor's prio-3 batches (MAP windows, knock, soft PWM, watchdog, CC2) were preempting the prio-4 handoff mid-decode and making the angle-clock arms fail tick-past (up to 640 fallbacks per drive). At 3 the handoff is only ever delayed by a RUNNING locked section, never preempted mid-arm. Concurrency stays safe because BOTH directions hold `CriticalSectionLocker` (BASEPRI = CORTEX_BASEPRI_KERNEL masks priorities 3..15 on this port: CORTEX_FAST_PRIORITIES=2, MAX_KERNEL=3, SIMPLIFIED=FALSE): the executor's `onTimerCallback` locks around `executeAllPendingActions`+`scheduleTimerCallback`, and `SingleTimerExecutor::schedule` locks around `insertTask`, so the handoff cannot preempt the executor mid-pop and vice versa. THE TRADE (watch in the next lockstats): a prio-3 TMR fire pending during a running handoff waits for the decode - `angclk maxLateUs` may grow to the decode duration (~44-250 us on scheduling teeth); the overdwell rescue and charge-anchored spark re-arm bound the consequence.

HISTORY (keep the gotcha): on the AT32 build the mcuconf defines **no `STM32_PWM_TIM5_IRQ_PRIORITY`**, and the shared STM32 TIMv1 LLD (`hal_pwm_lld.h`) defaults it to **7** - so `STM32_PWM_TIM5_IRQ_PRIORITY` MUST be defined from `EFI_IRQ_SCHEDULING_TIMER_PRIORITY` (interrupt_priority.h, included by the mcuconf) or the executor silently drops below the handoff and the ADC. `EFI_IRQ_SCHEDULING_TIMER_PRIORITY` alone is NOT consumed by the LLD, and `assertInterruptPriority` is a **no-op stub** on the AT32 port, so nothing catches a wrong priority - the 08-23 session measured 11-30% of all commands >=10 us late (up to 389 us) with the executor at the default 7. Also `SingleTimerExecutor::schedule()` must NOT run due events inline from ISR context (the handoff would batch callbacks + busy-wait spins into the decode - the variable tail that delays the arming). 09-22 state (superseded): exti=0 (fast-IRQ timestamp capture), handoff=3, TMR2/3/4=3, TIM5=4, WDA(TMR7)=5, ADC=6, UART=12, SysTick=8, SPI=10, CAN=11, USB=14. GOTCHA FOUND 2026-09-23: that handoff=3 never took effect - `m74_9_boardConfigOverrides` re-programmed I2C1_EV to 4 at every loadConfiguration (it runs AFTER efiExtiInit), so the car actually ran handoff co-equal with the executor; fixed by using the EFI_IRQ_* defines in the board override (see the CURRENT block above for the +1 ladder). The `nvic:` line in lockstats is the on-car ground truth. The stock `ports/stm32/interrupt_priority.h` ALREADY ran handoff(3) > executor(4) - this change aligns AT32 with it.

**Fast EXTI IRQ boundary (2026-09-22 analysis): nothing from the decode moves UP into the fast IRQ.** `handleExtiIsr` (prio 0) is capture-only by design: `palReadLine` + `queue.push({getTimeNowNt(), index, level})` + STIR, ~2-3 us. Two reasons nothing else belongs there: (1) everything after the timestamp needs the decoder state machine (queue, m_lastToothTimer, gap/sync, currentPhase) - the decode IS the edge-stream->phase interpretation, so moving it would split that state across two priority levels; (2) growing the prio-0 ISR attacks both ends - it delays the NEXT edge capture (missed-tooth risk at high rpm, the 2-3 us budget exists for that) AND preempts the TMR2/3/4 fires (prio 0 > 3), which is a worse place for the fire-lateness trade than the handoff itself. The only thing ever moved INTO the fast IRQ was the edge POLARITY read (option A, 2026-08-25) - the one piece of data that only the fast context can guarantee describes THIS edge. The productive direction to shrink the handoff's fire-blocking window is DOWN: out of trgPostDecode, `engineModules.apply_all` (MapAveraging::onEnginePhase + MisfireController::onEnginePhase, ~35-70 us on scheduling teeth) is candidate #1 to move to the prio-4 executor or lower, and `checkIfTriggerConfigChanged` (runs on every sync tooth) to a periodic context; the arm-critical parts (angleClockOnTooth, scheduleDwellEarlyIfDue, handleFuel, onTriggerEventSparkLogic) must stay in the handoff and keep running in the first ~33 us. MAP windows currently schedule by angle inside the current tooth, so the move needs a rework (schedule one tooth ahead like dwell, or from the onTdc context).

**HANDOFF COST DECOMPOSED (2026-09-23, car data): ~50 us per tooth at ~1150 rpm average, two lockstats snapshots agree.** triggerIsr = 49.8-51.2 us avg with ~50% of teeth in the 50-100 us bucket; the three phase histograms (trigger_central.cpp t0/t1/t2/t3) give pre 6.4-6.6 + decode 8.7-9.0 + post 33.2-34.1, i.e. ~67% is postDecode. READING GOTCHAS (durable): (1) the triggerIsr 50-100 us bucket is BIN-CROSSING, NOT a slow phase - every phase is <50 us on 97-98% of teeth and the SUM crosses 50 us; (2) lockstats prints-then-resets, so every snapshot is a delta since the previous call - between 15:39 and 15:54 the car averaged ~1150 rpm (955k teeth / 861 s / 58), so the ~50 us is a LOW-rpm baseline: it is an rpm-INDEPENDENT fixed tax, at 7000 rpm (tooth 147.8 us, 1 deg = 24.6 us) the handoff occupies ~35% of a tooth and blocks pending prio-4 TMR2/3/4 fires for its whole duration (a fire pending at entry of a 100-us handoff = ~3.8 deg at 7000); the 15:39 max was 633 ticks = 158 us = a full tooth at 7000; (3) the histograms do NOT include the outer ISR pieces (queue pop under __disable_irq, tooSoonToHandleSignal - plus, until 2026-09-23 evening, the rawtrg boardRawTriggerEdge ring write) - ~2-3 us more, true handoff ~55 us. The rawtrg capture itself is now behind M74_9_RAWTRG_ENABLED (m74_9_tooth_diag.cpp, default 0): when 0 the capture, its 2048-entry ring and RAM are compiled OUT and 'rawtrg' prints a one-line stub; flip to 1 + board rebuild (compile_m74_9.sh) for VRS-noise capture, then roll back. Per-tooth postDecode inventory (all code-verified): rpmShaftPositionCallback -> updateInstantRpm (binary search over 116 eventAngles + float div), m_lastToothTimer CriticalSectionLocker, findNextTriggerToothAngle(+2), then mainTriggerCallback = angleClockOnTooth + scheduleDwellEarlyIfDue (4x windows) + queue-flush lock + handleFuel (4x early-outs) + engineModules.apply_all (MapAveraging 4x isPhaseInRange, Misfire when enabled+idle) + onTriggerEventSparkLogic (4x two-window checks) + angleClockRefresh (12 ch SR reads + armed re-anchors), plus decodeMapCam. Per-tooth OPTIONAL work was DONE 2026-09-23: the m74_9 boardTriggerCallback tooth-profile learner is compiled out (M74_9_TOOTH_PROFILE_LEARNER=0 in m74_9_tooth_diag.cpp), so is the sync-tooth checkIfTriggerConfigChanged trigger re-read (EFI_TRIGGER_CONFIG_RUNTIME_RELOAD=FALSE in the board efifeatures; shared default TRUE in main_trigger_callback.cpp keeps other boards unchanged - the trigger geometry is then re-read only at burn time via onConfigurationChangeTriggerCallback -> updateTriggerConfiguration, and the schedules rebuild after engine stop), and so is the per-tooth debounce gate (EFI_TRIGGER_DEBOUNCE=FALSE: m74_9 installs no custom_board_triggerDebounceUs override, the get_board_override_result dispatch ran on every tooth for nothing). The postDecode 50-100 us teeth (1.9-2.3%) are the scheduling teeth (wallFuel.adjust + injector-model duration + arm writes); rare 100-250 us tails correlate with formatted warning() prints from ISR context (REVISED 2026-09-25: the single trgDecode 100-250 us outlier was first HYPOTHESIZED as the printGaps("toothloss") path - one swallowed L9779 VRS edge -> accepted-by-syncAcceptToothLoss gap at count 114/115 -> two % .3f efiPrintf lines from the handoff (report.md 2026-09-25 (6th)) - but REFUTED by the USER the same day: the sessions whose trgDecode histograms show the outlier have NO 'toothloss'/'newerr'/'primary trigger error' console lines at the outlier instants, so no decode-error path fired and no print ran; the cause of the no-print 100-250 us decode phase is OPEN (sub-phase instrumentation inside decodeTriggerEvent is the next step). TRAP (still valid): silentTriggerError / verboseTriggerSynchDetails suppress ONLY the [err]/[vrb] printGaps (L709-712) and Engine::OnTriggerSynchronization's efiPrintf - the printGaps("toothloss"/"earlygap"/"newerr") L838/L850 and warning(CUSTOM_PRIMARY_NOT_ENOUGH/TOO_MANY_TEETH) print unconditionally, so silentTriggerError="don't print" does NOT silence them; efiPrintfInternal's chvsnprintf float formatting is the cost, and the diagnostics-only solution is counters (boardTriggerSyncEvent already writes the synctrace ring printf-free) not the print). Remaining candidates documented in docs/report.md 2026-09-23: engineModules.apply_all -> out of the handoff (only MapAveragingModule and MisfireController override onEnginePhase - the other ~22 modules take a virtual no-op call per tooth; MAP windows now arm ONE TOOTH AHEAD (option A, DONE 2026-09-23: early window [next,nextNext) + startArmedNt guard, which fixed the ~100% startAveraging lateness - the 4x per-tooth window checks and the executor insert on the 4 hit teeth per cycle still run in the handoff), option B = all 4 windows planned once per revolution from onTdc remains the full-removal path with the accel-drift tradeoff; MisfireController::onEnginePhase runs evaluateSegment IN the handoff when misfireDetectionEnabled && idle), kill ISR warning() prints, and add sub-phase histograms inside trgPostDecode to name the top consumer by numbers.

Build pitfalls from the same session: (1) commas outside parentheses split `addConsoleAction` macro arguments (C standard protects only parens, GCC too) - no brace-initializer arrays inside those lambdas; (2) a bare `gmake` at the firmware root builds the DEFAULT board (m74_9) into the SAME `build/` dir and silently poisons the next incremental board build - `gmake clean` and rebuild via the board compile script after such an accident; (3) compile-time verification of preprocessor priorities: probe with `arm-none-eabi-gcc -E -I./hw_layer/ports/at32/at32f4/cfg` including `mcuconf.h`, don't try to grep LTO'd binaries for NVIC constants.

### m74_9 lockstats lateness reading: 'late' is batch order, NOT preemption (2026-08-31 car analysis)

How to read the `sched exec/late>=10us/maxLateUs/hist` + per-kind + `othercb` lines (durable semantics from the code, not per-build):
- `late` = actual-execution instant minus scheduled moment, captured with a FRESH getTimeNowNt() per event inside the executor's batch (`EventQueue::executeOne`, `m_lateDelay = US2NT(8)`): everything due within 8 us of the CC1 fire executes in ONE batch with spin-waits. An event behind a slow callback in the same tick measures the predecessors' duration as its "late" - the metric is batch order + executor entry, NOT preemption. The executor is prio
5; above it are the TMR fires (3), the handoff (4) and the 2-3 us fast EXTI at
0 (since 2026-09-28). The 4-16 us mode of ~85% of events = executor entry + batch overhead = NORMAL; the `late>=10us` percentage is NOT a stall indicator by itself.
- The `othercb %08x` lines are raw callback addresses: resolve with `arm-none-eabi-addr2line -e firmware/build/rusefi.elf -f -C <addr>` against the MATCHING flashed build. **ELF-free identification by n= correlation** (the role is build-independent): `n == dwell count` -> startKnockSampling (co-scheduled at the same tooth-tick as the dwell start); `n == spark count` -> startAveraging (MAP window start, co-scheduled with spark) and endAveraging (MAP window end, time-scheduled from startAveraging, ~60% late because it arrives in a foreign batch); `n == dwell/cylinderCount` -> onTdcCallback (fires at trgEventIndex==0, once per full 720 deg engine cycle - exactly 1/4 the per-cylinder dwell rate on a 4-cyl); `n ~= 1/s` -> watchDogBuddyCallback; `n == 1 at startup` -> timerValidationCallback, PrimeController::onPrimeStart/EndAdapter. With EFI_ANGLE_CLOCK=TRUE dwell/spark/injection-start disappear from the TIM5 kindStats (move to TMR2) - the corresponding othercb n= counts drop to near-zero, which is the bench proof that early-window arming is active.
- Measured on the car (2026-08-31, ~1200 and 2000 rpm; confirmed 2026-09-01 at 800 rpm idle): spark 88-93% late but TIGHT (max 16-22 us clean) - it rides behind a fuel-END event landing 8-15 us earlier in the same batch; fuel ~99% late max 71-128 us (fuel = start + time-domain END, the END lands in foreign batches - the 99% late rate is NORMAL and expected); startAveraging up to 102-109 us late (victim of the spark-tick batch, itself <=35 us); dwell late-rate stays low (8-37%, the batch leader) but has a RARE ~190-202 us cbmax outlier (1 in ~23k) - the only non-trivial path in turnSparkPinHighStartCharging is the CUSTOM_OBD_SKIPPED_SPARK `warning()` console print from ISR context (C9009); confirm by grepping the console log for "looks like skipped spark event". At 2000 rpm (tooth 517 us, 1 us = 0.012 deg) the tails reach 136-161 us = 1.6-1.9 deg - knock-relevant; the trigger decode tail (one 764 us decode per ~666k teeth) then OVERLAPS the next tooth and can miss the 1-tooth arming window. trgPostDecode 100-250 us: ~2-3% of teeth at 800 rpm idle - these are the scheduling teeth (where isPhaseInRange matches a dwell/spark/injection window and mainTriggerCallback runs all three scheduling sub-calls); the other 97% of teeth take <50 us. This fraction is NORMAL for the FALSE build and does not indicate a tail or overload.
- **EFI_ANGLE_CLOCK=TRUE (three-timer build, 2026-09-01): dwell/spark/injection-start move off TIM5 entirely (TMR2/TMR4/TMR3 ISRs handle them). The TIM5 sched per-kind counts drop to ~0 for dwell/spark/injection-start; only multispark, injection-ends, MAP windows, WDA watchdog, and TS remain on TIM5. New lockstats format: `angclk dwell fired=N lateArm=N  spark fired=N lateArm=N  inj fired=N lateArm=N` + `angclk maxLateUs=N immediate=N initRate=N/N psc=N nvic T2=N T4=N T3=N (want 3)`. With EFI_ANGLE_CLOCK=FALSE the sched per-kind counts are the classic TIM5-path numbers documented above. The near-zero lateArm and fired counts in the new build (one per cylinder type per cycle) is the bench proof that fixed-channel arming is active.
- **`angclk maxLateUs` SEMANTICS (durable, from dispatch32/dispatch16): it is the MAX over dwell+spark+inj POOLED of (timer CNT - armed CCR) measured at ISR entry, just before act.execute() - i.e. pure ISR-entry blocking (wait behind the prio-4 handoff, behind another prio-3 fire, behind locked sections), NOT the callback body. It cannot attribute WHICH kind floats nor HOW OFTEN; a drifting typical delay is invisible in a max. Spark fire is armed 'from now' at the charge moment so its CCR is exact - a late spark reading = pure entry blocking. IMPLEMENTED 2026-09-30 (supersedes the old 'PLANNED' note): per-kind attribution in dispatch() - s_lateGt10us[ch]/s_lateMax[ch]/s_lateHandoff[ch] (late>=10us while triggerReentrant>0 = the fire waited for the RUNNING trigger decode, the documented fires-above-handoff trade) and s_lateSerialized[ch] (dueCcr <= s_lastHandlerEndTick = the CCR had matched while the PREVIOUS TMR2 entry was still executing its actions - same-prio serialization on the single shared vector; s_lastHandlerEndTick is stamped at the handler exit), printed as one lockstats line 'angclk xsec dwell n=%u handoff=%u ser=%u maxUs=%u | spark ... | open ... | close ... (ISR-entry >=10us per type)'; resets with lockstats. CAR DATA 13:23-13:31: the 60-76 us maxLateUs in the NON-storm windows is ser (handoff=0 everywhere, even in the window with a 695 us handoff tail - the fires did not overlap the decode); in the storm window the handoff contributes ~1/3. RETRACTED 2026-09-30: the injection CLOSE (TMR2 CC4) is NOT the long pole - its action body is microseconds. InjectionEvent::update() (run by turnInjectionPinLow) does NOT recompute the mixture; it only re-derives the NEXT cycle's opening angle from a precomputed duration (computeInjectionAngle: one MS2US/oneDegreeUs divide + wrap). The mixture is computed in periodicFastCallback (200 Hz, MAIN LOOP): getInjectionMass -> getCycleFuelMass (CLT/IAT/post-crank/baro/DFCO/AE/wall/STFT/LTFT) -> InjectorModelBase::getInjectionDuration, stored into engineState.injectionDuration. Close's large measured maxUs is therefore (a) SAME-ENTRY ordering: dispatch() measures late = CNT - dueCcr in channel order dwell->spark->open->close, so when all four co-fire in one entry, close (executed LAST) inherits the sum of the dwell/spark/open bodies before it - a measurement artifact, not a heavy close body; and (b) CROSS-ENTRY ser during the double-schedule storm. The fix lever is closing the storm (armedAt-passed next-cycle re-schedule), NOT shrinking the close action. 16-bit wrap caveat: the int16 CNT-CCR compare is valid only to +-8.2 ms (clamp outliers).
- **`schedulerIsr` vs per-event metrics (durable, 2026-09-25; executor time budget from the 16:13/16:43 lockstats): `schedulerIsr` hist/sumUs is the GROSS TIM5 executor ISR busy (CC1 entry -> exit = lock + queue-head classify + batch + near-deadline spin + re-arm incl. the EGR CC1G re-check) - the right number for executor CPU load. The `sched exec` late/hist and the per-kind/othercb `maxDurUs`/`cbmaxUs` are PER-EVENT dispatch lateness (executedAt - moment of the first event of each batch) and callback BODY only (measured around action.execute()). So a 50-100 us modal schedulerIsr visit is NOT one long callback - every executor callback body is <=~50 us (heavy: onTdc 49, endAveraging 47, startAveraging 36, startKnock 24, watch 7) except the dwell fallback C9009 warning-print path (cbmax 189 us). Executor composition (variant A, 16:43 window): 4x startAveraging + 4x endAveraging + 4x startKnockSampling + 1x onTdc = 13/cyc (99.8% of all exec events) + ~1 Hz watchdog; the TIM5 engine-timing fallbacks = 0.17% (fuel 759 with cbmax 9 us, dwell 2). Executor CPU 26.79 s / 1766 s = 1.52% at ~2350 rpm eq (0.6% idle); scaling 13/cyc to 7000 rpm (~754 events/s x ~60 us) -> ~4.5% - the scheduler is NOT the CPU/timing bottleneck; the handoff is (179 s / 1766 s = 10.1%, 44.5 us/teeth, ~66% postDecode) and the angle-clock arm margins are. otherCbStats sums == sched other n EXACTLY = a completeness check on the attribution.

### C9009 "looks like skipped spark event" - FALSE POSITIVE from the rpm-sensor flap (2026-09-01)

The warning fires in `startDwellByTurningSparkPinHigh` when `prevSparkName == outputName` (same coil got two consecutive dwell starts). `prevSparkName` is updated ONLY inside the RPM gate: `if (Sensor::getOrZero(SensorType::Rpm) > 2 * cranking.rpm)` - and `Sensor::getOrZero(SensorType::Rpm)` reads the CACHED value updated by rpmShaftPositionCallback in the trigger handoff (prio 4). The m74_9 trigger storm flaps `SensorType::Rpm` between 0 and real rpm at ~1 kHz. If the flap lands at 0 at the moment one intermediate cylinder's dwell callback executes in the TIM5 ISR (prio 5, preemptable by the TMR fires at 3 and the handoff at 4), `prevSparkName` is NOT updated for that coil - it stays on the previous coil. The next same-coil dwell (counter - fall = cylinderCount = normal) then sees `prevSparkName == outputName` and fires C9009.

Diagnostic fields: `charged=0` (coil not currently charging - correct, no overcharge), `bail=no` (last fire older than current sparkCounter - normal progression), `counter - fall == cylinderCount` (exactly one engine cycle between two dwells of the same coil - normal). All three together = FALSE POSITIVE: no actual spark was skipped, the coil state is correct.

TWO distinct `counter - fall` signatures (2026-09-20 analysis):
- `counter - fall == 4` (= cylinderCount): the benign rpm-flap desync - `prevSparkName` update was skipped by the rpm gate, dwells are actually in order.
- `counter - fall == 1`: a REAL out-of-order double-schedule - the same coil was scheduled twice in ADJACENT global sparkCounter slots (N and N+1), so the intermediate cylinder's slot (N+1) was skipped. NOT multispark (multisparkEnable=no on m74_9). Root cause is in the scheduling: after the coil fires, `prepareCylinderIgnitionSchedule` clears `dwellStartArmed` and recomputes `dwellAngle` for the next cycle; a trigger resync / phase jump (the m74_9 gap-anchor correction + tooth-loss tolerance) can make that recomputed dwellAngle match the very next tooth's early window, re-arming the SAME coil at N+1. Still charged=0 (the coil fired, so the repeat dwell re-charges and fires ~1 tooth early = a wasted spark, not a double-charge).

`charged=1 bail=no` is the dangerous case (double-charge, coil still hot from previous dwell). `charged=0 bail=yes` is the safe out-of-order bail (fire came before the dwell - overdwell rescue fired first).

- **INSTRUMENTATION (2026-09-30, not car-captured yet): 'sparkring' schedule event ring.** spark_logic.cpp records into a 256-entry ring (kind 0 = injection-open schedule with PW, 1 = dwell schedule, 2 = spark fire): {counter, fall, dwell, cur, next, off, tpd (angleClockTicksPerDegree - the arm basis), gapCorr, syncCnt, rpm, rev, ntMs, pw, kind, coil, window}; writers = the prio-4 handoff (schedules, in scheduleSparkEvent and InjectionEvent::onTriggerTooth) and the prio-3 TMR2 ISR / prio-5 executor (fires, in fireSparkAndPrepareNextSchedule) - the ring push disables interrupts briefly; console command 'sparkring [N]' dumps it. The counter-fall==1 re-arm at window=current with off 0-14 tenths has two candidate mechanisms (static analysis 2026-09-30): (a) garbage-basis LATE FIRE - a storm-flap tooth feeds a huge ticksPerDegree -> the dwell arms far in the future -> charge+fire land ~1 cycle late near the next cycle's window -> the next tooth's current window matches the fixed dwell angle -> re-arm right after the fire (the slot arithmetic forces this: zero schedules between the fire slot and the re-arm slot, so an on-time fire's next-cycle window is 700+ deg away and can never produce counter-fall==1); (b) phase-basis jump (gapCorr step / decoder re-sync) moving the window onto the fixed target. Discriminator in the ring: tpd huge = (a); gapCorr/syncCnt stepped between the normal (win=1) arm and the re-arm (win=0) = (b); the schedule->fire ntMs gap (~1 cycle in the storm) proves the late fire directly. The dwell targets are FIXED engine-phase angles - only the window basis moves. FIRST FULL READING (idle session 2026-09-30 13:14-13:18, see report.md): healthy signature = i/d/f interleave in firing order, every schedule win=1 (LOOKAHEAD catches 100%), off 14-18 tenths, tpd scaling with rpm, gapC drifting tenths (VR model retrain), counter-fall==4 everywhere, schedule->fire gap ~5-6 ms; the dump is a LIVE window (indices skip/wrap as the head advances - a missing index / #0 after #255 is normal); the two C9009 of that session were fall+4 (benign rpm-flap prevSparkName desync), NOT fall+1. The ring FREEZES at the counter-fall==1 anomaly (the anomalous schedule is recorded first, then the freeze; 'sparkring' dumps the pre-storm context + the anomaly as the last entry and unfreezes) - the first fall+1 capture (13:30:10) was MISSED because the ~0.5 s-deep ring had rolled out by the time the dump was issued 12 s later.
- **GUARD ASYMMETRY (code-verified 2026-09-30, the reason inj double-fires ~2% vs the dwell's whole-cycle storm):** the DWELL guard (dwellStartArmed) is a pure flag with NO time component - cleared only at the fire, so after the fire ANY window match re-arms (the C9009 storm). The INJECTION guard (injectionStartArmed + injectionStartArmedAt) is TIME-based ((injectionStartArmedAt - nowNt) > 0, checked BEFORE the window math) and cleared in InjectionEvent::update() at the CLOSE - a phase jump does not invalidate it, and a garbage-basis arm's far-future armedAt keeps suppressing re-arms even after the refresh recovers the CCR - which shields injection from the immediate re-arm and delays its double-fire into the armedAt-passed next-cycle class. The close-busy storm is the injection analog that leaks through AFTER the close's update() clears the flag. NOT recorded: injection window matches suppressed by the time guard (the guard returns before the window math; recording them would re-add the per-tooth window cost the guard removes).

OPEN (2026-09-22, split data analyzed): do NOT suppress the warning. The instrumentation (commit 930d8e6bc59) logs `c9009diag coil=... counter=... fall=... dwell=... spark=... cur=... next=... off=... early=... rpm=... rev=... gapCorr=...` at SCHEDULE time when `counter - fall == 1` (tenths-of-a-degree integers, no %f). CAR DATA DECIDED IT: every running case shows `off` SMALL (0-2.6 deg) and `early=0` - the dwell is scheduled at the CORRECT angle via `onTriggerEventSparkLogic`'s current window, NOT a wrong-angle arm. The `==1` burst hits ALL FOUR coils in firing order (phases 148/328/508/688), each coil's next-cycle schedule one slot after its own fire (fire even counter, re-schedule the odd counter immediately after). `angclk inj lateArm split: guard=0 tickPast=N` in EVERY window PROVES the root class: 100% tick-past (the handoff ran late - the stall/`затык` the user called), 0% armGuard (phase-jump/resync - REFUTED by the zero guard count). The stall source (addr2line on build/rusefi.elf): the prio-3 microsecond executor callbacks preempt the prio-4 handoff - startAveraging/endAveraging (MAP, ~35 us), startKnockSampling (~25 us), watchDogBuddyCallback, onTdcCallback, and a `[noname]` 1 Hz soft-PWM `timerCallback` (~50 us). Symptom chain: executor/TMR prio-3 bursts delay the handoff -> `s_edgeTimestamp` + angle delay lands in the past -> tick-past -> TIM5 time-fallback (which fires everything fine - time-based, handoff-independent). User observation recorded 2026-09-22: the C9009/error bursts correlate with FAN activation / ISR execution on the car. The startup `counter=1 fall=0` is a false positive (fall=0 never-fired sentinel), skipped by the `fall != 0` guard. OPEN: the ~50x dwell-vs-inj tickPast asymmetry, and the exact next-cycle-leschedule trigger inside the stall - next data point is a lockstats immediately after a C9009 and a rolling rpm-annotated tickPast snapshot. Charged=0 bail=no throughout: harmless wasted spark at the correct angle, NOT a double-charge. The `prevSparkName` heuristic is fragile (option A: move the update outside the rpm gate) but that only fixes the `=4` noise, not the `=1` double-schedule.

**2026-09-23 CAR DATA (the +1 ladder build) - DECELERATION IS THE TRIGGER, and it is still 100% tickPast with the stalled-handoff cause REMOVED.** nvic confirmed 0/3/5/12/12/7 (all want strings match on-car), tim2clk healthy, injCC2 scheduled==fired exactly. The C9009 `==1` bursts (charged=0 bail=no, early=0, off=0-2.2 deg, gapCorr=38 constant) now coincide with RPM DROPS, per the user: abrupt throttle snap-off at high rpm, clutch press-in, idle load steps (fan/generator). All `angclk dwell/inj lateArm split` still guard=0 tickPast=N (dwell 5-12, inj 62-280 per ~5-8 min window). The refusal snapshot: `rem=0.5` deg, `cnt-atTick=283` ticks (71 us) - the arm ran for an event only 0.5 deg (61 us) ahead of the phase at ~1370 rpm. TWO new facts vs 09-22: (1) with the executor BELOW the handoff, the remaining stall source on the current-window path is the handoff's OWN elapsed time before onTriggerEventSparkLogic (~100-250 us of trgPostDecode), so tickPast now means 'event sits too close to the current phase for the current-window arm', not 'executor preempted the decode'; (2) the c9009diag lines show the schedule ran with the dwell target only 0.2-2.2 deg past the current tooth boundary (dwell≈6883 vs cur≈6881, off=0-22) at ~1400 rpm - the recorded second schedule is ALWAYS the CURRENT window (early=0), which means the early arm at tooth T-1 was skipped for this cylinder EVERY time (the early window [nextPhase(T-1), nextNextPhase(T-1)) = [cur(T), next(T)) actually CONTAINS 688.3, and a successful early arm would set dwellStartArmed and block the current-window schedule entirely - so 'why was the early arm skipped' is still open; candidates from the code: isReady=false, NaN dwell, or the 09-03 storm-flap path). Whenever the early arm is skipped, the ONLY remaining path at this operating point has a 0-2 deg margin (the dwell target sits right at the tooth boundary by construction: advance 709.7 + dwell 21.4 deg @ ~1400 rpm) -> structurally fragile, and on deceleration the 90-deg-averaged basis (oneDegreeUs) makes the predicted remaining margin even smaller while the teeth stretch -> the fail rate jumps exactly when rpm falls. The L9779-deceleration-signal theory has NO support in this capture (no C9002/C9007, maxTriggerReentrant=0, gapCorr stable 38, sync rate healthy): a VR-only decel anomaly would surface in rawtrg/synctrace, not in these counters - needs a rawtrg+synctrace capture around a snap-throttle-off, still open. Also open: inj opens exceed dwell starts by ~0.7-2.7% (inj fired 20007 vs dwell 19927 per window; injCC2 scheduled==fired exact) - the known double-window armedAt-passed next-cycle re-schedule candidate, unquantified. FIX DIRECTIONS (not implemented): (a) give the early window a LOOKAHEAD past nextPhase (arm dwell/inj targets up to K deg beyond the tooth boundary at T-1 - the boundary is an artifact of the RiseOnly-duplicate findNextTriggerToothAngle convention), (b) change angleClockArm for Start-kind events from 'refuse when tick-past' to 'arm for IMMEDIATE fire on TMR' (a late charge start is bounded by the charge-anchored rescue and kills the TIM5-fallback precision loss + the ==1 reschedule noise entirely), (c) shrink the handoff's pre-arm work so the current-window arm runs earlier in the tooth.
**2026-09-24 (14:51/14:53 lockstats + 2 c9009diag lines, ~505-521 rpm) - the C9009 modes are SPLIT by one discriminator: `angclk dwell lateArm split` in the SAME snapshot.** Two ==1 lines landed (Coil 1 19322/19321, Coil 3 19324/19323, 180 deg apart in phase, same rev 4830, rpm 521->504, gapCorr 36, off 6/13 tenths = 0.6/1.3 deg, early=0) in a window with dwell guard=0 tickPast=0 and sched dwell n=0 - the adjacent-slot re-arm did NOT pass through a failed TMR2 arm. TWO distinct mechanisms now proven: Mode A (09-22/09-23, mid-rpm decel) = early arm at T-1 skipped + tickPast -> TIM5 fallback; shows as tickPast>0 in the same lockstats. Mode B (09-21 + this session) = POST-FIRE phase re-anchor: fire updates signalFallSparkId + clears dwellStartArmed -> the gapCorr/phase re-anchor on the rpm drop makes the FIXED dwellAngle reappear in the current window [cur(T), next(T)) of the very next teeth (the early window at T-1 was computed on the OLD phase basis and simply did not contain the target - not a 'skip') -> onTriggerEventSparkLogic re-arms the same coil at fall+1, the arm succeeds (off 0.6/1.3 deg, lead to next tooth 4.7-5.4 deg at ~510 rpm, zero tickPast). Also extends the trigger taxonomy: Mode B fires at idle-band (~505-520 rpm) on a small load-step decel, not only at mid-rpm snap-offs. Cross-check: window-2 spark fired = dwell + 2 = the 2 wasted sparks. charged=0 class throughout = harmless. FIX CANDIDATE (2026-09-30 analysis, see docs/report.md 2026-09-30; not implemented): current-window respacing guard - refuse the arm when `engine->engineState.globalSparkCounter - output->signalFallSparkId < 2`, compared BEFORE the L671 `globalSparkCounter++` assignment, gated on `signalFallSparkId != 0` (the L697 sentinel) and ONLY in the current-window branch (`scheduleNow && !scheduleEarly`). TRAP: compare globalSparkCounter, NOT event->sparkCounter - at the guard point event->sparkCounter == signalFallSparkId in BOTH the anomaly and the normal case (the fire copied it at L190), so it reads 0 and would refuse both. Honest guard-point diffs are 1 (anomaly) and 4 (normal, == cylinderCount), NOT 0 vs 3 - the fired event's own schedule already incremented globalSparkCounter past the fired counter. Threshold < 2 cuts 1 and passes 4 (sequential) and 2 (two-wire wasted cranking on 4-cyl); a 1-cyl motor (or 2-cyl one-coil wasted) has legit step 1 -> the guard must be skipped there (NOT the general form `< cylindersCount`, which would cut the step-2 cranking schedules). PC-timestamp caveat (durable): c9009diag line pairs print ms apart in the console log while ~57.6 ms (180 deg at 521 rpm) apart in phase - text-channel buffering; never date ECU-side sub-second events by PC receive time.
**2026-09-24 (15:05:44/15:06:52 lockstats, ~900 rpm) - user-reported SINGLE jerk: the aggregates are BLIND to single-event faults.** The jerk window is mechanically perfect in aggregate (dwell=spark=2044, inj=2043, lateArm 0/0/0, split 0/0, immediate=0, CC2 delta 2049 vs 2043 opens = 1:1, tim2clk exact, executor 13/cyc by design) - a single-event spark/inj miss is ±1 in an equality counter and hides in noise; no histogram bucket above 250 us anywhere. Only elevation: angclk maxLateUs 78 -> 128 us (one fire waiting behind the handoff = 0.69 deg at 900 rpm - not felt). READING GOTCHA (durable): injCC2 scheduled/fired counters are CUMULATIVE-since-boot (angleClockResetStats() does NOT reset them; snapshot deltas = window events, ~1:1 with injection opens + cranking extras), while the angclk fired/lateArm and executor stats RESET at the END of each lockstats - an unpasted intermediate lockstats makes the pasted angclk/executor figures cover only the trailing sub-window (window them together or the CC2-delta vs angclk ratio reads ~16x off). To catch the jerk class next time: console log at the instant (C9009/c9009diag/C935x/C9002), synctrace immediately after, engine sniffer during the run, or a firmware per-cyl event ring (NT + phase) - cumulative counters cannot.
**2026-09-24 (16:13/16:43 lockstats, mid-rpm) - HOW TO READ the branch=2 (tick-past) refusal snapshot: it is EXECUTION LATENCY, not a clock or NVIC problem.** Snapshot: `branch=2 win=1 cyl=2 target=328.2 callerPh=328.1/334.1 curPh=328.1 cycle=720.0 tpd=492.0 rem=0.1 atTick=964829895 cnt=964830389 tot=2`. Decomposition (durable recipe): `rem` (0.1 deg) x `tpd` (492 ticks/deg) = 49 ticks = 12 us is how far PAST the current tooth edge the event sits (target = curPh + rem); `atTick` = edgeTs + 49 ticks is the absolute fire instant; `cnt - atTick = 494` ticks = 123 us means the current-window arm executed `494 + 49 = 543` ticks = **136 us after the tooth edge** - i.e. the event's deadline (12 us after the edge) had already passed 123 us before the arm. So the gap is the handoff's OWN in-ISR latency from the current edge to the current-window arm (scheduling tooth, arm at the END of the chain, onTriggerEventSparkLogic band ~100-250 us documented) - NOT TMR2 clock error AND NOT NVIC/bus preemption. Evidence it is not time/bus (verify these before blaming the clock): tim2clk exact (sleep T2d~NTd, busy T2d~NTd, ARR=FFFFFFFF -> PMEN 32-bit holds), `curPh == callerPh` (angle model and caller agree on phase, no divergence), `tpd` physically consistent with the c9009diag rpm (~492 ticks/deg <=> ~1350-1430 rpm), nvic all want-matches + maxTriggerReentrant/maxLockedDuration=0. atTick is anchored to the fast-EXTI-latched edge timestamp (prio 0 capture-only), so handoff ENTRY jitter cannot corrupt the tick - only the in-ISR chain lengthens edge->arm. ARM_MARGIN (4 us) is irrelevant when tick-past misses are 30x the margin.
Durable re-confirmation: the inj tickPast class is NOT dead - it returns at mid-rpm decel. 16:43 window (1766 s, 34694 cycles, ~2350 rpm eq.): dwell lateArm=2/138775 (0.0014%) but inj tickPast=759/140193 (0.54%) - the 09-23 "50x asymmetry" open item; the 09-24 14:51 idle-band improvement (inj tickPast -> 3) was rpm-regime-contingent as parked. inj fired > dwell fired by +1.02% (1418) again (the double-window armedAt-passed next-cycle re-schedule candidate, still unquantified). Every tick-past falls 1:1 to the TIM5 time fallback (sched fuel n=759 == inj tickPast); spark still fires correctly (re-armed from actual charge via angleClockArmSparkFromNow) - pure precision/lead loss, max angclk maxLateUs 150 us (a TMR fire waiting on the running handoff, the +1 ladder trade). Root cause unchanged: on m74_9 dwell/inj START angles land AT tooth boundaries by construction (advance + dwell relationships) -> when the early window is skipped the current-window arm ALWAYS has rem~0 and ANY handoff latency makes it tick-past; fix is to make the early window catch boundary targets (LOOKAHEAD past nextPhase), not to chase the current-window arm. See docs/report.md 2026-09-24 (6th).

### m74_9 trigger/spark/injection pipeline overview (FALSE build, TIM5 only)

Full chain from crank edge to GPIO for the EFI_ANGLE_CLOCK=FALSE (time-based) build:

```
PF8 falling edge (crank zero-crossing via L9779 VRS + 74HC14)
  -> EXTI fast IRQ prio 0 (~2-3 us): getTimeNowNt() + palReadLine(PF8) + queue.push()
  -> Handoff ISR prio 4 (below the raw capture at 0; ~44 us avg / up to ~1 ms tails):
       trgPreDecode: debounce, noiseFilter, isToothExpectedNow
       trgDecode:    decodeTriggerEvent (gap ratio [1.6,3.75]+[0.85,1.15], sync)
       trgPostDecode:
         rpmShaftPositionCallback -> oneDegreeUs (at trgEventIndex==0)
         mainTriggerCallback:
           handleFuel() -> InjectionEvent::onTriggerTooth():
             isPhaseInRange(injAngle, current, next)?  YES ->  schedule TIM5 start+end
           scheduleEventsUntilNextTriggerTooth() -> flush angle queue to TIM5
           onTriggerEventSparkLogic():
             isPhaseInRange(dwellAngle, current, next)?  YES -> schedule TIM5 dwell
             scheduleOrQueue(sparkAngle) -> angle queue (fires on a later tooth)
  -> TIM5 executor ISR prio 5:
       turnSparkPinHighStartCharging -> palSetPort(GPIOF, PF12/13/14/15)  [coil ON]
       turnInjectionPinHigh          -> palSetPort(GPIOE, PE8/9/10/11)    [injector OPEN]
       fireSparkAndPrepareNextSchedule -> palClearPort(GPIOF)              [SPARK]
       turnInjectionPinLow           -> palClearPort(GPIOE)               [injector CLOSE]
```

Key invariants:
- Injection END is ALWAYS TIM5 time-based (startTime + PW_nt). A late start shifts the pulse but mass (PW) is unchanged. This is why fuel is ~99% late in lockstats - expected.
- dwellStartArmed prevents double-scheduling the same dwell across consecutive teeth.
- overdwell rescue is anchored to schedule-time prediction (1.5x dwell) in the FALSE build. If the scheduled spark tooth arrives, scheduleEventsUntilNextTriggerTooth cancels the overdwell and re-schedules the real fire [tag:overdwell].
- prevSparkName tracks the sequence of dwell callbacks to detect double-charging (C9009). False positives possible when the rpm-sensor cache reads 0 during a dwell callback - see the section above.
- GPIO is single-cycle (palSetPort/ClearPort directly in TIM5 ISR). L9779 IGN pre-drivers are direct-drive (o_oe_mask=1 permanently via SPI CONTR); the MCU GPIO alone gates the coil current. L9779 OUT1..4 for injectors are the same: direct-drive, palSetPort GPIOE.

### m74_9 trigger/spark/injection pipeline overview (TRUE build, EFI_ANGLE_CLOCK=TRUE)

Full chain from crank edge to GPIO for the three-timer (EFI_ANGLE_CLOCK=TRUE) build. Validated on car at 800-6000 rpm (2026-09-01):

```
PF8 falling edge (crank zero-crossing via L9779 VRS + 74HC14)
  -> EXTI fast IRQ prio 0 (~2-3 us): getTimeNowNt() + palReadLine(PF8) + queue.push()
  -> Handoff ISR prio 4 (below the TMR fires at 3; ~44 us avg on non-scheduling teeth, ~87 us on scheduling teeth):
       trgPreDecode (~5 us): debounce, noiseFilter
       trgDecode   (~10 us): decodeTriggerEvent (gap ratio, sync)
       trgPostDecode:
         angleClockOnTooth: feed oneDegreeUs basis to angle clock
         rpmShaftPositionCallback -> oneDegreeUs update
         mainTriggerCallback (~8 us elapsed from tooth edge):
           scheduleEventsUntilNextTriggerTooth() -> flush angle queue (empty)
           handleFuel() (~13 us elapsed) -> InjectionEvent::onTriggerTooth():
             isPhaseInRange(injAngle, next, nextNext)?  YES -> angleClockArmInjection -> TMR3
           scheduleDwellEarlyIfDue() (~33 us elapsed):
             isPhaseInRange(dwellAngle, next, nextNext)?  YES -> angleClockArmDwell -> TMR2
             scheduleSparkEvent() -> scheduleOrQueue(sparkAngle) -> angle queue
           onTriggerEventSparkLogic() -> TIM5 fallback only if TMR2 arm failed
           angleClockRefresh() -> re-anchor all 4 dwell channels from fresh basis
  -> TMR2 ISR prio 3 (dwell):      coil ON + angleClockArmSparkFromNow(TMR4) + rescue(TIM5)
  -> TMR4 ISR prio 3 (spark):      coil OFF  [SPARK]
  -> TMR3 ISR prio 3 (inj open):   injector OPEN + scheduleInjectionCloseHW(TIM5 CC2)
  -> TIM5 CC2 ISR prio 5 (close):  injector CLOSE + update()
```

Key differences vs FALSE build:
- Dwell/spark/injection-start armed ~1 tooth early (2-tooth lead vs 1-tooth lead) from handoff
- Spark arm ALWAYS comes from actual charge moment (angleClockArmSparkFromNow in TMR2 ISR)
- Injection open on TMR3; injection close on TIM5 CC2 (32-bit, no 8ms limit)
- TIM5 only handles: injection close, overdwell rescue, MAP windows, WDA feed, TS
- Handoff arms all events in first 33 us; remaining ~54 us of trgPostDecode on scheduling
  teeth is post-processing (angleClockRefresh, onTriggerEventSparkLogic) that does NOT
  affect physical timing - TMR2/3/4 already armed and counting
- lockstats: sched dwell=0, spark=0 (on TMR2/TMR4); sched fuel=~0 (closes on CC2);
  injCC2 scheduled==fired in stable running (gap=0)

### MAP/misfire out of the handoff + Variant A single-window mass pipeline (IMPLEMENTED 2026-09-24) - SUPERSEDES the 2026-09-01 "MAP averaging architecture" section below

Agreed plan: docs/plan_variant_a_mass_pipeline.md. User semantics: ONE MAP window that passes through the cylinder phase regions in firing order and is "filled by the previous cylinder" - 4 closes per cycle (~180 deg apart), 4 mapPerCylinder[] records, and the next cycle's first cylinder picks up the last window of the previous cycle (continuous chain). Single averager = SensorType::MapFast; fastMapSensor2..4 + mapCombiner2 removed from init_map.cpp (SensorType enum values intentionally untouched).

**VARIANT B (D2b) IMPLEMENTED 2026-09-29 - m74_9 ONLY, via `custom_board_mapInstantAtArm` board hook (board_overrides.h, default nullopt->false; m74_9 = true):** per-cylinder INSTANT MAP at arm time for shared-plenum engines, replacing the angle windows on this board. `isMapInstantAtArm()` = isMapAveragingEnabled && hook. Mechanics: (1) the 6 kHz fast-ADC ISR early-returns in mapAveragingAdcCallback (rawMapFast is already latched by the ISR itself) - the LinearFunc convert LEAVES the ISR; (2) onFastCallback (200 Hz) variant B branch publishes MapFast = publishInstant(convert(rawMapFast)) regardless of rpm (only publisher) + isMapValid/instantMAPValue/mapPerCylinder[all]=one value; (3) scheduleNextCycleWindows + the tdcMarkCallback MAP term (`isMapAveragingEnabled && !isMapInstantAtArm()`) off - NO startAveraging/endAveraging events, executor ~13.1 -> ~4 events/cycle; (4) refreshInjectionMassForCylinder (arm time, call site unchanged) variant B branch: `mass *= convertRaw(rawMapFast) / referenceMap` via the new READ-ONLY MapAverager::convertRaw - the handoff never publishes into MapFast. Staleness cancels: engine2.cpp runs BEFORE the module publish within the tick, so mass N + referenceMap N share tick N-1's value and the arm rescale lands the mass at the arm instant. Cost per cylinder: ~100-200 ns (hard FPU) - the earlier "10-20 us" quote was a ~100x overestimate (that would be the full sensor pipeline, which B avoids). Surfaces kept: isMapValid (200 Hz), C6899 (hasEverDecodedMap), MapFast 200 ms timeout -> MapSlow fallback. init() prints "mode=instant-at-arm (variant B)". Boot-log/lockstats car verification PENDING; open: rawMapFast MLG oscillation measurement (idle/2000/4000) - if A_osc/MAP > ~3 kPa add a one-line time-based EMA (tau 2-5 ms) at the arm point. ALL OTHER BOARDS KEEP VARIANT A BIT-FOR-BIT (ITB needs the window's phase selectivity); no config/ini/tune-format change. Tests: test_map_instant_arm.cpp (6 tests, RAII MapInstantAtArmScope installs the hook directly - unit tests are not m74_9).

Mass pipeline (Variant A):
- engineState: `referenceMap` (kPa, TS channel - the MAP the 200 Hz pipeline computed the reference mass against) + `injectionMassMapBasis[MAX]` - which MAP each stored injectionMass[c] was last scaled against (INVARIANT: injectionMass[c] is consistent with basis[c]).
- periodicFastCallback: injectionMass[c] stored in REFERENCE units for all cylinders (per-cyl MapFast2/3/4 ratio block REMOVED), basis[c] = referenceMap.
- endAveraging (TIM5 executor, prio 5): `float fresh = arg->stop()` -> rescale the FIRING-ORDER SUCCESSOR: injectionMass[S] *= fresh / basis[S]; basis[S] = fresh. successor = minimal positive angle offset over cylinders[i].getAngleOffset(): 1-3-4-2 maps 0->2, 2->3, 3->1, 1->0.
- InjectionEvent::onTriggerTooth (handoff): ONE multiply `mass *= MapFast / basis[c]` via refreshInjectionMassForCylinder() - LOCAL only (never write stored state from the handoff - the 200 Hz loop and the executor own the pair). The basis makes the two updates composable: without it the single shared window would enter the mass TWICE whenever a window close and a scheduling tooth straddle a 200 Hz tick (systematic above ~4000 rpm). Non-SD modes pass through unchanged.

Out of the handoff:
- MapAveragingModule::onEnginePhase and MisfireController::onEnginePhase are GONE (they were the only real apply_all users); the per-tooth `engineModules.apply_all` call is deleted from mainTriggerCallback. The orphaned `EngineModule::onEnginePhase` virtual was then REMOVED (2026-09-24 cleanup commit) - EngineModule has no tooth hook.
- 2026-09-24 cleanup commit: SensorType values Map2/MapSlow2/MapFast2/3/4 removed (sensor_type.h), sensor_checker Map2 check removed, enum artifacts regenerated with `firmware/gen_enum_to_string.sh` (auto_generated_sensor.cpp + java_console/io/.../enums/SensorType.java) and committed together - THE repo convention for enum edits (the b4cd508590b precedent). Sensor ordinal shifts are safe because both firmware and console regenerated artifacts ship together (bundle); nothing persists ordinals. MAP console surface preserved: SensorType::Map (gauge) + MapFast/MapSlow stay.
- tdcMarkCallback (handoff) schedules the once-per-engine-cycle TDC executor event when `isEngineSnifferEnabled || isMapAveragingEnabled || misfireDetectionEnabled` (both off = identical prior behavior, no extra handoff insert). onTdcCallback (executor) calls MapAveragingModule::scheduleNextCycleWindows() + MisfireController::scheduleNextCycleSegments().
- Both planners convert angle->time a full cycle ahead via scheduleByAngle (offset = wrap(angle - tdcPosition())) - the documented option-B accel drift; they CANCEL a slot's pending event before re-arming (a re-plan under hard accel must never double-insert the scheduling_s node - the tdcScheduler revIndex2 comment in tdcMarkCallback documents exactly this hazard class).
- **PLANNER OFF-BY-tdcPosition (recorded + FIXED 2026-09-24, working tree; car validation pending)**: the old offset wrap(angle - tdcPosition()) double-subtracted - onTdcCallback fires at ENGINE PHASE 0, not at tdcPosition(): tdcMarkCallback schedules it tdcPosition() crank degrees after the sync tooth, and E = wrap(phaseFromSync - tdcPosition()) = 0 at TDC1. The correct offset is wrap(mapAveragingStart[i]) alone. Symptom on m74_9 (tdcPosition 112, samplingAngle 100-130, window 50): every window fired ~112 deg early, and below ~2375 rpm (s < 112) cylinder 1's window (slot 0) wrapped to ~708-720 deg, its 50-deg end landed in the next cycle, and the next plan's cancel-before-rearm ate it every cycle -> endAveraging 3/cyc (car-measured end/start 0.747-0.763 across five snapshots; the 09-23 per-tooth build was 4/4). Masked by the tooth-time MapFast/basis refresh (the designed redundancy), so fuel stayed clean at idle; mapPerCylinder[0] froze, the W1->mass-of-cyl3 rescale link never ran via endAveraging. FIX: windowOffset = mapAveragingStart[i] in scheduleNextCycleWindows and startOffset = windowStart in scheduleNextCycleSegments; the misfire segment trampolines moved OUT of the .cpp anonymous namespace and declared in misfire_detection.h so the tests can identify events by callback. GOTCHA hit while doing it: a namespace-scope prototype for a function DEFINED inside an anonymous namespace creates two same-signature entities -> the name becomes an overload set -> action_s::make<Func> (an 'auto' NTTP) rejects it with 'invalid explicitly-specified argument'; keep definition and declaration at the same scope. Regression tests (all green): MapAveragingModule_scheduleWindowsWithNonzeroTdcOffset, MapAveragingModule_allWindowsCloseAcrossCycleBoundary, MisfireDetection.plannerSegmentOffsetsIgnoreTdcPosition. unit tests 1163/12 (same 12 pre-existing), m74_9 BUILD SUCCESSFUL. CAR-VALIDATED 2026-09-24 14:43-14:48 (~1150-1215 rpm, the unfixed build's 3/cyc band): endAveraging/startAveraging 0.994/1.000/0.998 across the three lockstats (was 0.747-0.763), executor 13.1 events/cyc (was ~12.1, the restored close = +1/cyc), handoff and angle clock unchanged and clean. See docs/bug_map_planner_tdc_offset.md.
- Misfire: ~2N executor events per cycle (segment start/end per cylinder); each end evaluates the segment of the cylinder that ALREADY fired (semantics preserved from the old window-close crossing). Segment time is executor fire time, not trigger edge - accepted tradeoff (symmetric bias absorbed by the EMA, +/-10-100 us jitter vs 1-3 ms misfire signal at idle). Leaving idle cancels the pending segment events. Window-width configError check now runs once per cycle in the planner.
- MAP window start precision: executor-dispatched pre-planned events (us-class); the old "~100% late at the window boundary" (08-23) was an INSERT-time problem, not a dispatch problem - pre-planning fixes it without the one-tooth-ahead handoff arm (that 09-23 variant-A machinery is now deleted with onEnginePhase).

TEST GOTCHAS (durable):
- The mock executor (TestExecutor::executeAll) fires ALL due events at ONE frozen `nowNt` - a segment timed by pairing two executor events (misfire boundaries) collapses to 0 unless the test steps the clock (1 ms moveTimeForwardMs + executeActions per step) so the events fire at distinct instants.
- LinearFunc::convert REJECTS outputs outside [minOutput, maxOutput]: a test converter configured with 0/0 bounds returns unexpected for every sample - pass wide error bounds.
- EngineTestHelper::assertEventExistsAtEnginePhase matches by callback only and returns the FIRST match - useless for several events sharing one callback (the 4 MAP window starts); walk the queue with scheduler.getForUnitTest(i) and compare offsets instead.
- misfireDetectionActive is computed ONCE per cycle AT PLAN TIME - after seeding segments it turns true only on the NEXT planner pass; a test must re-plan before asserting.

Expected handoff win: ~22 virtual calls + 4x isPhaseInRange + evaluateSegment (35-70 us on scheduling teeth) -> ~2 executor inserts per cycle. Car validation pending (lockstats postDecode 50-100 us share should drop below the prior ~1.9-2.3% band; misfire live-data at idle).
**CAR DATA 2026-09-24 (14:51/14:53 lockstats, ~505-521 rpm, window-2 = 84.4 cycles of running): variant-A validated end to end.** Executor composition named by addr2line (five othercb addresses -> startAveraging/endAveraging/startKnockSampling/onTdcCallback/watchDogBuddyCallback): per cycle 3.9x startAveraging + 3.7x endAveraging + 4.0x startKnockSampling + 1.0x onTdc = 12.7 events/cyc = exactly the 4+4+4+1 design; misfire OFF on this tune (no segment callbacks); sched fuel = inj tickPast = 3 (1:1 TIM5 fallback); no overdwells. The endAveraging 23-short-of-start diff = the engine-stop tail (pending ends cancelled on stop), not a planner fault. DURABLE reading of the executor lates: 'late>=10us = 96.6-98.3%' is a THRESHOLD ARTIFACT - 89.9% of events sit in the normal 4-16 us entry+batch bucket and the 10 us line cuts through it; the ~9.5% in 16-256 us (max ~104-113 us) are batch order (co-due MAP/knock callbacks summing their maxDur 24-51 us; schedulerIsr 100-250 us share = 5.2%); 100 us at 500 rpm = 0.3 deg, knock-irrelevant at idle. Handoff tails: postDecode 50-100 us = 1.0-1.1% of teeth (vs ~7% on the 09-23 evening build) - the eviction collapsed the scheduling-tooth tail; triggerIsr avg 53.7-54.2 us (pre 5.8 + decode 10.0 + post 36.4-36.9); the ~37 us peacetime postDecode base stays ~3 us above the 33-34 us morning baseline (unattributed - sub-phase histograms, the standing open item). angclk dwell/spark/inj lateArm 0/0/3, immediate 17/84 cycles, tim2clk healthy (ARR=FFFFFFFF), injCC2 exact, nvic all match - the three-timer stack is clean at this low-rpm point. NOTE the inj tickPast improvement (09-23: 62-280/window at mid-rpm decel -> 3 here) is rpm-regime-contingent - confirm at 1300-1400 rpm before declaring the class dead.

**MAP ISR cost quantified + free-running / instant designs (2026-09-29 analysis, report.md - NOT implemented):**
- Current cost is 3 SEPARATE items: (1) the fast ADC ISR (~6 kHz) pays `m_function->convert()` on EVERY sample even with `isMapAveragingEnabled=no` at runtime (MODULE_MAP_AVERAGING is a compile flag; the convert in `MapAverager::submit` is unconditional) plus a CS lock + counter/sum while a window is open (~28% of the time) = 2-5% CPU; (2) 9 executor events/cycle (4x start + 4x endAveraging + 1x onTdc planning) = ~315-330 us/cycle = 1.5% CPU @2350 rpm -> ~3.3% @6000 (rpm-scaling) - the DOMINANT item; (3) handoff: 1 tdc insert/cycle.
- ANGLE WINDOW vs FREE-RUNNING are mutually exclusive: the 50 deg window at a fixed crank angle requires the angle at open/close (executor events = today; per-tooth scan = pre-09-23, worse). Free-running = abandoning angle semantics (window -> time constant tau). On the SHARED PLENUM (21129) the angle semantics is physically unneeded: pressure is one global slow variable, all 4 windows measure the same value; the per-cyl attribution (fill-by-previous-cylinder, successor rescale) is a virtual construct for ITB genericness; phase selectivity matters only for ITB.
- Design candidates (analysis only): D1 = free-running EMA in `MapAveragingModule::onFastCallback` (already 200 Hz via engine.cpp:603 `apply_all`, main loop NOT ISR): tau = mapAveragingDuration x oneDegreeMs reproduces the window time constant (125 ms @800, 5 ms @6000), rpm-scaled min ring N = 4 x cycle_time/5ms keeps "min over last cycle"; MapFast changes only at 200 Hz in sync with the mass write -> the basis mechanism is structurally a no-op. D2a = single instantaneous MAP at 200 Hz for all cyl (handoff multiply removed). D2b (recommended for m74_9) = per-cyl instant at arm time in the handoff: the existing fraction reads convert(rawMapFast) NOW, mass[c] = mass200 x instant / referenceMap - phase-locked per cyl. D2 = the MINIMAL pipeline: ADC ISR = raw latch only (rawMapFast already, hardware.cpp:126), no events/planner/TDC/basis-array (single referenceMap scalar).
- GO/NO-GO DATA ALREADY EXISTS: `rawMapFast` is a live-data channel in MLG. One MLG at idle/2000/4000 measures the plenum oscillation + vibration the 50 deg window was filtering; instant-design ripple = A_osc/MAP (est 4-12% at idle, estimate not measurement). <=1 kPa -> D2b clean; 1-3 kPa -> D2b + one-line EMA at the sample point (tau 2-5 ms, time-based alpha, 1 mul-add); >3 kPa -> keep the window.
- LATENCY A vs B: B (handoff) sample->injection = 0-167 us ADC age + 0-2 teeth arm lead = 0.3-2.6 ms; A adds the 0-5 ms tick phase (avg 2.5) -> avg ~3 ms. B is cheaper by EXACTLY the 200 Hz quantization (avg 2.5 / worst 5 ms, rpm-independent) - small vs the plenum time constant (tens of ms) and the 720 deg one-cycle-ahead pipeline. BONUS: B is also smoother cycle-to-cycle - the fixed engine-phase sample makes the oscillation a deterministic constant (zero per-cycle wobble, constant trimmable offset); A's tick phase wanders (200 Hz beat) -> per-cycle common-mode fuel wobble = A_osc/MAP. B wins on both metrics; A's only edge is ~1 us/cycle of handoff.
- Implementation constraints: ITB boards must keep window/angle semantics (config flag / board override, default unchanged); samplingAngle/samplingWindow/mapMinBufferLength stay unused in config (calibration compatibility, no field deletion); isMapValid/C6899 moves to 200 Hz rate-limited; window/planner unit tests rewritten (misfire planner untouched); executor 13.1 -> 4 events/cycle (1.52% -> ~0.5% CPU @2350).

### MAP averaging architecture and sniffer n/a (analysed 2026-09-01, SUPERSEDED 2026-09-24)

**How MAP windows are scheduled.** `MapAveragingModule::onEnginePhase` is called on EVERY valid trigger tooth via `engineModules.apply_all`. Since 2026-09-23 (variant A) it schedules `startAveraging` for any slot whose angle falls in the EARLY window `[nextPhase, nextNextPhase)` - one tooth ahead, the dwell pattern; the `[currentPhase, nextPhase)` window stays as the first-cycle-after-sync fallback, and `mapSampler.startArmedNt` suppresses the duplicate while the early arm is still in the future. Before that it scheduled in `[currentPhase, nextPhase)` only and startAveraging fired ~100% late at the window boundary (2026-08-23 lockstats: maxLateUs 22.7 ms); the window now starts up to ~6 deg early but ON TIME. The slot angles are precomputed in `onFastCallback` (200 Hz):

```cpp
for (size_t i = 0; i < cylindersCount; i++) {
    mapAveragingStart[i] = samplingAngle_rpm + engine->cylinders[i].getAngleOffset();
}
```

`engine->cylinders[i]` is indexed by CYLINDER NUMBER (not firing order index). For 21129 firing order 1-3-4-2 (0-indexed: 0-2-3-1) on a 720-deg cycle, the angle offsets are:
- cylinders[0] (cyl 1, fires 1st): offset 0 deg
- cylinders[1] (cyl 2, fires 4th): offset 540 deg
- cylinders[2] (cyl 3, fires 2nd): offset 180 deg
- cylinders[3] (cyl 4, fires 3rd): offset 360 deg

With `samplingAngle ~115.8 deg` at 800 rpm (from `map_samplingAngle` table, linearly interpolated):

| slot i | cylinder | window start | window end (50 deg) | crank revolution |
| --- | --- | --- | --- | --- |
| 0 | 1 | 115.8 deg | 165.8 deg | 1st (0-360 deg) |
| 2 | 3 | 295.8 deg | 345.8 deg | 1st (0-360 deg) |
| 3 | 4 | 475.8 deg | 525.8 deg | **2nd (360-720 deg)** |
| 1 | 2 | 655.8 deg | 705.8 deg | **2nd (360-720 deg)** |

All 4 windows fire every engine cycle; lockstats `startAveraging n ~= 4 x cycles/sec` confirms this (e.g. n=1461 in ~55 s at 800 rpm matches 6.67 cycles/s x 4 windows/cycle).

**Engine sniffer n/a for 2 of 4 cylinders.** `mapAveragingPin` is a single virtual NamedOutputPin; it goes HIGH at each `startAveraging` and LOW at each `endAveraging`. The sniffer records 4 distinct HIGH pulses per cycle. TunerStudio associates each MAP pulse with the injection event that precedes it in the sniffer's per-injection timeline. Windows at 475.8 deg and 655.8 deg fall in the **second crank revolution** (360-720 deg); the sniffer display does not reach that far forward from the corresponding injection events for cylinders 4 and 2, so those rows show n/a. This is a **display artifact only** - both windows fire correctly. No action required for a shared-plenum engine like 21129.

**`currentMapAverager = 0` (static, never changes - TODO in map_averaging.cpp).** All 4 windows share the same `MapAverager` instance (index 0). Each `startAveraging` call resets `m_counter` and `m_sum`, so the LAST completed window overwrites all earlier ones. `mapPerCylinder[i]` gets overwritten by the most-recent cylinder in the cycle. The `mapAveraged` value (used in the VE table) reflects only the last completed window. For a shared plenum this is harmless - MAP is nearly identical across cylinders at any operating point.

**`currentMapAverager` per-bank rotation (IMPLEMENTED 2026-09-01).** `currentMapAverager = s->cylinderNumber % SAMPLER_DIMENSION` (SAMPLER_DIMENSION=2). Even cylinders (0, 2) -> averager 0 (fastMapSensor, SensorType::MapFast -> Map -> VE table). Odd cylinders (1, 3) -> averager 1 (fastMapSensor2, SensorType::MapFast2 -> Map2). Effects:
- `mapPerCylinder[i]` correctly stored for each cylinder (was already correct - separate indices in stop()); no functional change there.
- `averagedMapRunningBuffer` still receives 4 writes/cycle (2 from each averager's stop()). With `mapMinBufferLength = 4` gives min-of-4-window buffer.
- `MapFast` (VE table MAP) updated 2x/cycle (from cyl 0 at 115.8 deg and cyl 2 at 295.8 deg). MapFast2 updated 2x/cycle (from cyl 3 at 475.8 deg and cyl 1 at 655.8 deg).
- The engine sniffer would still show n/a for cylinders in the 2nd revolution (display issue unrelated to averager count).
- **For 21129 shared plenum: marginal difference** (Map updated 2x instead of 4x per cycle; same pressure on all cylinders, so no practical fuel impact).
- **For dual-bank engines**: significant - MapFast and MapFast2 now represent independent bank measurements, enabling per-bank LTFT or diagnostics.
- **For true per-cylinder (4 separate averagers)**: requires adding MapFast3/MapFast4 SensorType values and 2 more MapAverager instances in init_map.cpp. Not implemented; SAMPLER_DIMENSION=2 is the current ceiling. To implement: (1) add `MapFast3, MapFast4` to `firmware/controllers/sensors/sensor_type.h` after `MapFast2`; (2) add `static MapAverager fastMapSensor3(SensorType::MapFast3, ...)` and `fastMapSensor4(SensorType::MapFast4, ...)` to `firmware/init/sensor/init_map.cpp`; (3) update `getMapAvg()` to a 4-branch switch; (4) register both new sensors in `initMap()`; (5) update `SAMPLER_DIMENSION` from 2 to 4 in `map_averaging.h` - the `% SAMPLER_DIMENSION` in `startAveraging` then routes each cylinder to its own averager automatically.

## Unit tests: 12 pre-existing failures to fix (as of 2026-09-01)

These tests were failing before the MAP averaging change and are unrelated to it. All 12 are in the injection/trigger scheduling area - the EFI_ANGLE_CLOCK rework changed scheduler behavior that the tests don't yet account for:

```
miscRpmCalculator              - scheduler.size() expected 4, got 3
engine.testPlainCrankingWithoutAdvancedFeatures
big.testFuelSchedulerBug299smallAndMedium
big.testFuelSchedulerBug299smallAndLarge
cranking.testFasterEngineSpinningUp
injectionScheduling.InjectionIsScheduled         - EXPECT_CALL schedule() never called
injectionScheduling.InjectionIsScheduledDualStage
injectionScheduling.InjectionIsScheduledBeforeWraparound
injectionScheduling.InjectionIsScheduledAfterWraparound
fuelControl.transitionIssue1592
OddFireRunningMode.hd
test_utils.assertEventExistsAtEnginePhase        - scheduler.size() expected 4, got 0
```

Root pattern: tests expect injection/spark events on TIM5 scheduler (`engine->scheduler.size()`) but under `EFI_ANGLE_CLOCK=TRUE` those events moved to TMR2/TMR3/TMR4 hardware comparators and no longer appear in the TIM5 queue. Fix: either run the tests with `EFI_ANGLE_CLOCK=FALSE` (guard the failing assertions) or update expected event counts and locations to account for the three-timer architecture. Do NOT disable these tests - fix the assertions.

## m74_9 / AT32F435: PB14 has NO plain PWM channel - ETB PWM uses TIM12_CH1

PB14's timer options on AT32F435 are only the *complementary* outputs TIM1_CH2N /
TIM8_CH2N (rusEFI's `stm32_hardware_pwm` cannot drive those - it never sets the
CCxNE/MOE bits) and **TIM12_CH1** (plain). So the m74_9 ETB PWM pin (PB14) has a
hardware path ONLY via TIM12: `STM32_PWM_USE_TIM12=TRUE` + `STM32_TIM12_SUPPRESS_ISR`
in the at32 mcuconf, and `case Gpio::B14: {&PWMD12,0,9}` (AF9) in
`stm32_pwm.cpp::getConfigForPin`. Without this the ETB falls back to soft-PWM on the
microsecond executor (the 2026-08-23 16:50 lockstats: a single self-rearming othercb
fired 63130/63171 executor events, 29% >=10us late, max 370us - the soft-PWM
`timerCallback`). `stm32_hardware_pwm` only writes CCR duty (no notifications), so
suppressing the TIM12 ISR is correct. Durable diagnostic gotcha: ALL soft-PWM
channels share the ONE static `PwmConfig::timerCallback`, so the executor's
`otherCbStats` (dedup by address) collapses them into a single entry - use
`printPwmStats()` (per-channel `executorFireCount`) to name the flooder.
- **Fan PWM on m74_9 (2026-09-22 analysis): hard-PWM impossible through the SBC; the 1 Hz `[noname]` soft-PWM channel is the USER'S LUA script.** Fans are relays: fanPin/fan2Pin = L9779_OUT_15/16 with fan1/2PwmEnabled="no" in 21129.msq - the relay path (FanController::onSlowCallback 20 Hz -> L9779::writePad flag+thread-wake, SPI in the l9779 thread) creates no PwmConfig and does not load the executor. OUT15/16 are CONTR-SPI-only SBC outputs with NO parallel MCU input (IN5/6/7 = PG7/PG5/PG6 reach only OUT5/6/7, buzzed 2026-09-08), and GpioChip::setPadPWM is unimplemented in l9779.cpp (default -1) - so any fan-PWM attempt falls back to soft PWM = one SPI CONTR write per phase toggle on the executor, which is verboten; keep fan PWM OFF until a rewire. A hard-PWM move needs a free MCU pin with a timer channel + external MOSFET driver (TIM12_CH2 = PB15 is taken by etbIo[0].directionPin1), AND a code change: FanController::initPwm uses startSimplePwm which never tries MCU hard PWM for on-chip pins - it must switch to startSimplePwmHard like the ETB. The exactly-1 Hz soft-PWM channel in lockstats is the user's Lua startPwm (lua_hooks.cpp clamps freq<1 to 1 Hz); note also that PwmConfig::m_name is never set from the startSimplePwm msg (constructor leaves "[noname]"), so printPwmStats cannot name channels - a known diagnostic gap.
- **The AT32F435 APB2 timers do NOT double: TMR10/TMR11 run at PCLK2 = 144 MHz (measured at runtime via the NT domain, 2026-08-30 23:00: 3405 TMR10 ticks per 27 ms of NT = 7.9 us ticks).** The fork's STM32_TIMCLK2 = PCLK2 x 2 = 288 MHz is wrong; the authoritative ChibiOS-Contrib AT32 port has no timer-doubling concept and the AT32 CRM CFG has no timer x2 bit (APB1 timers DO double - TMR2/TIM5/TMR7 at 288 MHz, NT 4 MHz, physics-validated). Both the old NT-anchored measurement (newPsc = acDelta*144*16/ntDelta cancels the input rate) and the SysTick-anchored re-measure (the virtual system tick is itself timer-derived - SYSTICKv1 LLD, ST_CLOCK_SRC = STM32_TIMCLK1) inherited the fork's wrong x2 assumption and printed ~288. **The durable rule (2026-08-31, after the WDA saga): never build precise one-shot timing on an APB2 timer - use an APB1 timer that shares the NT (TIM5) clock, and derive its PSC from an NT-domain ratio measurement (exact by construction).** For APB2-timer-based timing that CANNOT move (ICU TMR13), scale by an NT-measured real tick; never trust TIMCLK2.
- **Bench chip WDA window (2026-08-30 final state):** the bench L9779 is the 39 kHz variant (CONFIG6 bit1 ignored) - with RESPTIME=10 the window is [25.9, 38.5] ms, center 32.2 ms; at 27 ms it flags TO_EARLY and EC oscillates 4..7. The delay clamp is [17, 38] so the +-5 ms verdict adaptation can reach the 39 kHz center. A 64 kHz chip (the car) has [15.8, 28.4] ms and walks down to 22 ms on NO_RESP. With the self-calibrating arm the chip ACCEPTS: EC marches 7 -> 1 and the power stage re-enables (WDA RECOVERED).

## m74_9 / Itelma ETB: TLE9201 enable chain (ETC_EN) and the inverted-disable gotcha

The TLE9201 H-bridge DIS pin (11) is active-low at the chip, but on m74_9 the MCU-side enable is ACTIVE-HIGH and inverted through a transistor: PB13 (ETC_EN) -> Q5A (MUN5311DW1 NPN, inverts) -> DIS pulled up to +5V (R23). PB13 high = Q5A on = DIS low = bridge enabled. Consequences:

- **rusEFI's disable-pin mechanism cannot express this**: `DcHardware::start()` calls `OutputPin::initPin(msg, pin)` with hardcoded `OM_DEFAULT` (pin low = enable) and there is NO `disablePinMode` config field (checked `dc_io` in `rusefi_config.txt`). Assigning `disablePin = B13` would keep DIS high (tristate) whenever the firmware thinks the bridge is enabled. Boards with an inverted enable chain must drive the enable GPIO directly from board init (`m74_9_boardInitHardware` sets PB13 high); the runtime disable is then PWM=0, on which the TLE9201 coasts.
- **Boot is safe by construction**: PB13's weak pullup (~40k) against Q5A's internal 10k base-emitter divider leaves ~0.66V at the base - below Vbe, Q5A stays off, DIS is pulled to +5V, outputs tristate until firmware drives PB13.

The L9779 WDA output (pin 38) nets to ETC_WD -> Q5B -> DIS as a redundant hardware kill (L9779 algorithmic watchdog can cut the bridge); likely depopulated ("not soldered" near R20). The KiCad netlist disagrees with the physical board (KiCad says DIS -> +3V3, physically +5V via R23) - trust 0-ohm measurements over netlist Y-positions.

### Cranking-time blade drops: WDA watchdog path RULED OUT, PB13/3.3V side is the prime suspect (2026-08-23)

Measured on the car (log efi_log_2026-08-23_11_42_36_849): the new TLE9201 warning fired twice during cranking with HEALTHY L9779 counters both times - `ec=4 wda_int=0 ok=1007 fail=0` and `ec=4 wda_int=0 ok=123 fail=0`. ec=4 is the watchdog's healthy floor (EC starts at 6 after reset and decrements per correct answer), fail=0 since boot. So the EC>4 -> WDA-low kill chain is NOT the cause of the cranking drops, and the L9779 was not reset (EC would read 6). The battery is also clean: it dips to 10.7 V only at starter inrush and is back at 12.2 V ~2 s BEFORE the DIS drop in the 11:43:16 event - a plain battery sag does not explain it.

Since DIS is held low by Q5A whenever PB13 is high (independent of the 5V rail), DIS-high means Q5A stopped conducting: the prime suspect is a 3.3V MCU-supply dip during cranking that drops PB13's GPIO drive while the core keeps running (no reset lines at the drop instants; logs/VRS ramp keep flowing). Secondary suspect: the Q5B/ETC_WD chain, IF it is actually populated, and its base pullup sags on the 5V rail. The drop is INTERMITTENT - not every cranking produces the 0x5C (user-confirmed 2026-08-23): the 11:44:13 event recovered in ~0.8 s right at the catch (engine started fine, blade limp at the closed stop is harmless for starting), while the 11:43:16 event showed no DF until the next power cycle (starter held longer / key-off; note the tle9201 diag thread also stops polling when isIgnVoltage() is false, so 'no DF' can be a polling artifact).

Open diagnostic steps (hardware, not done): buzz Q5B/R20 population; scope PB13 and DIS during cranking in the car; firmware-side option - add PB13 GPIO readback + key_on_status + VREFINT (AT32 internal 1.2V bandgap shows 3.3V dips) to the warning line.

### UPDATE 2026-08-24 (10:04 and 10:52 car-session logs): the WDA kill chain IS real - two coexisting drop modes

Full taxonomy across 14 blade-drop warnings (9 in efi_log_2026-08-24_10_04_00_849, 5 in efi_log_2026-08-24_10_52_50_618):

- **Mode A - healthy WDA, 8 of 14**: `ec=4 wda_int=0 fail=0` (or ec=3). DIS high with the watchdog floor untouched -> the PB13/3.3V-dip (or Q5B sag) path from the 2026-08-23 note. Still the majority in session 1.
- **USER HARDWARE FACT (2026-08-24, recorded verbatim)**: the throttle-blade enable chain is supplied from BOTH the L9779 and the AT32 - if either one stops supplying, the blade dies. In the observed drops it is the **L9779 side that stops supplying** (user's determination from probing the board). This means Mode A events are an L9779-side supply/rail problem (its 5V rail / ETC_WD drive sagging), NOT the AT32 PB13 GPIO drive, and the Q5B/ETC_WD chain is populated and functional (it is the L9779's half of the kill chain).
- **Mode B - VDA kill, 6 of 14**: `ec=5..6 wda_int=1`, the answer landed outside the ~12.6 ms window often enough that EC crossed 4 and the L9779 forced OUT1..4 + IGN1..4 off in hardware. Session 2 was 4 of 5 mode B (105531.782: `ec=3 miss=10` then 1 ms later `ec=5 wda_int=1 miss=11`, 0.7 s later C9351-C9354 all four coils overcharge + engine stopped). The `miss` counter is a THREAD-scheduling symptom (l9779 driver thread, NORMALPRIO+12, answers late under cranking/catch workload), NOT an EXTI/ISR problem - see the trigger taxonomy section. One event shows `ec=6 ok=3 miss=1`: EC starts at 6 on chip reset, so a kill can re-latch immediately after an L9779 reset.
- The 105531 sequence also shows the DIS line oscillating within ~1 ms (Diag 5C -> DF -> 5C with Open Load toggling) - consistent with a rail transient rather than a latched state.

So the user's 2026-08-24 hypothesis "watchdog not fed in time" is CONFIRMED for ~40% of the drops and was the dominant mode of the second session. Both modes need fixing: (A) is hardware/rail, (B) is firmware thread timing under cranking load (the 12.6 ms window is 100x tighter than any thread period; a single late wakeup pair can kill).

- **The ДПКВ (crank VR) path also lives inside the L9779**: sensor AA1/AB1 -> 10k -> L9779 VRSP/VRSN (pins 6/7) -> internal VRS conditioner -> OUT_VRS (pin 8, open drain) -> 74HC14 -> PF8. If the L9779 stops being powered (or its rail feeding the 74HC14 sags), the crank signal disappears -> no teeth -> decoder silence -> C9002/C9003 and engine stop, with the MCU still running. IGN1..4 pre-drivers are in the L9779 too, so spark dies with it. Note the WDA kill (EC>4) itself does NOT stop the VRS conditioner (analog front-end keeps conditioning while the chip is powered) - a chip power/brown-out is the scenario that kills the crank signal.
- **Silent chip reset has NO runtime heal path (code-confirmed 2026-08-24)**: `need_init` is set only in `L9779::init()` and never re-raised at runtime (the thread comment even says "flag can be raised again during init" - but nothing raises it). The VRS ramp re-arm (`vrs_configure()` + `vrs_step=0`) fires only on `stoppedLongEnough` (500 ms) or `ignitionOff`. So after a brief L9779 power drop at 3000+ rpm the chip runs on its reset-default VRS config (which per the driver comment "lets VR noise storms through") while the ECU believes the ramp is at step 3 - no self-healing until the next engine stop. `chip_init()` does re-run `vrs_configure()`, but that writes the step-0 START config; if a heal path is added it must re-apply the step matching the CURRENT rpm, not step 0.
- **UPDATE 2026-08-24 (18:04 log): a runtime heal now EXISTS and the power-event root cause is confirmed by the chip's own flags.** DIA10=0x8F right after a throttle blip = OV_RST + VDD5_OV + V3V3_UV + TNL_RST: the L9779's internal regulators tripped (5V overvoltage, 3.3V undervoltage, smart-reset) -> config wiped, OUT_DIS=1, drivers off. See the OUT_DIS heal section below. **The L9779WD-SPI IS the board's voltage regulator** (SBC): 5V precision regulator (linear, EXTERNAL NMOS pass element driven via charge pump from pin CP, 400 mA, +-2%) -> 3.3V regulator (from VDD5, 100 mA, feeds the MCU) + 2x 5V tracking sensor supplies VTRK1/2 (100 mA each). VDD5_OV recovery per datasheet: send START again + write the CONTROL registers; the VDD5_OV flag itself does NOT inhibit switching on. OV_RST = power stages cut due to BATTERY overvoltage (VB transient > tVBOV1/2), CRK_RST = reset generated by VDD5 undervoltage, TNL_RST = reset generated by the TNL time counter (smart reset). Hardware suspects for the 5V overvoltage transient: the external NMOS + charge-pump cap on CP, VDD5/V3V3 decoupling, VB transients (alternator/starter).
- **The drop itself is nearly invisible in the logs**: there is no dedicated "chip lost/reset" print; DIA10 reset flags (V3V3_UV/CRK_RST/TNL_RST/OV_RST) were NEVER observed in either session - `dia10=0x50` (F1|F2 bits) in every warning line. The flags are cleared by the read and the diag poll is ~100 ms, so a reset shorter than the poll window leaves no trace. The only direct evidence of a chip reset in the logs is the 110810 event: `ec=6 wda_int=1 ok=3 miss=1` (EC=6 right after reset, 3 correct answers, 1 miss).
- **MFS writes near the late-session kills**: settings writes of 168 ms each at 110424/110649, WDA kills at 110428/110747/110810 (ec=5/5/6). 168 ms of flash stall on AT32 (no read-while-erase) spans ~13 VDA windows - a write landing between two wd_feed calls alone can explain an EC climb. No MFS write correlates with the 105531 kill though.
- **The `miss` counter proves wakeup LATENCY, not SPI starvation**: `ok` climbs by thousands (packets DO go out), only the answer TIMING occasionally lands outside the ~12.6 ms window. What delays a NORMALPRIO+12 thread past 12.6 ms is not yet measured (no lockstats in the logs) - candidates: trigger-decode ISR time at cranking (44 us/event, noise bursts), MFS flash stalls, thread contention. Needs the max-thread-latency instrumentation.

### WDA feed: TIM5 executor (2026-08-24) -> TMR10 one-shot (2026-08-30) -> **TMR7 free-run (2026-08-31, FINAL): the feed now runs on an APB1 timer that shares TIM5's validated clock, free-running like TIM5**

`l9779.cpp`: the VDA query-answer feed runs as a one-shot TMR10 ISR (direct registers, NO GPT driver - the GPT build bricked the bench twice: the fork's `chSysLock`/`__dbg_check_lock` HALTS when the kernel is already locked). `wdaTimerInit`/`wdaTimerArm`/`wdaTimerStop` are plain register writes; the bare VectorA4 handler clears UIF, disarms, measures the fire-to-fire period in NT ticks and dispatches `L9779::wdFeedFromExecutor`, which re-arms via `wdArmIsr`. A late thread wakeup can no longer miss the answer window (a THREAD-starvation symptom was the original kill mode). Key points:
- The executor exchange uses ISR-safe polled LLD SPI only: `spiSelectI`/`spiUnselectI` (I-class, all CS modes) + a BOUNDED poll (1 ms of NT ticks -> `wd_poll_timeouts`, frame fails instead of spinning; DWT CYCCNT is NOT enabled on the AT32 port, so the bound is NT-based) - NO `spiAcquireBus` (mutex), no `spi_lld_start` (config persists from the thread's `spiStart`, bus is dedicated, config never changes).
- **ISR priority = 5, BELOW the trigger handoff (4), per user directive ("нужно было понизить приоритет"):** the old executor feed (priority 3) preempted the handoff for ~100 us per cycle and delayed spark scheduling. The handoff can now preempt the burst mid-frame - harmless (SPI clock just pauses; tlead/tcsn are minimums, the chip has no max) - and the 12.6 ms window absorbs it.
- **TMR10 CLOCK, VERIFIED BY MEASUREMENT (2026-08-30 late evening):** TMR10 ticks at 288 MHz = PCLK2 x 2 (the fork's `STM32_TIMCLK2` is RIGHT: the boot print `TMR10 measured 20005/40010 NT ticks, input 288 MHz (PSC 143 -> 287)` is a direct NT-domain counter comparison, and the final-rate check prints 10000/40000 = exactly 1 MHz). The earlier "144 MHz" conclusion (the 13:04 run: PSC 287 armed 21.92 ms fired at 43.8 ms) was WRONG on two counts: that build predates the EGR|UG ARR latch (the fire point stayed at PR=0xFFFF), and the wall time was stretched by the bench debugger halts - the reading was an artifact of the un-latched ARR, not a slow clock. `wdaTimerInit()` still MEASURES the rate at init and programs the PSC for exactly 1 MHz on any silicon - the measurement is cheap and makes the PSC correct even if another AT32 part differs. A wrong PSC is visible in the `pins` liveness history: `per=` must track `delay` (22 ms -> ~22000 us).
- **Reset self-heal:** a system reset kills the TMR10 peripheral while the RAM flags survive (the bench debug resets do exactly this) - the old TMR10 build then fed nothing forever. The driver thread's 1 Hz block re-arms (`wdArmThread`) whenever `wd_running && !(CR1 & CEN)`; the feed ISR re-arms at its end, so this only fires on a genuinely dead timer.
- Bus arbitration: **CRITICAL correction (2026-08-24, post-brick) - the feed (ISR) can preempt the thread mid-batch; a critical section does NOT help when the ISR is kernel-priority, and the feed must never land in `spiStart()`'s SPE=0 window.** The batches are serialized by a flag: `volatile bool spi_busy` set for the whole thread-side batch in `spi_rw`/`spi_rw_array`; the feed checks it in `wdFeedFromExecutor()` and defers 1 ms. The flag write is a single atomic store and the thread only resumes after the feed ISR completes, so the check-then-burst is race-free at ANY ISR priority. Additionally `spi_rw`/`spi_rw_array` call `spiStart()` only ONCE (`spi_configured` guard) - re-running it re-executes `spi_lld_start()` which clears SPE before re-enabling, and `spi_lld_polled_exchange()` busy-waits on RXNE: with the peripheral disabled RXNE never sets and the ISR spins forever -> board bricked right after boot (no fuel pump, no console). The diag refresh is CHUNKED (3 registers per 7 ms thread pass) to bound the `spi_busy` window; `chip_reset()`'s `chThdSleepMilliseconds(3)` is NOT under any lock.
- First feed is kicked by the thread after `chip_init()` (+17 ms, so the first burst's BYTE0 lands inside the first answer window); failures re-arm in 10 ms, success in `wd_delay_ms` (window center). The feed survives a silent chip reset (keeps answering; `ec=6` in the counters is the reset signature).
- **The feed is a SINGLE atomic 4-byte burst per cycle (reads + RESP_BYTE3..0 back-to-back in ONE callback), NOT the old prepare/BYTE0 pair.** Root cause of the 19:09 `ec=7 ok=950 miss=2` failure: the chip tracks response progress in the 2-bit RESP_CNT counter and compares EVERY received byte against the expected byte of the CURRENT position. The two-phase scheme left a 5 ms gap in which a cycle could end unanswered; the late BYTE0 is then compared as if it were BYTE3 -> every subsequent byte is off by one position forever. The single burst cannot desync: RESP_CNT resets at every sequencer run. Also note `wd_ok_cnt` counts BYTE0 frames SENT without SPI error, NOT answers accepted by the chip.
- Cost: ~100 us of ISR time (8 frames) every ~28 ms at priority 5 - the handoff is NOT delayed by it (that was the point); the executor is no longer involved in the feed at all.
- **Decision history (kept for context):** the first TMR10 detour (GPT driver -> direct registers -> CONFIG6 bit flips -> 39 kHz re-tune) was abandoned 13:30 and the feed reverted to the executor; the car drove that build. The whole saga's root causes are now known (2026-08-30 evening, bench-verified): (1) the old wdaTimerArm wrote ARR without an EGR|UG latch - on the AT32 PR is preload-only, so the fire point stayed at the init PR=0xFFFF and the "timing never matched any datasheet model"; (2) the bench debugger halts the core ~50% of the time (DBGMCU pauses APB2 timers), stretching the 21.92 ms armed interval to 42-55 ms of wall time - every session's per/late anomaly since 13:10 was this, not the timer. The final build prints "TMR10 final rate 10000/40004 NT ticks = 1 MHz" at boot and runs cnlat=2-8us/addr_err=0/fail=0/miss=0 on the bench. CONFIG6 bit1 did not change the observed time base (0x06 and 0x04 ran identically) - the chip's f_clk is not what the datasheet comment said.
- **The reload storm (fixed 2026-08-30 late evening, commit cb2759705b3): EC=7 + WDA_INT is NOT a permanent latch - NEVER SW_RST on it.** Every bench debugger halt leaves EC=7 behind (the chip's WDA cycle runs on ITS OWN oscillator, so while the core is frozen the cycles expire unanswered and EC climbs), and the old latch-triggered `need_init` then SW_RST'd the chip every ~220 ms forever: each SW_RST wiped the chip's reply pipeline while the MCU's `rd_pending` queue kept stale entries -> post-reset replies misattributed -> `addr_err` flood (30% of frames), REQULO-miss `fail` storm, and the chip_init/VRS re-init triple the user saw as the endless reload. Evidence it is not a latch: in the 19:14 log the question advanced (0x0 -> 0x4 -> 0x8 -> 0xD) for minutes with miss=0 wrong=0 - the chip WAS accepting answers. The chip self-heals: a correct atomic burst is accepted at any later cycle and decrements EC. Fixes in the commit: (1) the latch -> SW_RST trigger is REMOVED (and the wrong-value-burst SW_RST escape was removed the same night - the feed NEVER resets the chip at runtime; only the ignition key-on transition re-inits it); (2) `chip_reset()` clears `rd_pending_cnt/head` - the chip's reply pipeline is gone with the reset, so the stale MCU-side queue must go too; (3) `wd_prev_cycle_clean`: the REQUHI timing verdicts (NO_RESP/RESP_TO_EARLY) are applied to the delay adaptation ONLY when the previous cycle went out as one clean atomic burst (the 19:02 session walked the delay the WRONG way - 22 -> 17 on NO_RESP - chasing verdicts from a scrambled stream); fail/defer/cnt_bad/wrong-value cycles clear the flag and reset the consecutive-fault counters. WDA_INT itself is STICKY (stays 1 after EC recovers to 4) and harmless - `ec=4 wda_int=1` is a healthy chip with a stale kill flag, not a fault.
- **The 39 kHz window + FIFO desync, PROVEN by the event ring (2026-08-30 late night, commit 89f688eb0e0):** the bench chip runs ~39 kHz (CONFIG6 bit1 ignored), so the RESPTIME=10 window is [25.9, 38.5] ms and the 22 ms feed answers EARLY every cycle; the chip rejects SILENTLY (its TO_EARLY/NO_RESP flags are cleared by the next sequencer run before our next read - reqhi stays 0xC0 forever) and EC saturates at 7 - the whole ec=7 mystery. The chip's question is RANDOM per cycle - NOT an acceptance detector. Adaptation now: EC-saturation walk (ec==7 on clean, un-halted cycles for 6 cycles -> delay +5, reverse at clamps, hold when ec<7; 27 ms sits inside BOTH candidate windows; halt detected via the never-frozen TMR11 wall period > 2x delay). A second root cause: `spi_validate` matched replies to requests by FIFO POSITION - one skipped reply (chip busy) = permanent off-by-one (the 20:20 dump: 23% addr_err, REQUHI bytes 0xC0/0xC2 read as REQULO -> fake req=2/0 ec=4 int=1, fail flood). Fixed: content-addressed matching (the reply's own sub-address field finds its request anywhere in the queue; unknown replies are dropped without popping) + a stale-entry guard (>4 queued reads at the feed's batch start = accumulated skips -> clear the queue).
- Console noise (user request): the crash marker / Reset Cause pair prints ONCE per boot (`reprintPendingBootReport` removed); the 1 Hz `l9779 wda:` liveness line no longer prints - the last 10 one-second samples live in a ring buffer dumped by the `pins` diagnostic (`L9779::debug`); the chip_init reload lines (RESPTIME readback / VRS / OUT_DIS cleared) stay as-is. Also in `pins`: a per-cycle event ring (64 cycles: NT-ms, req, ec, int, requhi, delay, halt/burst flags) + EC-transition counters (ecUp/ecDown/ecSame/reqChg) - the diagnostics that proved the 39 kHz story.
- **THE FINAL WORD (2026-08-30, commit 7bf3877b66a): the RESPTIME write does NOT take effect - the chip keeps its DEFAULT ~[99.4, 112] ms window (64 kHz).** Proven: the EC walk swept the whole 15..55 ms range with EC never dropping below 7 at ANY delay while the chip kept flagging the answers too EARLY even at 55 ms. The only proven-healthy lock in the entire saga was 2026-08-24's ~115 ms feed - with the DEFAULT RESPTIME. So: RESPTIME is no longer written (chip_init/heal keep the chip's reset default 0x3f, the stock never touches it either), the feed runs at ~105 ms (INIT 105, walk range [85, 195] covering 64 kHz [99,112] and 39 kHz [163,184]), and the TMR10/TMR11 tick is 250 kHz (4 us) - the 16-bit ARR at 1 MHz caps at 65.5 ms, too short for the ~105..195 ms periods. The per/late/cnlat prints scale by 4. The EC walk converges slowly at the long cycle (~0.7-1.2 s per 5 ms step) - fine for a boot-time search.
- **BENCH CHIP ACCEPTS, EC-DECREMENT BROKEN (2026-08-30, post-power-cycle, commit 86b436f657c):** the bench chip's EC pins at 7 and never decrements - a partially broken chip (user's own suspicion), invisible on SPI. CORRECTION (21:07 dump): the question-advance rate (reqChg) is NOT an acceptance proof either - the question is not a deterministic counter (one value has several different successors in the ring) and its rate drifts with the chip's own internal clock (49 ms -> ~1 s -> 159 ms across sessions, speeding up as the chip warms after a power cycle). The bench chip therefore gives NO usable health signal at all: EC broken, no flags, question = internal noise. The bench can only validate the feed MECHANICS (fail=0, addr_err~0, miss=0, wrong=0, no reloads, delay frozen at the proven 105 ms); the health verdict is the CAR (the wire bytes are identical to the 08-24/08-26 build that showed ec=4 there).
- Still open: the chip-side WDA cycle length on the CAR (the bench chip may be 39 kHz or 64 kHz with a quirky RESPTIME register - the EC walk finds the window either way: it starts at 105 ms and walks within [85, 195]).
- **RETRACTED (2026-08-31, user fact): the bench has NO debugger - the Java console is the only runtime tool. The DBGMCU APB1/APB2 pause bits only gate timer clocks when a debugger halts the core, so they are inert on the bench.** The 23:37/23:42 TMR7 sessions' 2x period is therefore NOT halt-stretch: init measured TMR7 at exactly 288 MHz (twice), while runtime logs show per=53.9..69 ms for a 27 ms arm (exactly 2x..2.56x, late = per−27 ms, cnlat=4 us - ISR prompt, the wrap itself late) and ok-rate ~58 ms wall/feed -> effective input ~130 MHz. TIM5/TIM2 (32-bit, PSC 71) stay coherent; the drifting ones are the 16-bit basic timers (TMR7 now, TMR10 in the saga - same ~144->112 MHz signature, so the saga's "APB2 does not double" numbers were likely THIS, not halt pollution). OPEN -> DONE (2026-08-31): `pins` now ends with wdaTimerCrossMeasure - a DWT->CYCCNT(HCLK)-anchored three-way cross-measurement (NT vs CYCCNT, TMR7 vs CYCCNT in one ~10 ms window with the WDA ISR masked; the virtual tick vs CYCCNT in an unmasked ~100 ms window; plus a CRM register dump). FIRST RESULT (11:38 bench): NT 4 MHz, TMR7 250 kHz / input 288 MHz - EXACT at runtime; CFGR/PPRE correct; ARR=7979 -> the delay walked 27->32 ms (the chip IS reporting verdicts now). Two discoveries: (1) the ChibiOS system tick on this port runs on the CORE SysTick, NOT TIM2 - STM32_ST_USE_TIMER=2 in the mcuconf is not honored (TIM2 sits clock-disabled, PSC=0, and the vt froze when the core SysTick was disabled); so the saga's "virtual tick is TIMCLK1-derived" claim is wrong and the old SysTick-anchored TMR10 measurement was valid after all. (2) the first tool version hijacked the core SysTick and did NOT restore LOAD - it broke the kernel tick until the next reset; replaced with DWT->CYCCNT (one-time enable, zero disturbance). STILL OPEN: whether per= is still 2x in this build (the paste lacked the wda[0..9] liveness lines) - if per=2x while the cross-measure says 250 kHz, the stretch is a counter-stall mechanism, not the clock. Kept in code: TMR7's DBGMCU pause bit SET (same bit state as TIM5 - coherent under any future debugger, inert without one) and the cause-agnostic on-time gate (off-time cycles carry no chip-window phase, verdicts ignored).
- **FINAL (2026-08-31): the TMR10 one-shot is GONE - the feed runs on TMR7 (APB1).** The whole TMR10 patch series (measured-rate init -> SysTick re-measure -> runtime re-calibration -> freeze-walk servo) was symptom treatment of one structural fact: **the AT32F435 APB2 timer clock domain does NOT double and drifts run to run (TMR10 effective input measured 144..117 MHz across runs), so no PSC calibration can make an APB2 one-shot reliable - use APB1 timers (TMR2/TIM5/TMR7) that share the physics-validated NT clock.** TMR7: basic timer, own vector IRQ 55 (Vector11C, VERIFIED as a strong symbol in the linked ELF and in the .vectors table at 0x0800811C), GPT FALSE so it is free. `wdaTimerInit()` programs PSC = acDelta*(143+1)*16/ntDelta-1 measured against TIM5 -> exactly 250 kHz (4 us = NT/16) BY CONSTRUCTION (same clock domain, so the ratio is exact - the old "circular measurement" objection only applies ACROSS clock domains). The arm is a plain (intervalUs+3)/4 count, no runtime re-calibration. Freeze-walk and the question-following are REMOVED (the chip's question is internal noise, NOT an acceptance signal); delay policy = RESPTIME=10, init 27 ms, clamp [17, 38], REQUHI verdicts only (+-5 ms, NO_RESP checked before RESP_TO_EARLY, gated by wd_prev_cycle_clean). 27 ms sits inside both chip windows; verdicts walk the car down toward 22 ms and the bench up toward ~32 ms. The bench can only validate mechanics (per=/cnlat stable, fail=0); the health verdict is the car. "Never trust TIMCLK2" stays partially relevant for APB2-timer-based timing that CANNOT move (ICU TMR13) - there, scale by an NT-measured real tick.
- **ANSWERED (2026-08-31 12:00, this commit): the 2x per= is the STOP/RE-ARM cycle, NOT the clock - TMR7 is now a FREE-RUNNING auto-reload timer (the TIM5 pattern).** The 11:50 pins dump settled it: the cross-measurement prints EXACT clocks (ST 100 ms/28800000 HCLK cycles, NT 3.9 MHz, TMR7 tick 250.1 kHz) WHILE the live feed runs per=57.9..72.5 ms for a 27 ms arm (2.1..2.7x, late = per-27 ms exactly, cnlat=4 us), plus a wda[4] per=1100us outlier (spurious immediate UIF from the arm sequence's EGR|UG vs SR=0 race) and a minimum per of exactly 2x. The counter ran perfectly when not being re-armed every cycle. **DURABLE INVARIANT: on AT32, do NOT stop/re-arm a basic timer every cycle for periodic one-shot work - free-run with auto-reload and fire on UIF; change the period by latching a new ARR via EGR|UG (PR is preload-only).** The fix: started once (boot kick / post-reset self-heal full start), the ISR clears UIF and dispatches but NEVER disarms, `wdaTimerArm` latches a new ARR via EGR|UG ONLY when the period changed (unchanged = no-op, phase preserved, no spurious UG-UIF; the UG re-inits CNT so a changed period keeps the exact from-now semantics - the 1 ms/10 ms defer-retry and the +-5 ms REQUHI adaptation work unchanged), CEN stays 1 while the feed runs (the thread's !CEN liveness heal can now only fire on a genuinely dead peripheral). The on-time verdict gate stays as the cause-agnostic safety net and should now idle at ratio~100%. Print bug fixed: the cross-measurement's TMR7 "input MHz" divided by 10000 instead of 1000 ("28.7" -> "287.8 MHz"). ALSO: the TMR10 saga's "APB2 does not double / drifts 144..117 MHz" numbers are now fully retracted as clock evidence - the identical `wdaTimerArm` stop/re-arm code produced them; APB2 absolute rates remain unproven, only APB1-timer rates are validated (NT physics + DWT CYCCNT). Validation: compile.sh m74_9 BUILD SUCCESSFUL; bench expectation per~27 ms, ratio~100%, stretch=0, delay walking, EC<=4 no KILL - the health verdict is the car.
- **THE REAL ROOT CAUSE (2026-08-31 12:19 bench, this commit - supersedes the stop/re-arm answer above): the 2x period is the SLEEP-MODE CLOCK GATE, and the stop/re-arm theory is WRONG.** The free-run build still measured per=2.1..2.6x while the masked cross-measurement printed exact clocks in the same dump. Found in the fork's CRM macros (`firmware/ChibiOS/os/hal/ports/AT32/AT32F4xx/at32_rcc.h`): `rccEnableAPB1(mask, lp)` with `lp=false` CLEARS the `APB1LPENR` bit - **on this AT32 port rccEnableTIMx(false) gates the timer clock OFF in SLEEP mode** (ChibiOS idles in WFI constantly, so the counter only advanced during CPU-awake windows; the effective rate tracked the console-poll wake duty -> the fake run-to-run "drift"). TIM5 is immune because the TIMv1 PWM LLD enables it with `rccEnableTIM5(true)` - all 53 LLD timer enables pass lp=true - which is why the executor feed "worked perfectly". The masked pins measurement always read exact because its CYCCNT busy-wait keeps the CPU awake. **DURABLE INVARIANT (the load-bearing one): on the AT32 port, ALWAYS call rccEnableTIMx(true) for any timer that must keep timing while the CPU sleeps; false clears the LPEN bit.** Fixes in this commit: `l9779.cpp` rccEnableTIM7(false)->(true), and `angle_clock.cpp` rccEnableTIM2(false)->(true) - TMR2 (the angle clock) had the SAME bug: its clock gated in sleep while TIM5 ran, so the init-measured NT<->TMR2 offset drifted during every key-on engine-off/console-idle period and armed absolute ticks would fire at the wrong time after wake (a car-relevant landmine). The free-run conversion is KEPT (TIM5 pattern, no per-cycle stop, no UG spurious-fire, !CEN heal only on a dead peripheral) but it was not the 2x cause. Validation: compile.sh m74_9 BUILD SUCCESSFUL; bench expectation per~27 ms / ratio~100% / stretch=0 on an idle bench (no console pokes needed); health verdict is the car.
- **CONFIRMED ON THE BENCH + CHIP-SIDE CORRECTIONS (2026-08-31 12:41 run, this commit): the sleep-gate fix is the final word - per=26919..26921 us for a 27 ms arm (ratio 99%, stretch 0, late 0, cnlat 4 us) on an idle bench, and the chip reached ec=0 wda_int=0 (ecDown=7) for the FIRST TIME EVER.** Two saga conclusions are REFUTED: (1) the bench chip's EC mechanism WORKS (it decremented 7->0); (2) the RESPTIME=10 write DOES take effect (EC=0 at 27 ms proves the short window - the default ~112 ms window would reject everything at 27). The bench chip is 64 kHz: window [15.8, 28.4] ms - accepts 27, silently rejects 32. The "39 kHz bench chip" and "RESPTIME ignored" theories were artifacts of the 2x feed (answers at 54..69 ms missed every candidate window; flags cleared between reads; EC saturated). ALSO: the pins diagnostic was DESTRUCTIVE - its masked 10 ms cross-measure delayed one answer ~10 ms -> NO_RESP cascade -> EC 0->6 KILL, and one perturbed-cycle verdict (1.37x, invisible to the old +-50% gate) walked the delay 27->32 into the silent-rejection zone (at 32 ms the chip's flags land between our reads: reqhi=0xC0 forever, servo blind, EC pinned at 7). Fixed in this commit: the on-time verdict gate tightened +-50% -> +-25% (the perturbation now flags the cycle and its verdict is ignored); an EC-saturation escape (EC>=6 on clean on-time cycles for 8 cycles while the delay is off-center -> step toward WDA_DELAY_INIT_MS=27, which is inside BOTH candidate windows and proven healthy); the cross-measurement no longer masks the WDA ISR (the free-run feed does not touch the timer on normal cycles, so pins is non-destructive); the liveness stretch counter and event-ring flag use the same +-25% threshold. Bench expectation after flashing: EC=0 at 27 ms, no KILL-after-pins, stretch=0 across repeated pins calls.
- **BENCH VALIDATION COMPLETE (2026-08-31 12:52 run, this commit): EC=0 held for 1043 consecutive cycles (ecUp=0 ecDown=0 ecSame=1043) across two pins dumps 28 s apart; per=26918..26922 us exact, ratio=99%, stretch=0/1, late=0/10 us, fail/wrong/cntbad/miss/addr_err=0, delay stable at 27, and NO KILL-after-pins (the unmasked cross-measure is non-destructive).** The foreign=N entries are exactly the UG-latch pairs of the defer cycles (each pins dbg batch defers the feed 1 ms -> ARR 6729->229->6729 latches -> each UG leaves one pending NVIC entry that re-enters with UIF clear) - a harmless one-wasted-entry artifact. The bench now proves the whole chain: exact sleep-proof timer period, chip acceptance with EC pinned at 0, stable servo, non-destructive diagnostics. The only remaining verdict is the CAR (same 64 kHz window [15.8, 28.4] ms; 27 ms sits inside with +-5% CLK1 drift margin).

### The MFS settings writes in the logs are TS BURNS, not fuel trim (2026-08-24)

Every "MFS: Writing storage ID 1/2 (17544 bytes)" in the 10:04/10:52 logs is a full TunerStudio-protocol burn requested by the connected tool: each is preceded by "TS -> Burn, waiting for CRC" + "Finishing pending TS burn" (84 burn cycles across both sessions, ~every 1-3 min). Fuel trim is the SEPARATE small ID-3 write (LTFT, 2048 bytes, 17-38 ms; e.g. 110618). LTIT (idle trim) is disabled in the tune (`ltitEnabled=no`). The firmware does NOT skip unchanged writes: `finishPendingBurn` -> `requestBurn` -> `storageRequestWriteID(EFI_SETTINGS_RECORD_ID)` writes both copies unconditionally, so a "burn without changes" still costs 165-168 ms (2.3 s when MFS GC fires, status 2). `custom_board_allowTsBurn`/`custom_board_allowFlashNow` gate on `isStopped()`, so the burns run while stopped - the fix for the stall class is a CRC-compare skip in `writeToFlashNowImpl()` (identical config -> no write), not the tool.

### OUT_DIS heal after an L9779 power event (implemented 2026-08-24, m74_9)

`refresh_diag_cache()` now heals OUT_DIS the moment it is seen (~100 ms worst case at the DIA10 refresh cadence), instead of the old one-shot gate `!fault_flags && !wd_int && !out_dis_clear_tried` which could never fire on a real event (F1/F2 = 0x50 are set in the steady state, so ANY flag blocked it - the 18:04 event stayed latched ~574 ms until the EC=7 SW_RST path recovered it, and the engine died meanwhile).
- DIA10 reset-event mask `L9779_DIA10_RESET_EVENTS = TNL_RST | CRK_RST | OV_RST`: these mean the smart-reset unit asserted RST -> ALL config registers wiped (RESPTIME back to 0x3f, VRS back to limited-adaptive + filter OFF, CONTR1..4 cleared). `chip_heal_out_dis(true)` then re-applies START + RESPTIME(0x11=0x0a) + VRS REG1=0x02 + the ramp at the CURRENT `vrs_step` (never step 0 while running) + `update_output()`. Without RESPTIME the ~22 ms feed would miss the reverted ~112 ms default window every cycle.
- VDD5_OV/V3V3_UV/F1/F2 with no reset bit = driver cut WITHOUT config wipe (datasheet: VDD5_OV "switches off the drivers except MRD, OUT13, OUT14, OUT21, OUT25", config kept) -> `chip_heal_out_dis(false)`: START + CONTR only. This is the datasheet's own recovery recipe ("send again the START command and write the CONTROL registers"), and the VDD5_OV flag does not inhibit switching back on.
- Rate limit `OUT_DIS_HEAL_MS=200` (`out_dis_heal_ts`): a persisting fault re-latches OUT_DIS; the heal is retried while latched but not faster than 5/s, because each full heal costs one EC (RESPTIME write) and re-anchors the WDA cycle. The old `out_dis_clear_tried` bool is gone (it blocked retries when a first attempt landed while the chip was still resetting).
- The heal runs in the driver thread (plain `spi_rw`), so `spi_busy` keeps the WDA feed out of each frame as usual. A chip reset re-arms the WDA monitoring (EC=6) and the RESPTIME write anchors a fresh cycle, so the feed re-locks on its own after 1-2 adaptation steps.

### isIgnVoltage() on m74_9 and the ignition-gated power stage (IMPLEMENTED 2026-08-26)

- `isIgnVoltage()` (firmware/controllers/ignition_controller.cpp): a valid `ignitionKeyDigitalPin` ALWAYS wins over the analog fallback. Fallback (no pin): `IgnKeyVoltage` sensor, else `BatteryVoltage > 6.0 V`. On m74_9 the MCU is permanently powered from VBAT through the L9779 (KEY is only a logic input), so the battery fallback would be permanently TRUE with the key off - the ignition gate would never close. That is exactly why the board force-assigns the pin.
- **m74_9 force-assigns `ignitionKeyDigitalPin = Gpio::L9779_PIN_KEY` (280) in `m74_9_boardConfigOverrides()` on EVERY boot**: `loadConfiguration()` runs `custom_board_ConfigOverrides` AFTER `readFromFlash()`, so the stored msq cannot unset it. The "if the tune does not set it" concern does not apply to this board; it is advisory for other boards.
- Read path: `efiReadPin` -> `gpiochips_readPad(280)` -> `L9779::readPad()` = cached DIA_REG9 bit 7 (`KEY_ON_STATUS`), refreshed by the driver thread at the ~100 ms diag cadence; `efiReadPin` treats readPad -1 as false, so `isIgnVoltage()` is FALSE for the first ~100 ms after boot (safe default; DIA_REG9 reads clear nothing, fast polling is safe).
- **Ignition-gated power stage (implemented 2026-08-26)**: PSOFF = CONFIG_REG6 bit 4; `chip_power_off()` writes REG6=0x16 (power stages dead, chip logic + regulators + SPI + WDA monitoring + KEY_ON stay alive - MCU keeps running) and stops the executor WDA feed (`wd_running=false` FIRST, then `scheduler.cancel(&wd_sched)`; the feed checks `wd_running` at its entry and fizzles without rescheduling - a plain cancel is racy because the feed self-reschedules). `l9779_setPowerStage(on)` (ISR-safe: flag + thread wake; all SPI work lands in the driver thread on the applied-transition): ON = `need_init` full SW_RST re-init, OFF = `chip_power_off()`. Boot: `m74_9_boardInitHardware` drives PB13 (ETC_EN) LOW and sets the flag false BEFORE the driver thread starts - the chip stays in its power-on-off state, `chip_init`/WDA/outputs are all gated on `power_stage_on`, only the diag refresh (KEY polling) runs while parked. The OUT_DIS heal is gated on `power_stage_on` too (`chip_heal_out_dis(true)` writes REG6=0x06 and would fight the gate).
- Board gate: `m74_9IgnitionGatePeriodic()` in the 20 Hz slow callback (SysTick ISR - flags/GPIO only): on `isIgnVoltage()` change it flips PB13 (TLE9201 bridge enable) and calls `l9779_setPowerStage()`. Key-on-at-boot costs one extra PSOFF write + ~100 ms (KEY cache latency) before the stages arm. Dash CAN (`m74_9_can.cpp sendPeriodic`) returns immediately when `!isIgnVoltage()` - stock = total ECU CAN silence at ign-off, the BCM drops the main relay on the 0x0189 heartbeat timeout; the console ISO-TP path is unaffected.

- **Decision (user, 2026-08-24): NO on-the-fly VRS re-config / ramp re-jerking while running.** The L9779 must run without resets (hardware/power fix owns the reset root cause); firmware must NOT compensate with runtime VRS rewrites. The only firmware-side WDA hardening is the executor feed above.

## m74_9 / vehicle CAN architecture (2026-10-08: dash TX moved to m74_9_vehicle_can.cpp, profiles added)

The dash/vehicle stream was ported from the fw-m74.9 board repo and merged
with the car-derived encodings below. NEW LAYOUT: `m74_9_vehicle_can.{h,cpp}`
owns the dash TX (driven once per 5 ms CAN worker tick via
`custom_board_update_dash = updateM749VehicleCan`, which applies the
ignition gate and the serial-session 1/4-rate throttle) and the vehicle
speed RX (`M749VehicleSpeedSensor`: 0x29A Largus with alive counter +
ones-complement checksum / 0x28C Niva/Granta -> SensorType::VehicleSpeed
-> 0x217[3:4] 12-bit 0.1 km/h indicated speed). The profile selector is
`config->ladaCanbusProfile` (custom U08 enum in `board_config.txt`, enum
class in the board's `board_types.h`, TS dialog in `board_options.ini`;
field lives in `persistent_config_s` -> access via `config->`, NOT
`engineConfiguration->`). Largus live fields ported from fw-m74.9:
0x5DA[0] = CLT+40 (was CLT x2 - CONFLICT, the port takes CLT+40, flip one
line to revert), 0x65C[0] bits 7:1 = (IAT+40)<<1, 0x5DA[1] = idleTarget/8
(was Vbatt x10), 0x5DA[4] = rpmHardLimit/32, 0x1F6[2] state bits, frame
suppression on invalid CLT/IAT. KEPT from the old stream (fw-m74.9 lacks
these): 0x186[0:1] = live rpm x8, UNCONDITIONALLY - THE DASH TACH
SOURCE, car-verified at exactly 1/8 slope (FINAL, 2026-10-29 car
decision, supersedes the flow models below). The dash reads this field
as rpm x8 for the needle; every fuel-flow encoding put there broke the
tach on the car - flow-always showed flow/8 (2000 rpm at idle, 7000+
at light throttle, then 0 when the field saturated) and the X-gate
multiplex still made the needle load-dependent (the field must NEVER
depend on throttle/load). The dash's BC L/h display and its X-gated
consumption/angle/hour-meter integrators consume OTHER fields
(0x186[5] gate); the injector-computed flow (TripOdometer
getConsumptionGramPerSecond g/s x3600 /0.745 x16) has no workable home
in 0x186[0:1] - if the instant L/h display ever needs it, it needs a
different field. The needle also crossorigin the rpm x16 fields +
the tach byte 0x186[4]; the 0x1F6[3] = battery volts x3.75 fix and
encodeThrottleXByte's 0.4% TPS-offset subtraction stay (both were real
and fixed). The rpm x8 theory was rejected as WRONG twice on
capture-only analysis (it reads flow-like in the idle dumps because
the stock multiplexes it) and CONFIRMED twice on the car (the needle
tracks 1/8 exactly) - capture correlation cannot decide this field,
only a car drive can, and twice it has voted rpm x8. Live
throttle-X + Vbatt + rolling counter + advance + angle accumulator +
hour-meter, ignition gating, IMMO. Niva/Granta profile is fw verbatim.
The encodings below (derived from the stock captures) remain the
reference for the merged fields.

## m74_9 / stock-ECU CAN frame encodings for the dash (reverse-engineered from orig_1/2/3.trc, 2026-08-25)

All ECU->BCM 10 ms frames in `m74_9_can.cpp`. The trc files (PCAN-View, repo root) cover IGN-on, cranking, catch, warm idle, a DFCO blip and shutdown - enough to disambiguate rpm vs fuel flow vs temperature vs voltage.

- **0x0189**: [0:1] rpm*16 BE (0x3203 = 800.19 baseline at rest - BCM reads 0x0000 as "calibration not loaded" and blocks the starter); [2:3] = battery voltage, **little-endian mV** (0x3220 = 12.83 V rest, 0x38CD..0x3CE9 = 14.5..15.6 V charging); [4] rolling down-counter F0->00 sawtooth while running / 0x00 rest (dash freshness check - a frozen value makes the cluster treat frames as stale); [5] 0xB9 IGN / 0xB8 running; [6:7] 0.
- **0x0186** (7 bytes): [0:1] = **instantaneous fuel flow, mL/h BE** - 0x0000 stopped, 77..237 cranking, peak ~864 at the catch, ~620 warm idle, 0x0000 during DFCO even while rpm climbs (that zero-while-rpm-rises is what proves flow, not rpm/PW). [2:3] = rpm*16 BE (filtered/lagging variant). [4] = **rpm - 768** (the dash tach byte: 775 rpm -> 0x07, 800 -> 0x20, 889 -> 0x79). [5] 0, [6] 0x20. The old static 0x281C in [0:1] was the idle flow value ~642 hardcoded as if it were rpm*16.
- **0x018A** (6 bytes): [0:1] rpm*16 BE (same live value as 0x0189); [2] 0; [3] 0x07 IGN / 0x06 running; [4] = **ignition advance as 256 - 2*advance** while running (0xFA = 3 deg at the catch -> 0xE2 = 15 deg warm idle, retarding to ~0xF2 = 7 deg in DFCO), 0x02 cranking, 0x00 at IGN-on; [5] 0.
- **0x066A** (burst, 100 ms): [0] 0x08 IGN / 0x00 running; [1] 0xFF; [2] 0; **[3] = [4] = coolant temperature, raw degC** (both bytes equal: climbs only after engine start, saturates at the thermostat 95..98 degC in orig_1/orig_3, frozen after shutdown). [5] 0xC0, [6:7] 0.
- 0x01F6 [1] 0x20 running, [2] 0x02 | 0x40 cranking | 0x80 running, [3] 0x2D/0x30 battery-derived; 0x0217 [2] 0x70 engine active, [7] 0x88.
- rusEFI sources: flow = `engine->module<TripOdometer>()->getConsumptionGramPerSecond() * 3600 / 0.745` (g/s -> mL/h; if the BC reads ~25% low vs a flowmeter, the stock unit may be g/h - drop the density), CLT = `Sensor::getOrZero(SensorType::Clt)`, Vbatt = `Sensor::getOrZero(SensorType::BatteryVoltage)`, advance = `engine->engineState.timingAdvance[0]`, rpm = `Sensor::getOrZero(SensorType::Rpm)`.
- **Ignition-off = total ECU CAN silence (verified across all 8 trc files, 2026-08-26)**: `ignoff.trc` (IGN off, 2186 frames/4 s) contains ZERO ECU dash frames (0x0189/0x0186/0x018A/0x066A/0x01F6/0x0217 all 0), while every IGN-on capture streams them at 10 ms. The stock ECU sends NO dedicated "cut the main relay" packet - the user-perceived "timeout" is almost certainly the BCM-side heartbeat timeout: BCM sees the 0x0189 stream die and drops the main relay. Consequence for rusEFI: when the ignition gate lands, the dash CAN stream must ALSO stop when `isIgnVoltage()` is false (stock = silence); keeping 0x0189 alive with "not running" would make the BCM/dash treat the ECU as alive and the main relay may never drop. Caveat: no capture spans the key-off transition (all end mid-stream), so a "last packet before silence" cannot be 100% excluded - settle it with a bench capture across key-off (record, turn key off, keep recording ~30 s).

### Fresh 19:14/19:27 captures re-check (2026-08-29): encodings confirmed, two new facts

- 0x0186[5] = 0x00 at IGN-only / **0x06 while running** - applied to rusEFI (the old implementation left it 0x00).
- 0x0186[0:1] fuel flow IS load-dependent: 620 mL/h unloaded idle but ~10.7 L/h with the stock's alternator at 15.9 V - real flow, not a constant.
- 0x018A[2]/[3] and 0x0189[5] low bits differ between sessions (AC/load accessory bits) - not load-bearing for the needle; rusEFI keeps the unloaded-state constants (0x0189[5] = 0xB9 IGN / 0xB8 running).
- The 066A temp byte = degC with a first-order filter (tau ~15-20 s, boot default 1). In BOTH captures the byte climbed to 255 = the stock CLT input was OPEN (rail) and the stock's failsafe tripped the fan bit (0x066A[5] 0xC0 -> 0x40 at byte ~215). The stock ECU harness session had the CLT sensor disconnected.

### Dash tach: 0x0186[4] is a PLAUSIBILITY CROSS-CHECK, not the needle (2026-08-27)

- **The needle follows the 16-bit rpm fields** (0x0189[0:1] = rpm*16 BE, same value in 0x0186[2:3]/0x018A[0:1]); 0x0186[4] is compared by the cluster against its own rpm estimate - when it diverges the cluster IGNORES/holds the needle (falls back to a stale or limp value). Evidence from the car: the old clamp(rpm-768) firmware read correctly at idle but showed ~700-800 at a real 2500 (byte saturated at 255 vs the stock's wrapped 196); the rpm/16-18 default showed ~100-200 at idle (byte 35 vs the stock's 82). No simple needle = f(byte4) formula fits all the observations - the cross-check model does.
- **The stock formula is tach = rpm - 768 with u8 WRAP** (fit slope 1.0 over 702-912 rpm, the full captured range: 775->0x07, 800->0x20, 889->0x79, rest 0x20). At 2500 rpm the byte wraps to 196. Saturating at 255 (the old clamp) FAILS the dash's check above ~1023 rpm. rusEFI now ships mode 4 = `(uint8_t)(int32_t)(rpm - 768.0f)` as the `cantach` default (the float->uint8 direct cast would be UB for negative rpm - go through int). Modes 0-3 are the old A/B candidates, switchable live: `cantach <0..4>`.
- The 0x0189[4] down-counter (F0->00 sawtooth while running, 0x00 at rest) is a frame-freshness signal - a frozen value makes the cluster treat frames as stale; keep it decrementing per send.

### Dash CAN encodings RE-DERIVED from scratch (2026-08-29 evening) - SUPERSEDES the 066A/0x0186[5] claims above

A full (frame id, byte) Pearson-correlation scan against the rpm16 field (0x0189) and against a time ramp, over orig_1/3 + the 19:14/19:27 captures, proved several earlier conclusions WRONG (commit 9885d726ac9). The scan also separated the DASH's own frames (present in ignoff.trc where the ECU is silent): 0x0350/0x0352/0x05D7/0x04AC/0x0242/0x029A/0x029C/0x0303/0x03B7/0x03FA/0x04DE/0x04F8/0x0500/0x0505/0x055D/0x05CE/0x05DE/0x05DF/0x0646/0x0666/0x0671/0x069F/0x06AF/0x06FB.

Corrected facts (implemented):
- **0x05DA[0] = CLT x 2 (0.5 degC/unit) - THE dash coolant temperature.** orig_1: 0x40->0x41 = 32->32.5 C; orig_3: 0x43->0x44 = 33.5->34 C; 19:14: 0x5C->0x61 = 46->48.5 C; 19:27: 0x75->0x79 = 58.5->60.5 C (the 13 min between the two evening sessions = exactly +26 units = +13 C of residual heat). The old frozen 0x41 (32.5 C) is why the dash gauge never moved.
- **0x05DA[1] = battery voltage x 10** (0.1 V/unit): 0x89 = 13.7 V at IGN, 0x70 = 11.2 V cranking sag, 0x9D = 15.7 V charging.
- **0x0186[5] = X = throttle position x 10** (0.1 %/unit) - NOT the old "0x06 while running". 0x09..0x0E (0.9..1.4 %) at warm idle, 0x4C (7.6 %) at a rev blip, 0 at closed throttle/DFCO/cranking; 0 even at 900 rpm on COLD starts (CLT ~32 C - the stock's idle controller keeps the blade shut until warm). The dash gates its own consumption integrators on X > 0.
- **0x018A[2:3] = 16-bit BE crank-angle counter, 2 deg/unit (3 x rpm units/s), published in 128-deg (64-unit) steps, advanced ONLY while the throttle is open** (frozen at 0x0006 for 5+ s with X = 0; +1152 units over 489 ms at 785 rpm = exactly 3 x rpm). The dash mirrors this accumulator into its own 0x029C/0x029A frames.
- **0x066A[3:4] = fuel-gated 100 ms engine-time counter, NOT temperature**: +1/100 ms while fuel flows up to ~820 rpm, +2/100 ms above, paused at closed throttle; persists across key cycles (the stock's cumulative hour-meter). orig_1's 0x35->0x5F over 10 s was this counter, not a 53->95 C ramp - the car sat at 32 C per 0x05DA. The "CLT sensor open, byte = 255" reading of the 19:14/19:27 captures was also this counter wrapping.
- **0x0186[0:1] = fuel flow in 1/16 mL/h units** (cranking 0x04B0..0x09D4 = 75..157 mL/h, warm idle ~0x3A4C = 933 mL/h). The old plain-mL/h reading is what produced the phantom "10.7 L/h idle". **CORRECTED 2026-10-08 (car-verified): this byte pair is MULTIPLEXED - rpm x8 while the throttle is open (X > 0), the flow value at closed throttle (X == 0). The dash reads it as rpm x8 for the needle whenever X > 0, which is exactly why the stock's flow-like idle values never moved the needle (X = 0 at idle -> the dash stays in the rpm16 needle mode) and why a nonzero closed-throttle X from the rusEFI TPS offset (0.4% at the stop) drove our needle to flow/8 (2000 rpm at idle, 7000+ at 1900, then 0 on plausibility). rusEFI now sends the same multiplex and subtracts the closed-stop offset in encodeThrottleXByte.**
- 0x029A[0:1] = 0x029C[0:1] = the DASH's consumption integrator: climbs ~2 units per 20 ms at idle, decays to 0 on its own "stall" detection, stays frozen at 0 when the ECU stream is not accepted.

**OPEN (recorded 2026-08-29, inferred but NOT proven):**
- The dash needle acceptance criterion is still inferred, not proven - it needs an on-car test of the new build. If the needle is still low, the next suspects:
  1) **0x0217[3:5]** - non-zero while running at the stock: [3] = 0x01/0x02, [4:5] = 0xA010/0x700E/0x800E (looks like a load-gated accumulator); rusEFI still sends zeros there.
  2) **the exact 0x0189[4] rolling-counter sequence** - rusEFI now steps 0x10 upward; the stock's pattern is mixed up/down, ~5 changes/s, and correlates 0.64 with the battery-voltage field, so it may be an alternator/load value rather than a pure freshness counter.
- **0x05DA[4] and 0x065C[0] vary between sessions** (likely alternator/LRC state; NOT needed for needle/temp, left static in rusEFI): 0x05DA[4] = 0xB9/0xBA/0xBB in orig_1/orig_3, 0xC0 -> 0x8B -> 0xC1 in 19:14, 0xC1 in 19:27; 0x065C[0] = 0x7A -> 0x66 over 57 s in 19:14 vs 0x9E -> 0x98 in 19:27 (jumps at engine start to a session-dependent value, then slowly decays).

## m74_9 / stock LIN alternator protocol (extracted from Read_FULLFLASH_I865LB52_w2404b1, 2026-08-25)

The 21129 alternator (LIN regulator) is controlled by the ECU as LIN master. Extracted from the stock flash dump (Cortex-M Thumb @ 0x08000000, 4 MB; bank1 = app+calibration, bank2 0x08201000 = second image; LIN driver code 0x08016680-0x08017000, module table has "LIN"/"UART" names near 0x0804BF40):

- **19200 baud** (divisor = 10 MHz / 19200 = 520 computed at 0x0801688E).
- **Frame table** at 0x08048CC1: 16 slots {id, len|cx}: bit4 of byte2 = checksum type (1 = classic LIN 1.x with PID added, 0 = enhanced LIN 2.x), bits3:0 = length. Frames: **0x16 (PID 0xD6) len 6 TX enhanced = alternator control**, **0x08 (PID 0xC8) len 8 RX classic = alternator status**, 0x08 len 2/3 TX enhanced, 0x1D (PID 0x9D) len 4 TX enhanced, id 0x00 = pause/service slots.
- **Default setpoint 15.0 V** in the frame buffers (0x08062FB0+: 0x0096 = 150 dV and 0x3A98 = 15000 mV; also 14.8 V = 0x0094, 0x0320 = 800, 0x7FFF sentinels). Voltage calibration at 0x08064720+ (mV): setpoints 12.8/13.6/14.0/14.4/14.8/15.2 V + protection 16.4-24.0 V; duplicated block at 0x08064D60/0x08065060; PID gains at 0x0806D65A (Q12: 0.6/0.2/0.125).
- **Checksums differ by direction**: TX frames = enhanced, RX frame = classic - the regulator chip speaks LIN 1.x classic.
- **VDA protocol reference (ST L9918 datasheet, compliant to VDA LIN-Generator-Regulator spec)**: setpoint code6 = (V - 10.6) x 10 (10.6-16 V, 0.1 V steps), code8 = (V - 10.6) x 40 (0.025 V); code 0 = 10.6 V = OFF/pre-excitation. Master control frame = setpoint + LRC-rise (0-15 s) + LRC-cut speed (2400-8000 rpm) + excitation current limit + output-selection (R). Regulator responses: F_T/F_M/F_E fault flags, F_L1/F_L0 LIN errors, DCE duty cycle, EXC excitation current, alternator ID, RB confirmation, K feedback byte (R selects: VSPFBK8 setpoint echo / BV8 B+ voltage / TJ8 junction temp / RPM8 alternator speed).
- Not decoded: the exact byte offset/scale of the setpoint in the 6-byte 0x16 payload (proven to be a voltage, but live layout needs a car LIN capture). rusEFI has NO LIN support yet - implementing m74_9 LIN master is the follow-up.

### m74_9 LIN wiring: pin options and the "schematic lies" status (2026-08-26)

- The m74_9 block is a STOCK box (user fact): the stock FW drives the generator over LIN, so the LIN path exists in the hardware. The KiCad schematic is unreliable for this net (it already disagrees with the board elsewhere, e.g. DIS->+3V3 vs +5V). Its ALT DFM routing (connector -> R/C -> 74HC14 Schmitt -> PB5) is a read-only DFM-monitor drawing and must NOT be trusted as the LIN path; PB10/PB11 are drawn floating. Trust a buzzer on the physical board over the schematic.
- AT32F435 has 7 UARTs: USART1/2/3, UART4/5, USART6, UART7 (no UART8) - ALL support LIN mode (SBK break + LINEN). Pin table (USART1-3 MUX7, rest MUX8): USART1 TX PA9/PB6 RX PA10/PB7; USART2 TX PA2/PD5 RX PA3/PD6; USART3 TX PB10/PC10/PD8 RX PB11/PC11/PD9; UART4 TX PA0/PC10 RX PA1/PC11; UART5 TX PC12 RX PD2; USART6 TX PC6/PG14 RX PC7/PG9; UART7 TX PE8/PF7 RX PE7/PF6. 13 TX/RX pairs, 26 pins.
- m74_9 taken pins that rule some out: PF5=CLT, PF6=IAT, PF8=VR trigger, PF7/PF9/PF10 inputs, PC6/PC7 ADC. The L9779 SBC has K_LINE/K_TX/K_RX (ISO9141), NOT LIN - there is no LIN transceiver and no master pullup on the board; direct UART drive needs the pullup on the wire. When the real pin is found: USART3 alternates (PC10/11, PD8/9) need only LIN_TX_PIN/LIN_RX_PIN changes; other UARTs need SDx + mcuconf enable.
- **BUZZED OUT (2026-08-26, superseded): ALT DFM = AF3 -> R/C -> 74HC14 input -> 74HC14 output -> PC10.** So the stock trace already brings the wire to USART3_TX (PC10, MUX7) - but THROUGH the one-way 74HC14. Firmware now uses C10/C11 (same SD3). Hardware still needed: jumper PC10 to the 74HC14 INPUT side (TX cannot cross the buffer backwards; the 74HC14 output weakly fights through its series R - bypass it), jumper PC11 (USART3_RX) to the same point, add the ~1k pullup to VBAT.
- **FINAL BUZZED MAP (2026-08-26, supersedes the above):** the DFM monitor sits on **PC11 through the 74HC14** (user fact, verbatim - AF3 "ALT DFM" -> R/C -> 74HC14 -> PC11 is the alternator DFM read, one-way). The LIN path is SEPARATE and goes through the **L9779 ISO9141 K-line transceiver**: PD8 (USART3_TX) -> L9779 K_TX (pin 47), L9779 K_RX (pin 46) -> PD9 (USART3_RX), **L9779 K_LINE (pin 45) -> AG3** (buzzed, user fact) -> alternator. AG3 is the LIN wire; the DFM monitor is a SEPARATE connector pin (AF3 "ALT DFM"). This matches the stock firmware: LIN driver = USART3 with the pin table on port D. rusEFI now uses LIN_TX_PIN=D8 / LIN_RX_PIN=D9 (same SD3, AF7). l9779.cpp does NOT write CONFIG_REG4 (ISO_SRC) - likely reset-default equals the stock's steady state (0x08); verify via the linalt echo test (own echo through the transceiver proves the path; a parseable echo proves the polarity).

### m74_9 LIN live-protocol facts (2026-08-27, supersedes the frame-table extraction above)

- **Working control frame, proven on the car**: id 0x29 (PID 0xE9), 4 data bytes, PID-inclusive checksum. Layout: [0] = 8-bit setpoint code8 = (V - 10.6) x 40 (0xA0 = 14.6 V, 0 = 10.6 V = OFF), [1] = (lrcCut << 4) | lrcRise, [2] = 0x7F excitation limit (0x1E also works but caps at 30 units), [3] = 0x02 (RB=2 Vmeas, WB=0). 0xFF in byte 3 has WB=1 = "regulation Without Battery" and killed charging entirely (battery floats at the ~13.9 V regulator default) - the single most misleading failure mode.
- **Status response, proven**: poll header id 0x12 (PID 0x92) -> 2 data bytes + PID-inclusive checksum (32 01 3A = ~(0x92+0x32+0x01)); content = AltS/AltL/DieS/DieL (L9918 Tx_1B identification frame). The stock instead polls id 0x08 (PID 0xC8) with 8 data bytes per the frame-table extraction - NOT verified live; 0x12 answers only ~10-28% of polls.
- **Naming trap in m74_9_lin.cpp**: the code's "classic" = PID+data sum (real LIN 2.x enhanced) and "enhanced" = data-only sum (real LIN 1.x classic) - INVERTED vs the LIN spec. The regulator uses the PID-inclusive sum on BOTH directions. Read the function bodies, never trust the labels or the comments that copy them.
- **The regulator answers SLOWLY and on its own schedule**: the last valid response came 69 ms after the header (in-slot would be ~1-5 ms), and started-but-truncated responses (part=50 vs full=27 at 270 polls) show inter-byte gaps >20 ms - the chip's LIN block runs on a slow internal loop and answers only headers it catches idle. The poll period drifts (100 ms sleep AFTER a 0-130 ms blocking tick -> 100-230 ms real period), so the poll samples the chip's schedule at a drifting phase - the likely cause of the low hit rate. Regulation does NOT depend on the status response.
- **linalt output gotchas**: the `raw=` line mixes the current poll's read bytes with stale bytes from the previous poll (lastRxRaw is not zeroed between memcpy's); the `OK`/`BAD` after `cks=` refers only to the LAST poll's validity, not to the accumulated `frames=` count. Neither is a checksum failure - `frames=` == `full=` is the check that the parser is healthy.

## m74_9 / trigger-error taxonomy from the 2026-08-24 logs (durable decoder facts)

- **`trgsynchronizationcounter` (MLG) counts CLEANLY COMPLETED WHEEL REVOLUTIONS, not desyncs**: `TriggerDecoderBase::onShaftSynchronization(wasSynchronized=true)` -> `incrementShaftSynchronizationCounter()`. At N rpm it ticks at rpm/60 per second. Seeing it climb ~17/s at ~1000 rpm means the trigger was PERFECTLY synced, not desyncing. Do not misread it as a sync-loss counter.
- **`newerr TRG` semantics**: printed only in the `wasSynchronized && isDecodingError && !earlyGapAccepted` branch - the gap ratio windows PASSED (`Y`) but the event count at the gap was wrong (`triggerCountersError != 0`). `eventIndex=110/112` vs expected ~116 (60-2 both edges) = 2-3 teeth consistently lost per revolution in the ANALOG VR path, every revolution, at 4300-5100 rpm. The trailing `error=Yes` is the latched trigger-error flag, not a ratio verdict. Count-excess never showed up in the storms - noise INSERTING teeth was not the mechanism here.
- **EXTI overflow is definitively RULED OUT as the tooth-loss mechanism**: `extioverflowcount` (uint8 lifetime counter, `digital_input_exti.cpp` overflowCounter) read **0** in MLGs taken AFTER 4300-5100 rpm desync storms, as did `maxtriggerreentrant` and `triggerignoredtoothcount`. The MCU never dropped an edge; the lost teeth never reached the pin. The loss is in the L9779 VRS conditioner (ramp step 3 = REG5 0x0F: 17 uA min-hysteresis floor + auto hysteresis + auto filter) or the sensor/wheel itself at high rpm.
- **Idle-rate clean windows**: MLGs 10:54:37 and 11:09:27 (car, `isbenchtest=0`, ~1000 rpm, 17-21 s) show `istriggererror=0`, `triggertoothangleerror` ~+-0.05 deg, sync counter at exactly the revolution rate - the whole EXTI/decode chain keeps up easily at idle. The failures are rpm-correlated (catch transients + 4300-5100 rpm), not load-correlated.
- **MFS LTFT write flushed MID-STORM**: `MFS: Writing storage ID 3 ... 2048 bytes` executed inside `newerr` storms at 103717.963 (36 ms) and 103846.092 (38 ms) while the engine spun at 3700-4500 rpm. The deferral gate (`custom_board_allowFlashNow` = `directSelfStimulation || isStopped()`) opened because `isStopped()` flapped true during the desync storm. 36-38 ms is survivable, but the same gate admitting a GC-erase write (the status-2 writes of ~2.3 s seen in the same logs) mid-storm is the 14:39 NT-clock wedge. The gate is not storm-proof - consider requiring N consecutive stopped polls.

## m74_9 / AT32: fast ADC (TIM6 -> ADC2) root cause - DMAMUX TBL_SEL never enabled

The AT32F4xx port in the rusEFI ChibiOS fork reuses the unmodified STM32 ADCv2/DMAv1 LLDs (`firmware/ChibiOS/os/hal/ports/AT32/AT32F4xx/platform.mk` includes STM32 LLDs). Fixed 2026-08-15 after MAP read 0 (fast ADC dead, `adc_report` showed `fast 0 samples` forever).

Root cause chain:
- `hal_lld_init` called `dmaInit()` right after `rccResetAHB1()` with the DMA1/DMA2 clocks OFF - writes to the unclocked AT32 DMA are silently dropped, so `DMA1->MUXSEL = 1` never landed. `TBL_SEL` stayed 0 (fixed default request table), and the `REQSEL` values programmed into `DMA_MUXCxCTRL` by `dmaSetRequestSource()` were ignored.
- With the default table, only channels whose fixed default request matches their peripheral work: ADC1 on DMA1_CH1 works (slow ADC OK), ADC2 on DMA1_CH2 does not -> ADC2 converts but nobody drains the data register -> `ADC_ERR_OVERFLOW` (`lastErr=2`) on every conversion -> MAP (the only fast channel) read 0.
- Contributing bugs in the fork's Artery headers: `at32_registry.h` lacked `STM32_DMA_HAS_DMAMUXSEL TRUE`, and `DMA_TypeDef.MUXSEL` in `os/common/ext/Artery/AT32F4xx/at32f435xx.h` sat at offset 0x78 instead of 0x100 (the `ch[7]` array stride is 0x10 while the hardware channel stride is 0x14 - only the `DMA1_Channelx` base macros are hardware-correct, never use the struct array).

Fixes (all in the ChibiOS fork AT32 port): `hal_lld.c` enables `rccEnableDMA1/2(false)` before `dmaInit()`; `at32_registry.h` defines `STM32_DMA_HAS_DMAMUXSEL TRUE`; `at32f435xx.h` pads `DMA_TypeDef` so MUXSEL/MUXC/MUXG land at 0x100/0x104/0x120. ADC clock (`hw_layer/ports/at32/at32f4/cfg/mcuconf.h`): `STM32_ADC_ADCPRE = ADC_CCR_ADCPRE_DIV8`. HAL 9.1 encodes the Artery `ADC_CCTRL_ADCDIV` field directly (divider = value + 2, see the official CMSIS `at32f435_437cx.h`), so DIV8 = 6 -> ADCCLK = HCLK/8 = 36 MHz (the compile-time check forces DIV8: STM32_ADCCLK must be <= 36 MHz, and DIV4 = 72 MHz is rejected). HAL 8.4 used the wrong STM32F4 ADCPRE encoding (DIV4 = 1 -> Artery DIV3 = 96 MHz, above the 80 MHz RM max) - the reason the old bench measured a bogus ~5.94 MHz ADC clock.

Bench verification (m74_9, 2026-08-15): `fast 45692 samples`, `F ch[0] @ PA1` samples valid, `fastadcdiag` shows `MUXSEL=0x00000001`, `fast err` no longer growing (`lastErr=0`). Note: `fastAdcErrorCount` is a uint8 **skip counter**, not a hardware error counter - `AdcDevice::startConversionI()` increments it whenever a TIM6 tick lands while the previous conversion is still ACTIVE (its completion ISR was delayed past the tick by an interrupt-disabled window / long ISR), and it wraps at 255, so it can appear to decrease. `lastErr=0` + growing conversion count = healthy ADC; the same counting happens on all GPT-triggered F4 boards. `fastadcdiag` is a board-local console command in `m74_9/board_configuration.cpp` that dumps TIM6/GPTD6/ADC2/DMA/DMAMUX state - keep it for AT32 bring-up. `m74_9/efifeatures.h` leaves `EFI_USE_FAST_ADC` at the default TRUE; the `!EFI_USE_FAST_ADC` stubs added to `stm32_adc_v2.cpp` (2026-08-15, commit 988b087fd46) remain as a valid slow-ADC-only configuration.

## AT32F435/437 flash timing: no ACR - DIVR[1:0] divider + PSR.NZW_BST (m74_9 slowdown root cause)

The AT32F435/437 flash controller has **no ACR** (unlike STM32F4). Flash speed is controlled by:
- `FLASH->DIVR` (offset 0x60) bits [1:0]: flash clock = HCLK/2, /3, /4 (0, 1, 2); bits [5:4] = FDIV status. Flash clock limit for F435 is 100 MHz -> at HCLK=288 MHz use `/3` = 96 MHz.
- `FLASH->PSR` (offset 0x00) bit 12 = NZW_BST (non-zero-wait boost), bit 13 = its status. The fork's minimal `at32f435xx.h` originally ended FLASH_TypeDef at ADDR (0x14) - DIVR was not even addressable.

Authoritative reference is in-tree: `firmware/ChibiOS-Contrib/os/hal/ports/AT32/AT32F435_437/hal_lld.c` (`at32_clock_init`: DIVR + PSR writes right after selecting HICK, before the PLL switch) and the official CMSIS bit defs in `firmware/ChibiOS-Contrib/os/common/ext/CMSIS/ArteryTek/AT32F435_437/at32f435_437cx.h` (PLLCFG: PLLMS[3:0]@0, PLLNS[8:0]@6, PLLFR@16, PLLRCS@22 - the old port's STM32-style PLL writes land on the correct AT32 bits; m74_9 = PLLMS 1, PLLNS 144, FR 2 (/4), HEXT 8 MHz -> VCO 1152 MHz -> SYSCLK 288 MHz, HCLK 288, APB 144).

Symptom of missing flash setup (fixed 2026-08-21, fork commit e4d262bbd7): every instruction fetch pays maximum wait states - `flashperf` 1M-iteration multiply loop took ~205 ms instead of ~10-20 ms, and the trigger ISR histograms (lockstats) showed ~335 us per tooth at cranking, overlapping the next tooth edge (~1.2 ms @ 850 rpm on 60-2) -> lost teeth -> C9002 on the catch. Distinguish this from a PLL problem: if systick_ms and nt_ms agree (timecheck) and USB/CAN work, the core clock is right - it is a fetch-speed problem, not a clock-tree problem.

m74_9 diagnostics (board-local console): `flashperf` prints PSR + DIVR + CONTR + EOPB0 + the loop time; the loop code lives at ~0x0807118C (NZW area), so the number is the NZW-area fetch cost. `flashnzw` is READ-ONLY on purpose: NZW_BST (PSR bit 12) hangs the flash read path in EVERY phase - live write at full HCLK AND set-at-boot before the PLL switch both produce a hard lockup (no fault, power-cycle-only recovery, bootloader still answers; observed four times 2026-08-21). Leave it off; the Artery SDK never enables it either. EOPB0 (USD + 0x10) reads 0x5FA on m74_9 -> RESOLVED by the fw-m74.9 fork (docs/memory-layout-and-bootloader-details.md): 0x05FA bits[2:0]=010 = 384 KiB SRAM -> 256 KiB ZW flash (0x08000000-0x0803FFFF). Measured levers: DIVR=/3 (205 -> 136 ms on the 1M loop) and CONTR[31] continue-read (136 -> ~90 ms); enabled at boot as of fork commit 33f0f243a1.

### m74_9 ZW placement (landed 2026-10-10, port of fw-m74.9 475cf71)

- The app linker (config/boards/m74_9/firmware/m749.ld) now puts hot code in a
  `.m749_fast_text` output section at 0x08011000 (front of flash0), captured
  by function-section NAME GLOBS (Trigger/Shaft/EventQueue/SingleTimer/Pwm/
  Engine/Injection/Fuel/Ignition/Spark/Dwell/Advance/Timing/Map/Sensor/Adc/
  Exti/Scheduler/Timer/Limp/WallFuel/Airmass/VeModel/Gpio/Brain/Sniffer/
  OutputPin/action/assertPin/Wave/Knock/Idle/Etb/Throttle/Vvt/Fan/Boost/
  Alternator + ChibiOS `.text.ch*`/`._port*`/`Vector*` + getTime/interpol/
  Rpm/Angle/Dma/pal/ScopePerf + `.text.__aeabi*`/`__hard_fp*`/`__gnu_*`/
  memset/memcpy), with vectors+ctors in a fixed 4 KiB page 0x08010000-0x08010FFF.
  Cold rodata classes move OUT of flash0 to `.m749_rodata_nzw` in flash1:
  `.rodata.str*` + the per-function `.rodata.*.str1.x` pools LTO emits +
  the wideband blob. ASSERTs: vectors+ctors <= 4 KiB; fast_text end <=
  0x08040000 (ZW bound for the 384 KiB SRAM option - the board's RAM map
  mandates it). The linker enforces the flash0/flash1 split by region
  overflow. Measured: fast_text 130 KiB (0x08011000-0x080318F0), rodata_nzw
  84 KiB, TEXT 305 KiB in flash1, app srec segments unchanged in structure.
- THE GLOBS ARE FRAGILE: a class/file rename silently evicts code from ZW (the
  ASSERT only bounds size, not coverage). `check_zw_coverage.sh` (board bin/,
  hooked into compile_m74_9.sh) nm-checks the hot symbols resolve in ZW or in
  the .fast_text RAM copy - add new hot-path symbols there.
- SECTOR-ALIGN SEGMENT BOUNDARIES (2026-10-10 flash failure): the OpenBLT
  app-update bootloader erases WHOLE 4 KiB sectors per PROGRAM_CLEAR, and the
  flasher erases each srec segment right before programming the next one - so
  any two adjacent segments with a sub-4-KiB gap share a sector and the later
  erase wipes the earlier segment's programmed tail (byte-exact verify
  mismatch 0xA1 vs 0x20 at the wideband blob tail). `.m749_rodata_nzw` is
  therefore padded (`. = ALIGN(0x1000)`) so it ends on a sector boundary and
  merges with `.text` into one contiguous srec segment; the vectors-page
  S1/S2 split is sector-safe by construction (S1's erase covers the whole
  4 KiB page 0x08010000, S2 starts at 0x08011000). The flasher ALSO now
  erases all segments before programming any (the real class fix; regression
  test erasesAllSegmentsBeforeProgrammingAny). Any future layout change must
  keep every srec segment boundary 4 KiB-aligned or the flash corrupts
  silently - the verify catches it AFTER the image is erased.
- The .fast_text RAM copy (22.8 KB: angle clock ISR, decode, spark/inj bodies)
  is KEPT on top of the ZW placement. Two reasons: the car-validated critical
  path must not move without a bench run, and AT32 has NO read-while-write -
  instruction fetch from ZW flash STALLS during any MFS write/erase, while
  RAM code keeps draining the EXTI queue (the 08-24 mid-storm write class).
  Retiring the copy (frees ram_fast 64 KiB + its 22.8 KB flash LMA, fork does
  without it) is a separate bench-first step.
- KNOWN NZW BY DESIGN: Lua, console/TS, config get/set-by-name, thread bodies
  (dash CAN, L9779 driver, LIN), newlib printf/strtod, and the libgcc float
  helpers (`__aeabi_ddiv` etc. sit in a plain `.text` input section of the
  prebuilt archive - unmatchable by globs; the fork has the same hole and
  still measured 6.4 us decode). ramdisk_image (128 KB const blob) stays in
  flash0 rodata - flash1 cannot hold it together with TEXT.

## EFI_USE_OPENBLT: USE_OPENBLT=yes does NOT enable the app-side OpenBLT code

## Console app and the CAN flasher cannot share the PCAN adapter (m74_9 bench)

When the rusEFI Java console is open with a CAN/ISO-TP connection (console-over-CAN on a PCAN adapter), the bus goes dead for everything else: no ACKs (the ECU's TXs raise TERR and TEC climbs to error-passive) and no frames are visible to other tools - even though the adapter's Initialize/Write calls still succeed. Kill all Java (close the console) before running `openblt_can.sh`; the bus comes back immediately. Also: an XCP probe session holds the bootloader forever (wasConnected), so the ECU stays in the bootloader and the console cannot connect until the ECU is restarted - `--probe` in the flasher sends PROGRAM_RESET at the end to return the ECU to the app.

## OpenBLT CAN flashing speed (m74_9, analysis 2026-08-22)

Flashing the ~670 KB app over CAN took 4-5 min (~2.75 ms per XCP frame, ~95.7k PROGRAM_MAX frames). Clarification: the rusefi.srec FILE is 2 MB, but that is S-record TEXT - the flasher's SrecParser decodes it on the host and only the 669,876 decoded binary bytes go over CAN (verified: one segment at 0x08008000, 95,696 PROGRAM_MAX frames @7 B). If 2 MB were transmitted, 4-5 min would be impossible (287k frames x 2.75 ms = ~13 min). Payload rate was ~2.5 KB/s binary (wire ~5.9 KB/s incl. request/response overhead, ~9% of the 500k bus). Breakdown per frame: CAN bus 500k ext-id request+response ~0.52 ms, bootloader XCP + 2-3 word flash programs (read-modify-write in `flash_int.cpp`, busy-wait `flashProgram`) ~0.2-0.4 ms, and the HOST poll ~1.5-2 ms - the bottleneck was `PcanLink.readFrame`'s `Thread.sleep(1)` (MacCAN's Read does not block, so every empty read cost a full 1 ms+). Fixed 2026-08-22: 1 ms `Thread.onSpinWait` spin + `LockSupport.parkNanos(100 us)` fallback - expected ~1.5-2 min total.

**UPDATE 2026-08-23 - the promised speedup DID NOT materialize; host was NOT the bottleneck:** the post-fix flash still took 265.4 s for 669,924 bytes = 2.77 ms/frame, identical to before. Verified the fat jar DID contain the fix (strings on PcanLink.class: onSpinWait/parkNanos). Two compounding bugs were found and fixed host-side anyway:
- The fixed readFrame spun BLIND for 1 ms between queue checks (the frame arriving during the spin was not read until the spin ended) - so every frame still paid ~1.0-1.2 ms host dead time regardless of when the reply landed. Reworked 2026-08-23: tight Read-poll during a 1 ms hot window, then 0.1 ms parks for slow replies (erase/connect).
- `openblt_can.sh` rebuilt the jar only "if missing", so a stale jar could silently run old code; the script now always runs `:openblt_can:fatJar` (gradle no-ops when up to date).
- The flasher now prints a per-frame XCP RTT histogram at the end (`XcpClient.rttStats`): <1/1-2/2-3/... ms buckets - the next flash settles WHERE the remaining ~2.7 ms/frame goes (host vs ECU vs bus) without guessing.

Working hypothesis for the remaining ~2.7 ms/frame (FIRMWARE-side, NOT fixed - documented only per user request): the ECU takes ~1-2 ms to answer each PROGRAM_MAX frame. The bootloader main loop (`firmware/bootloader/bootloader_main.cpp`) runs `BootTask()` tight while connected (no sleep), so it is NOT a task-period stall; the cost is the CAN mailbox RX -> XCP handler -> 3-word flash program (read-modify-write, each AT32 word program stalls instruction fetch) -> TX response chain, plus the MacCAN USB pump latency (~1 ms, a host-side floor Java cannot remove).

OpenBLT/firmware-side levers if the speed ever matters again (NOT done): 1 Mbit/s CAN, block-mode XCP (multi-frame transport), processing several buffered PROGRAM_MAX frames per BootTask pass.

**MEASURED 2026-08-23 (post host-fix flash): 182.3 s** for 670,272 bytes (was 265.4 s - the reworked readFrame removed ~0.9 ms/frame). RTT histogram: 95,802 frames, avg 1.90 ms, max 466.74 ms (the 21 erase chunks land in the >=10 ms bucket: 23 frames). Buckets <1/1-2/2-3/3-4/4-5/5-7/7-10/>=10 ms: [0, 79592, 11462, 3243, 1414, 68, 0, 23]. Interpretation: 83% of program frames complete in 1-2 ms = ECU processing (~0.5-1 ms) + wire (~0.45 ms) + MacCAN USB pump (~0.5-1 ms). 1 Mbit CAN would save only ~0.2 ms of the 1.9 (=> ~165 s, ~10%) - the bus is no longer the bottleneck; the per-frame request/response protocol is. The REAL lever is block-mode XCP / PROGRAM_MAX batching in the bootloader (firmware-side, documented only).
- Remaining levers (NOT done): 1 Mbit/s CAN (bootloader `efi_blt_ids.h` + `CanInit` B1MBPS + PCAN_BAUD_1M) - another ~1.5-2x, but bench-only (the vehicle bus is 500k; needs OpenBLT's XCP baudrate-switch to be safe in-car), and multi-frame XCP transport (block mode) - the real floor is the single-frame request/response protocol; bxCAN has only 3 RX mailboxes so pipelining >2-3 frames risks overrun.

**UPDATE 2026-08-28 (code-verified, supersedes the ECU-side hypothesis above):** the ECU is NOT the bottleneck. Traced the whole path: `bootloader_main.cpp` L216-237 loops `BootTask()` with zero sleeps while `ComIsConnected()`; `boot.c::BootTask` = CopService+TimerUpdate+ComTask+BackDoorCheck; `com.c::ComTask` does ONE `CanReceivePacket(TIME_IMMEDIATE)` per pass -> `XcpCmdProgramMax` -> `NvmWrite` -> `FlashBufferedWrite` (4-byte line buffer in `openblt_flash.cpp`) -> `intFlashWrite` (1 word `flashProgram`, ~20-40 us). ECU cost = **50-200 us/frame**. Budget of the measured 1.90 ms/frame: host PCAN-USB dongle USB round trip ~1.0-1.2 ms (the <1 ms histogram bucket has ZERO frames = hard ~1 ms host floor, dominant), bus pair (req+ACK 8-byte ext @500k) ~0.55 ms, ECU ~0.1-0.2 ms. So single-frame protocol can never beat ~0.55 ms/frame (~53 s) at 500k regardless of ECU. The fork's `xcp.c::XcpCmdProgramStart` advertises NO block mode (blockSize=0) - but BOTH protocol ends are ours (custom Java flasher + rusEFI OpenBLT fork), so no XCP-standard block mode is needed.

**IMPLEMENTED (plans A/B/C, 2026-08-28..29):**
- (A) host window-pipelining (default, no pacing): **68.5 s** - the 500k single-frame floor.
- (B) deferred-ACK batch: `PROGRAM_BATCH 0xC8` (len LE in data[4..7]) declares up to 2048 B at the current MTA; subsequent PROGRAM_MAX fill a RAM buffer with NO per-frame ACKs; the last frame does one NvmWrite + one ACK. Measured **45.2 s** for 694,840 bytes (the host write dominates; per-frame loop timers print 0.0 in batch mode - that instrumentation only covers the pipelined path, not a bug). `--no-batch` -> window-pipelined, `--no-pipeline` -> single-frame. ECU is NOT the bottleneck: the remaining floor is the MacCAN USB round trip (~1 ms/frame) + the single-frame request/response protocol.
- (C) 1 Mbit for the erase+program phase via `SET_CAN_BAUDRATE 0xC7` (data[1]: 0=500k, 1=1M), bench-only - the car/console bus stays 500k, the host switches back before verify/reset. **The switch is a REBOOT, not a runtime canStop/canStart**: the runtime CAN restart wedges the AT32 CAN peripheral (link dead at both speeds, power-cycle-only recovery, IWDG did not help - it is not a dead main loop). Flow: SET_CAN_BAUDRATE answered at the old speed -> bootloader stores the rate in SharedParams slot 4 (`firmware/hw_layer/openblt/shared_params.c`, `.shared` section survives resets) and NVIC_SystemResets -> main() reads slot 4 and clears it -> CanInit boots at the requested speed. The XCP session dies with the reboot, so the HOST re-CONNECTs at the new speed (never GET_STATUS): `switchBaudrate` in `OpenBltCanFlasher.java` re-CONNECTs in a tight no-sleep loop bounded by `baudReconnectMs` (3 s default).
- **RETIRED 2026-08-29 (commit 87d9f2c2eda): the 1M program phase is DISABLED host-side.** The 1M runs corrupted the image with the SAME +40 ADD11 offset in both the batch and the ACK-per-frame mode while every frame was CRC-valid and ACKed - CAN CRC is end-to-end, so the wrong bytes were formed HOST-side (MacCAN driver / PCAN-USB dongle after the baudrate re-init); the bootloader is exonerated. Plus, even on a perfect adapter 1M cannot pay for itself: two switch reboots (~7 s) + ACK-per-frame program (~38 s) > the 500k batch (45.0 s verified). `--1mbit` now flashes at 500k with an explanatory message; the switch machinery stays behind `--1mbit-force` (`Config.oneMbitAllowed`) for a future working driver. Final state: 265 s -> 68.5 s (A, window-pipelined) -> **45.0 s (B, 500k deferred-ACK batch, verified)**; the remaining floor is the MacCAN USB round trip, hardware.
- **Ordering invariant (load-bearing): the 1 Mbit backdoor window (6 s) MUST exceed the 5 s no-traffic fallback.** The fallback (`OpenBltCanApplyBaudrate` in `openblt_can.cpp`, fires only for valid frames via the ID/type check in `CanReceivePacket`) reboots the ECU back to 500k while the bootloader still runs; with the old 2 s window the bootloader exited to the app before the fallback ever fired (dead code). Recovery chain when the host cannot/does not follow to 1M: 5 s no-traffic -> reboot to 500k -> 500 ms backdoor -> app at 500k; a host CONNECT at 500k triggers the app jump back to the bootloader, so EVERY ECU state answers a 500k CONNECT.
- **Host-side 1M failure is non-fatal**: MacCAN has no 1 Mbit support - when `PcanLink.setBaudrate(1M)` throws (or the ECU never answers at 1M), the flasher waits `baudFallbackAfterMs` (7 s, covers the 5 s fallback + 500 ms backdoor + margin), re-points the adapter at 500k, re-CONNECTs and CONTINUES the flash at 500k (`switchBaudrate` returns false, `oneMbitEnabled` cleared, no switch-back needed). `PcanLink.currentBaudrate` goes null on a failed Initialize so the next setBaudrate(500k) re-inits instead of wrongly no-op'ing.
- **Deferred-ACK batch is FORBIDDEN at 1 Mbit (host-enforced, commit e60e08f9024)**: a single lost frame silently shifts the whole 2 KB batch buffer (measured: the 1M batch run corrupted the image, caught only by the final checksum - ADD11 off by 40). The ECU cannot overrun (batch consumption is a 7-byte memcpy per frame), the loss is on the wire/dongle - at 1M the margin is 4x smaller. When the 1M switch succeeds the flasher forces the ACK-per-frame pipelined mode (any loss = loud timeout); the 500k path keeps batch (~45 s). 1M pipelined ~30-45 s.
- FakeCanLink mirrors the ECU-side reboot (session dropped, MTA reset, frames at a mismatched speed are dropped) and the 500k self-recovery (host re-pointing at 500k brings the ECU back); 14/14 flasher tests incl. adapter-refuses-1M and ECU-silent-at-1M.
- Deployment: BOTH the bootloader and the flasher must be updated together (`0xC8`/`0xC7` are rejected by old bootloaders with ERR 0x20; old bootloaders answer `--no-batch`). `rusefi_update.srec` does NOT touch the bootloader - a full `deliver/rusefi.bin` flash (openocd) is mandatory once. `openblt_can.cpp` includes `shared_params.h` inside `extern "C"` (C++ mangling broke the first link).
- **IWDG vs the 32 KB erase chunk (fixed 2026-08-29, commit 35def4be192):** the AT32 erase is ASYNC (start sector, poll OBF every 5 ms), and one PROGRAM_CLEAR erases 8 x 4 KB sectors in a single busy-wait of ~400-460 ms inside `NvmErase` - the bootloader main loop never runs, so BootTask/CopService never feeds the IWDG (~411 ms window at the 40 kHz LSI). First --1mbit run died on the FIRST erase; the earlier 500k run survived only by feed phase. Fix: `wdgResetI` between sectors in `intFlashErase` (`flash_int.cpp`, `#if HAL_USE_WDG`): long healthy erases are safe at any window, a HUNG single sector still trips the watchdog. Any code that adds a new bootloader busy-wait must keep the max un-fed span << the IWDG window or feed the WDG inside.
- Flasher: `java_console/bin/openblt_can.sh` -> `:openblt_can:fatJar` (auto-builds) -> `com.rusefi.openblt.OpenBltCanFlasher`. Unit tests: `./gradlew :openblt_can:test`.

### m74_9 flash procedure over CAN (memorized commands, run from the repo root)

1. Close ALL Java (the console steals the PCAN adapter - see above). ECU powered, PCAN-USB connected.
2. Connectivity check (connects to the bootloader, prints the station id, then PROGRAM_RESET returns the ECU to the app):
   ```bash
   java_console/bin/openblt_can.sh --probe
   ```
3. Flash the fresh srec (the jar auto-builds via `:openblt_can:fatJar` if missing; the script cd's to java_console/ so the default srec path does NOT resolve - always pass the path):
   ```bash
   java_console/bin/openblt_can.sh firmware/build/rusefi.srec
   # same image under the bundle name (symlink to the file above):
   # firmware/rusefi.snapshot.m74_9/rusefi_development_260822_m74_9_1930129764_local_update.srec
   ```
   Options: `--channel <n>` (default 1), `--connect-timeout <s>` (default 8), `--no-verify`, `--no-reset`, `--verbose`, `--no-batch`, `--no-pipeline`, `--1mbit`. No response within the timeout = old firmware without the canOpenBLT trigger: power-cycle the ECU WHILE the tool is running (the bootloader listens ~1 s after reset); the tool retries CONNECT for the whole timeout. Expected duration with the batch flasher: **~45 s** for the ~695 KB app; `--1mbit` either completes (~35 s) or logs "continuing at 500 kbit" when the adapter has no 1 Mbit support (non-fatal).

### Flasher response-stream desync: duplicate CONNECT reply on app-jump entry (fixed 2026-10-02)

`FATAL: BUILD_CHECKSUM(0x08010000, 32768) failed: RES [FF]` + `Bootloader station id length: 16842760 bytes` = the host's response stream is shifted by ONE: `16842760` = 0x01010008 = LE-32 of a CONNECT response parsed as the GET_ID station-id length (rusEFI builds are INTEL byte order - BOOT_CPU_BYTE_ORDER_MOTOROLA=0 - so the CONNECT reply bytes 4..7 are [dto_lo=8, dto_hi=0, proto=1, transport=1]); `RES [FF]` = a stale 1-byte ACK where the 8-byte BUILD_CHECKSUM reply was expected. Trigger condition: the session entered the bootloader from a RUNNING app via the CAN trigger (frameId==BOOT_COM_CAN_RX_MSG_ID && DLC==2 -> jump_to_openblt); a bootloader already running (or entered from power-on) is always clean. XcpClient.request() accepts ANY positive reply with no command correlation, so one extra frame desyncs everything; erase/program cannot detect it (all replies are identical 1-byte [FF] ACKs) and the failure surfaces only at the first 8-byte-response command - AFTER the image is erased. FIXED host-side (station-id handshake: drainRx + SYNCH-answered-negatively check + GET_ID length in {7,12}, refuse to flash on garbage; verify drains + re-issues once) and bootloader-side (CanInit releases RX FIFOs after canStart). STILL OPEN: the exact emitter of the extra CONNECT response (hal_lld_init resets APB1/CAN1 at every boot, so stale-FIFO survival is REFUTED; one frame = one response in the bootloader) - settle with one `--verbose` flasher run. Note: the 0xBF board-signature reply is truncated to 7 chars over CAN (8-byte DLC - 1 PID byte).

### m74_9 OpenBLT app-update CRC: NvmDone order + the 4-byte write buffer (brick root cause, fixed 2026-10-02)

`NvmDone()` calls `FlashWriteChecksum()` BEFORE `FlashDone()`, and the AT32
write buffer (`FLASH_ECC_LINE_SIZE = 4`) still holds the LAST 4-byte line of
program data at that point. Any CRC computed over flash inside
`FlashWriteChecksum` therefore reads that line as 0xFFFFFFFF; `FlashDone()`
flushes it right after, so the stored CRC never matches the finalized image and
the next boot's `checkImages` strands the ECU in XCP mode (console dead,
OpenBLT probe alive). `FlashWriteChecksum` (m74_9 OEM path) now flushes first
and readbacks the CRC word. INVARIANT: never compute a flash-content CRC in the
bootloader without flushing the write buffer first. Also: the app-only srec
ends 4-byte aligned, so the last line is ALWAYS pending until FlashDone - the
bug hit every single app-update session, not just unlucky ones.

### tool-openocd-at32 flash driver: NEVER `flash write_image erase` (8KB-sector model)

The at32f435xM.cfg driver probes bank1 as 31 x 8 KB sectors + one 0x1C2000
sector, but the real AT32F435 pages are 4 KB. Its erase of "sector 0"
(0x08000000, 8 KB model) erases only the real 4 KB page 0x08000000..0x08000FFF
= the OEM resident loader's first page, and the following 8 KB of writes then
hit non-erased cells (EPPERR). Flash this chip via the M749 CLI (UDS) or by
manual FLASH register programming over SWD; openocd write_image is
loader-destructive.

### Bootloader "ECU dead, bootloader answers" = reset-loop latch (2026-09-08)

The bootloader counts resets in SharedParams slots 1/2 (RAM that survives
resets): every soft reset (canOpenBLT jump into the bootloader, the flasher's
PROGRAM_RESET, probes) increments sw_counter, every watchdog reset wd_counter;
only POR/NRST clears them. rebootLoop = wd_counter > 10 || sw_counter > 15 ->
stayInBootloader = true -> CpuStartUserProgram is NEVER called (bootloader_main.cpp).
Symptoms: flasher/XCP works, console ISO-TP gets 0 bytes, re-flashing (incl. old
known-good builds) makes it WORSE (each flash adds >=2 soft resets). Recovery:
FULL power removal >=5-10 s (m74_9: the L9779 SBC holds VCC through quick key
flicks, so a key cycle does NOT clear the counters) or NRST. Do not diagnose
firmware/config when the app never runs - check this latch first. Also
`wasConnected` holds the bootloader after any XCP session until the next
reboot (the flasher's end-of-flash PROGRAM_RESET reboots, returning the ECU
to the app).

**AT32 root cause (fixed 2026-09-08): the latch was triggered by the
bootloader's own IWDG arm racing the app boot, not by soft-reset
accumulation.** Commit 07aad871352 made the bootloader arm a 500 ms IWDG in
CopInitHook AND made the app re-arm it to ~4 s in boardInit + feed from the
20 Hz slow callback. On AT32 the bootloader window is really ~410 ms (LSI =
40 kHz, not 32.768 kHz) and `BOOT_BACKDOOR_ENTRY_TIMEOUT_MS=1000`, so the
bootloader arms, waits 1 s, jumps to the app - but boardInit (where the app
re-configures the WDG) is reached LATER than the remaining ~410 ms, so the
bootloader's watchdog fires on EVERY app start: ~1 s reset loop, wd_counter
climbs past 10, permanent latch. The bootloader must NOT arm the IWDG on
AT32 (`IS_AT32F435` -> `HAL_USE_WDG=FALSE` in bootloader/Makefile; m74_9
board.mk guards its `HAL_USE_WDG=TRUE` with `ifneq
($(IS_RE_BOOTLOADER),yes)`); the app's own watchdog is unaffected. SWD
recovery of a latched ECU: invalidate the SharedParams buffer (`mww
0x20000000 0` at 0x20000000) so SharedParamsInit zeroes both counters on
next boot, then `reset run` - no need for a perfect power collapse.

## EFI_USE_OPENBLT: USE_OPENBLT=yes does NOT enable the app-side OpenBLT code

`USE_OPENBLT=yes` in `meta-info.env` only adds `hw_layer/openblt/shared_params.c` to the build. The C++ side (`can_rx.cpp` CAN trigger, `jump_to_openblt()` body in the port's `*_common.cpp`, `reboot_openblt` console action, `show_blt_version`) is guarded by `EFI_USE_OPENBLT`, which is defined ONLY in `config/stm32f4ems/efifeatures.h` with default **FALSE** - and no board overrides it. A board that runs on top of the OpenBLT bootloader MUST `#define EFI_USE_OPENBLT TRUE` in its own `efifeatures.h` **before** including the stm32f4ems header (that header uses `#ifndef`).

Also: `efifeatures.h` edits do not trigger a rebuild (object deps track `pch/pch.h`, not headers included by the pch) - `touch firmware/pch/pch.h` after any efifeatures change. And do not verify preprocessor state with `strings` on the ELF (DWARF matches compiled-out string literals) or on LTO object files (GIMPLE bitcode) - use `objdump -s -j .rodata` / disassembly of the linked ELF instead.

## F-port pins are ADC3-only (STM32F4 / AT32F435): EFI_ADC3_SLOW

## L9779 VRS (flying wheel) input on m74_9: full adaptive mode is software-only

The crank VR signal on m74_9 does NOT reach the MCU directly. Measured on the board (the KiCad schematic lies: it draws OUT_VRS on L9779 pin 25, the datasheet says pin 8; the 74HC14 power pins are drawn swapped):

- crank sensor connector AA1/AB1 -> 10k -> L9779 pin 6 (VRSP) / pin 7 (VRSN)
- L9779 pin 8 (OUT_VRS, **open drain** - needs an external pullup) -> series R -> 74HC14 pin 1 (input, INVERTING) -> pin 2 -> PF8 (`triggerInputPins[0] = Gpio::F8`)
- The 10k series resistors are the ST reference circuit: the datasheet hysteresis table is quoted "with 10 kOhm ext resistors" (hysteresis current x 10k = hysteresis volts at the input).

The L9779 has a full adaptive VR conditioner (differential amp -> peak detector -> 5-level quantizer -> hysteresis scaling + adaptive temporal mask filter + sensor OL/SC diagnostics), configured over SPI:

- CONFIG_REG1 @ 0x01, bit1: 0 = limited adaptive (reset default), 1 = full adaptive. Reset 0x08.
- CONFIG_REG5 @ 0x05: bit5 = VRS diag enable (full mode) / force 5 uA min hysteresis (limited mode); VRS_MODE [4:3] = 11 -> auto hysteresis + auto filter both ON, 01 -> auto hyst ON + filter OFF; VRS_HYST [2:0] 000 = 17 uA / 347 mV @10k, 001 = 5 uA / 100 mV, 100 = 32 uA, 101 = 51 uA, 111 = 0 uA (test only). Reset 0xd8 = VRS_MODE 11 (both ON) + 17 uA floor.
- **The current VRS config is the DATASHEET one, not the stock script (2026-08-24, per user decision): `vrs_configure()` writes REG1=0x02 (full adaptive) + REG5=0xd8 (auto hyst ON + auto FILTER ON + 17 uA floor) - NO ramp.** The auto-adaptive time filter (Tfilter = 1/32*Tn, 4..200 us, adaptive to the tooth period) is the chip's designed VR noise rejection; the previous stock-script ramp ran VRS_MODE=01 (filter OFF) with VRS_HYST stepped 100..111 (32/51/17/0 uA) - a config that lost exactly one tooth per revolution at ~2000-3400 rpm (C9003 57/58, C9007/C9008 tooth errors ±11-15 deg) on both the REG4/REG6-removed AND the restored builds, so the ramp itself was the problem. The stock's VRS_HYST ramp is also largely a no-op per the datasheet ("If the auto adaptive hysteresis is OFF the hysteresis value can be selected using VRS_Hyst bit") and ends at 111 = "test purpose only". Stock tables verified in the binary at 0x4EF8C: REG5 0C/0D/0E/0F, REG4 0B/0A/09/08, REG6 07/05/06 (THREE values, not four). CONFIG_REG4/6 are power-management registers (NOT VRS) and are no longer written by the VRS path; CONFIG_REG6 is applied once (L9779_CONFIG6_PWR=0x06) with the WDA time base pinned to 64 kHz. Registers are write-only and reset on power cycle - a bad value is always recoverable.
- Deadlock escape (datasheet 6.14): if the VR amplitude stays persistently below the minimum hysteresis the output can deadlock; in limited mode CONFIG_REG5 bit5 forces 5 uA min hysteresis (not glitch-free).
- **Edge polarity (measured 2026-08-20)**: the L9779 VRS zero crossing lands on the **FALLING edge of PF8** (sensor -> L9779 VRS -> OUT_VRS -> inverting 74HC14 -> PF8). rawtrg variance analysis: F-anchored tooth periods 6.0% detrended std vs 2.6% for R-anchored - the rising edge is the hysteresis-return edge and moves with signal amplitude. Tune must use `invertPrimaryTriggerSignal = Falling`; the F->R split is a constant 38% of the tooth, so switching edges shifts the sync reference ~2.3 deg (offset 114 -> ~112, verify with a timing light). Analysis: `.tmp_edge_analysis.py` (rawtrg dump convention: `rXXX[i]` = type of the edge STARTING delta `dXXX[i]`). Caveat: this proves only that falling is the most REGULAR edge in the digital stream (rawtrg captures pre-debounce); the zero-crossing interpretation must be confirmed with a strobe at fixed cranking timing (mark must not drift with starter speed).
- **Debounce vs edge duty at high rpm**: `custom_board_triggerDebounceUs` (m74_9, floor 100 us) applies to BOTH polarities before the useful-edge filter. With the constant 38/62 F/R duty the useful edge arrives 61-98 us after the previous opposite edge at 6500 rpm - colliding with the 100 us floor (tooth period 159 us). Harmless at cranking (2-5 ms gaps), but before sustained high-rpm running either tie the debounce to the selected polarity or lower the floor.

**HI/PV hysteresis quantization table (datasheet Tables 42/43, recorded 2026-08-24) - the decoder-side level-estimator input:**

| Level | HI current min/typ/max | mV @20k (datasheet) | mV @10k (OUR board) |
| --- | --- | --- | --- |
| PV1 < 930 mV | HI1 = 3/5/7 uA | 100 | 50 |
| PV2 930..1600 | HI2 = 7/10/13.5 uA | 200 | 100 |
| PV3 1600..2300 | HI3 = 12.8/17/23 uA | 347 | 173 |
| PV4 2300..3000 | HI4 = 23/32/41 uA | 644 | 322 |
| PV5 > 3000 | HI5 = 35/51/65 uA | 1020 | 510 |

Design invariant: H/Vp = 11-17% at every band boundary - the auto-H keeps the hysteresis ~1/7 of the peak, so t_high stays 40-46% of T at every level and the eat condition (t_high < T/32) is unreachable in steady state at ANY rpm. The post-gap early edge (gap reads 2.4-2.5 instead of 3.0) is the peak detector re-quantizing DOWN during the missing-teeth gap (H_old -> H_new), the first tooth's rising flank crossing +H_new early: measured shift = (H_old - H_new)/slope, the falling edge stays at the true zero crossing (crosses -H_new). The 1/32 filter lag CANNOT eat a tooth (needs a 15x period drop per tooth); the eats are peak-detector dynamics at the gap/transients, not the time filter.

**VRS time-filter CONDITIONS (datasheet 6.14.2) and the single-tooth loss at 1763-4005 rpm (worked out 2026-08-24):** the filter applies to int_vrs in two ways: (1) RISING edge (int_vrs low->high = OUT_VRS rise = PF8 fall = the rusEFI decode edge): if the high level lasts < Tfilter the edge is SUPPRESSED entirely; otherwise it appears DELAYED by Tfilter - this is the ONLY edge the chip can eat; (2) FALLING edge: not delayed, masked for Tfilter after. `Tfilter(n+1) = 1/32*Tn` (one period behind, `if int_vrs > Tfilter(n)` guard blocks only a ~32x speedup), clamped 4-200 us, reset to 200 us on every re-enable of the flying-wheel function - every `vrs_configure()` call, i.e. boot AND every OUT_DIS heal (a heal eats at most 1-2 teeth above ~2375 rpm before re-adapting). Measured on the car (rawtrg 21:11, filter ON): edge duty 46/54 (F->R 46%), i.e. Tfilter+Td_off ~4% of T on the decode edge; the post-gap decode edge arrives ~0.5 pitch early (gap reads 2.4-2.5 instead of 3.0 - the auto-hysteresis re-quantizes on the missing teeth' small peak). The old 'constant 38% F/R' note above is NOT constant: the duty carries Tfilter+Td_off and varies with config/rpm. Steady-state eat margin is ~15x (t_high 0.46*T vs Tfilter T/32), so a real tooth is eaten only when the auto-hysteresis momentarily reaches the local amplitude near a peak-detector quantization boundary - exactly the 1763-4005 band of the 20:43 drive (19 C9003 clusters, 837/837 'newerr' with ratio 'Y', count 57/58).

**THE GAP OUTPUT IS A SPURIOUS REPLACEMENT EDGE, NOT AN EARLY REAL EDGE (measured from the full rawtrg 21:11 dump, 18 revs, 373-1129 rpm):** at the missing-teeth gap the peak detector re-quantizes DOWN during the gap, the missing region's residual signal crosses the lowered threshold ~0.63 pitch early, and the squared-signal LATCH then suppresses the real first-tooth rising edge (the output is already high) until the true falling edge at 3.0 pitch. So the decoder sees 58 edges (57 real + 1 spurious - count preserved, synctrace countErr=0) but anchors ~0.63 pitch = 3.8 deg ADVANCED. The shift is CONSTANT IN ANGLE across rpm (0.63 +-0.03 pitch at 373-1129 rpm) because the auto-H tracks amplitude (H/Vp invariant) - this is the hysteresis table made observable. **Fix: `custom_board_syncGapAnchorCorrection` (m74_9: cranking..7000, off for self-stim)** - the decoder measures (syncRatioAvg - measuredGap) per validated sync, EMA 0.5, clamped to [0, 1.5] pitch (a STRETCHED gap from acceleration never yields a negative correction), and retards the scheduling phase pair in TriggerCentral::handleShaftSignal (gapAnchorCorrectionDeg).

**Fix: `custom_board_syncAcceptToothLoss` (m74_9: cranking..7000 rpm, off for self-stim)** - the decoder accepts a ratio-validated gap candidate with a 1-2 count DEFICIT as a validated sync (boardTriggerSyncEvent kind 'T', printGaps 'toothloss'); deficit-only bound because noise inserts edges, never deletes; 3+ keeps the strict C9002 path. Cranking-band twin: `custom_board_syncEarlyGapWhileCranking` (kind 'A').

**VR AMPLITUDE MODEL (m74_9_vr_model.cpp, 2026-08-24) - rpm -> hysteresis level -> expected shift/eat-risk:** Vp = k*rpm (k = 'vrk <mV/rpm>' console command, 0 = all learning into level 1) quantized against PV 930/1600/2300/3000 mV -> level 1..5 -> HI 50/100/173/322/510 mV @10k. **The per-level shift table IS the correction state (the model is the DEFAULT)**: the decoder applies table[level] directly and TRAINS it from in-band per-sync measurements (triggerObserveGapShift, alpha 0.1); a stretched/corrupted gap never trains. Table + k persist to MFS (EFI_VR_MODEL_RECORD_ID, 'VRML', magic/version/CRC) on engine stop via m74_9VrModelPeriodic (custom_board_periodicSlowCallback) through the debounced flash gate - after the first drive the car starts calibrated. Eat-risk = Vp proximity to the nearest PV boundary (15% band) - self-validates k (eats should correlate with risk=YES). Calibrating k: one bench VR-peak scope measurement at a known rpm, or fit from the measured shift.

**DEBOUNCE STATE (2026-08-24, verified in code - do not confuse the two):**
- FLASH-GATE debounce (`custom_board_allowFlashNow`/`custom_board_allowTsBurn`, stoppedPolls >= 10): ON in the repo (commit 467e50ae519, landed 21:33). **NOT on the car's flashed firmware** - the 20:43-21:14 drive ran the OLD single-poll gate (that is why its MFS ID-3 writes landed ms-exact on the C9003 clusters). Flashing the new build brings BOTH the gate debounce and the tooth-loss tolerance.
- TRIGGER-INPUT debounce (`custom_board_triggerDebounceUs`): OFF in the code (commented out in board_configuration.cpp, DISABLED 2026-08-22, stock-rollback test) and the per-tooth gate itself is COMPILED OUT since 2026-09-23 (EFI_TRIGGER_DEBOUNCE=FALSE in the board efifeatures; shared default TRUE in trigger_central.cpp - unit tests install the override at runtime and keep the gate; synctrace 'debounce=N' stays 0). Do not re-enable blindly: the 100 us per-polarity floor collides with the 68 us half-tooth at 7000 rpm (see the duty note above).
- The 7000 rpm ceiling of the tooth-loss band: the user's target operating range; above it the 148 us tooth period approaches the L9779 Tout-min 100 us spec and the per-edge ISR budget, the filter floor (Tmin 4 us) becomes a larger fraction, and a tolerated 6-12 deg phase error at redline is knock-relevant - keep the strict (visible C9003) path above 7000 until the high-rpm regime is validated.


On both STM32F4 and AT32F435 every F-port pin (PF3-PF10) is an ADC3-only input - the ADC1/ADC2 slow+fast sampling cannot see them at all. Boards that wire CLT/IAT/O2/AC-pressure to F-pins (m74_9 does: CLT=PF5=ADC3_IN15, IAT=PF6=ADC3_IN4) need the `EFI_ADC3_SLOW` capability (stm32_adc_v2.cpp): it starts ADC3, samples the 8 F-pin channels (physical IN4,5,6,7,8,9,14,15 -> rusEFI EFI_ADC_32..39, order per the `adcChannels[]` table in stm32_adc.cpp) with a blocking `adcConvert` in the slow loop, and stores them at slow-buffer indices 32..39. Cannot be combined with `EFI_SOFTWARE_KNOCK` (compile error guards it). With ADC3 slow sampling the open-input reading of a thermistor pin (1500 ohm pullup to +5V, 3.3V-referenced ADC) is ~3.28V raw - the resistance conversion then reports 0 ohms/invalid, which is expected until a sensor is connected.

## Upstream hardfault / boot-log evidence notes (from master merge)

- **A guard-page hit is not always a MemManage exception.** With PRIMASK set (`port_disable`, `chSysHalt`), or when the fault happens inside another fault handler, it escalates to HardFault - so *every* handler in `firmware/hw_layer/main_hardfault.c` must `mpuDisable()` first and call `logHardFault()` (which stamps the backup-SRAM cookie *before* dereferencing `sp`) before touching the faulting stack. A second fault inside a fault handler is a core lockup: the IWDG then resets the ECU with `Reset Cause: Independent hardware watchdog` and no cookie, i.e. "rebooted, no info" (issue #10160).

## Reading a boot log's reboot evidence

`errorHandlerShowBootReasonAndErrors()` prints `Reset Cause`, OpenBLT `WD/SW resets`, `Power cycle count` and a `Last error type ...` block from `BackupSramData` (backup SRAM, `BKUP_RAM_NOINIT`, 4 KB at 0x40024000 on F4/F7, 0x38800000 on H7). Decoding rules:
- Since #10146 every deliberate `rebootNow()` stamps a `Reboot` cookie and every fault/panic path stamps its own, so `Reset Cause: NVIC_SystemReset` with *no* `Last error type` line means the backup SRAM did not persist, not that a reboot path was missed. `Power cycle count` is incremented on every `errorHandlerInit()`, so a `0` after any non-power reset is the same signal (RTC time still being correct only proves the backup *domain* is alive, not the SRAM content). Only RDP level 1->0 (readout unprotect / some programmer "unlock" flows) erases BKPSRAM on F4/F7.
- H7: ChibiOS `hal_lld_init()` has `rccEnableBKPRAM()` commented out ("not tested and unfinished"), so `baseMCUInit()` (`stm32_common.cpp`) enables the BKPRAM clock + backup regulator itself; before that change H7 boards could never keep a cookie or a boot counter. Not yet verified on H7 hardware.
- `SW resets` has been observed as `0` right after genuine app soft resets on F7 (#9931, #10160) even though the bootloader's `checkIfResetLoop()` should have counted them; the app zeroes both counters 5 s after boot (`errorHandlerResetCounters()`), so a non-zero value is only ever visible on the boot immediately after a reset. Root cause of the `0` not identified - do not treat those counters as evidence either way.
- **A critical error latched before `initHardware()` silently kills SD reports**: `initHardware()` returns at once when `hasFirmwareError()` is set (no SPI pad/pin setup) and `initMmc()` refuses the card, so the MMC thread parks at `die` and `errorHandlerWriteReportFile()` is never reached - the boot console is then the only evidence. This is why the watchdog-reset error is raised by `errorHandlerRaiseWatchdogResetError()` from `commonEarlyInit()` *after* `initHardware()` (not inside `errorHandlerInit()`), and why `initMmc()` exempts exactly that error via `errorHandlerIsWatchdogResetError()`. A watchdog reset with no cookie is reported as `NNNNN_fail_Watchdog.txt` (formerly `_fail_none.txt`, which the report-exists scan ignored). Any new "previous boot" error raised in `errorHandlerInit()` (e.g. `rethrowHardFault`, which additionally reads `engineConfiguration` before `loadConfiguration()`) has the same problem unless it goes through the deferred path.


## OpenBLT Bootloader Version Marker ("BLxx")

The OpenBLT bootloader binary carries no version of its own; rusEFI stamps an ASCII marker (currently `BL10`, historically `BL07`/`BL06` etc.) into the third *reserved* DWORD of the bootloader's vector table, at flash address `0x08000024`. To bump the version, use the `/bump-blt-version` skill (`.claude/skills/bump-blt-version/SKILL.md`) - it walks through both edits and the consistency check. The version is defined in **two places that MUST be bumped together** (both are tagged with the grep marker `search:openblt_version`):

1. `firmware/bin/set_bl_bin_version.sh` - a `printf | dd` that patches the ASCII bytes into the composite `rusefi.bin` (`$(DBIN)`) at offset `0x24`. Invoked from `firmware/bundle.mk` (`.h2d-sentinel` rule) only when `USE_OPENBLT=yes`, *after* hex2dfu has merged bootloader + firmware. So the marker is a post-build patch on the deliverable, not part of the compiled bootloader.
2. `BLT_CURRENT_VERSION` in `firmware/hw_layer/ports/mpu_util.h` - the same four bytes as a little-endian u32 (`0x37304C42` = 'B','L','0','7'), compiled into the **application** firmware.

Why this detects stale bootloaders: `rusefi_update.srec` updates only the application region and never rewrites the bootloader, so the marker at `0x08000024` stays whatever the last *full* `rusefi.bin` flash wrote. The console command `show_blt_version` (`firmware/console/eficonsole.cpp`, `EFI_USE_OPENBLT` only) reads flash via `getOpenBltVersion()` and prints `CURRENT` vs `UNEXPECTED` against `BLT_CURRENT_VERSION` - `UNEXPECTED` means the ECU runs new firmware on an old (or unstamped) bootloader.

Gotchas:
- There is no single source of truth: bumping the script but not the header (or vice versa) makes every ECU report `UNEXPECTED` (or lets stale bootloaders report `CURRENT`). The script's comment acknowledges this.
- A version bump does not change bootloader behavior by itself - it is a manual declaration that the bootloader build has materially changed; bump both places in the same commit as the bootloader change (see history: `BL06` 21e3d069285, `BL07` 438cf802ac8 / PR #9815).
- Only `rusefi.bin` gets stamped. Images produced by other rules (e.g. the `$(BUILDDIR)/rusefi.srec` rule builds from a separately generated `$(DBIN_CRC)`) do not pass through the stamping step.

## 60-2 trigger sync windows: asymmetric [1.6, 3.75] + second gap [0.8, 1.2]

`TT_TOOTHED_WHEEL_60_2` overrides the default `initializeSkippedToothTrigger` windows. The asymmetry is load-bearing for real cranking:

- **Low side widened to 1.6** (36-2 precedent, PR #4138): at first combustion the crank accelerates so hard that the missing-teeth gap (36 deg) takes less than 2.25x the preceding tooth time. With the old default the decoder misses the sync point, counts exactly 58 events (one full revolution of real teeth) and fires C9002 "expected 58/0 got 58/0" right where the sync point should have been - the count is exactly right, only the ratio check failed. Symptom on the car: engine catches, C9002, then spins without running.
- **High side stays at 3.75** (NOT 3.5 like 36-2): real 60-2 cranking data (`unit_tests/tests/trigger/resources/trigger_adc_real1.csv`, 322 RPM) shows the gap systematically stretched to ~3.6-3.75 by compression ripple. Copying 36-2's 3.5 upper limit desyncs nearly every revolution on that data.
- **Second gap [0.85, 1.15]** (tighter than 36-2's [0.7, 1.3]): 60-2 teeth are twice as dense in time as 36-2's, so adjacent teeth barely change ratio even under hard acceleration (6000 RPM/s at 300 RPM gives ~1.07). The tighter window rejects two false-sync patterns: the noise-shifted-tooth case that breaks `test_trigger_noiseless.cpp` noise#1 with a wider gap1, and the misfire-distorted pair (gap0 1.60 / gap1 1.20) that false-synced mid-revolution on a running m74_9 engine (C9003 "expected 58 got 51") and killed it - with [0.85, 1.15] the distortion is just one noisy tooth and the real gap re-syncs cleanly.
- Keeping the midpoint at 3.0 means `syncRatioAvg` stays 3, so the noiseless trigger filter gap prediction is unchanged.

If a field setup still shows C9002 at start (ratio outside [1.6, 3.75]), TunerStudio's "Use custom sync ratio" (`overrideTriggerGaps` + `triggerGapOverrideFrom/To` + `gapTrackingLengthOverride`) widens the window without a rebuild.

## Diagnostic timestamps: console MLG vs ECU clocks (m74_9 time-jump saga)

- `rusEFI_outputChannels_*.mlg` files in the console log dir are written by the **Java console** (SensorLogger -> BinarySensorLog), stamped with **PC wall clock** (`System.currentTimeMillis()*100` in the record header, one record per ~330 ms output-channels response). They contain NO packedTime field: `misc/mlg2csv/MlgToCsv.java` hardcodes the "time" CSV column and reconstructs it from the 16-bit record-header timestamps, so it always starts at 0 and is always smooth - it proves nothing about ECU clocks.
- The ECU's own SD-card MLG (`writeSdBlock` in `binary_mlg_logging.cpp`) stamps `packedTime = getTimeNowMs()` (NT clock, TIM5 4 MHz). Different producer, different timebase - check the file header's 69-byte `"Capture Date"` text block after the field descriptors to tell them apart (console-written files have it, ECU-written ones do not).
- synctrace/rawtrg are ECU-side. The sync ring (32 events) concatenates **all start attempts since boot**: a tens-of-seconds jump between event clusters is the real pause between attempts, not a clock bug. Cross-check against the console log's PC-timestamped "engine stopped"/coil-overcharge lines before blaming clocks (verified 2026-08-21: PC 64.8 s vs NT 63.4 s on the same two cranks - both correct).
- **rawtrg units bug (fixed 2026-08-21)**: the dump used to print NT ticks (4 MHz, 250 ns) labeled as us/ms - every value 4x too large. The infamous "251 s max delta" in the 22:32:52 dump is really 62.85 s, exactly the pause between the two cranks. Deltas/spans from old pastes must be divided by 4.
- **m74_9 key cycle does NOT reset the MCU (quick OFF->ON->START)**: the L9779 SBC holds VCC; KEY is only a logic input (DIA_REG9 KEY_ON_STATUS, read for the ETB gate). A quick key flick between start attempts leaves RAM, TIM5 and the rings alive; only a longer key-off (seconds+) collapses VCC - that is the "fresh boot -> empty synctrace" the user sees between sessions.
- WrapAround62 (`rusefi_time_wraparound.h`) can only misclassify sampling gaps **larger than its 2^30-tick window (268 s at 4 MHz)**; smaller gaps always produce correct absolute timestamps.
- m74_9 has a `timecheck` console command (prints systick_ms + raw TIM5->CNT + nt_ms in one line) and synctrace prints both `t=` (SysTick ms) and `nt=` (NT ms) per event - run timecheck twice with a known wall gap to settle any timebase dispute from one paste.

## Development Notes

- Supported IDE: Visual Studio Code
- Requires Unix-like OS (Linux, macOS, or Windows WSL)
- All PRs must pass CI gates (firmware builds for all boards, unit tests)
- Wiki: https://wiki.rusefi.com/
- Adding a new trigger: `docs/adding-new-trigger.md`
- TunerStudio General Notes: `.junie/ts-readme.md`

See also .junie/guidelines.md file


## Idle (ETB) State Machine & Scaling

- **Stock ETB position loop (RE 2026-12-05):** the loop rate is **calibration-driven, NOT a hardcoded 500 Hz** — `ETB_LOOP_FREQUENCY 500` in rusEFI is unconfirmed in the binary (SYSCLK=240 MHz, TIM2=30 MHz, period in `desc+0x14` from map `0x4d6`, estimate ~20–50 Hz). Stock `actual` (feedback) = redundant TPS consensus with **per-channel median-of-5** input filtering; the опора `reference` uses a 2-sample moving average → `actual ≠ reference` in stock, but rusEFI collapses both to `Sensor::get(Tps1)`. See `docs/m749_etb_tuning_session_record.md` «Сессия 5».

- Cranking (rpm < cranking_rpm): open loop, position = `cltCrankingCorr` x `etbIdleThrottleRange` / 100. CrankToIdleTaper lasts `afterCrankingIACtaperDuration` ENGINE CYCLES (720 deg each); `RpmCalculator::getRevolutionCounterSinceStart()` counts cycles, not revolutions, despite the name. Idling phase: open loop base + RPM PID, PID held off for `idlePidActivationTime` SECONDS after Idling entry (this is the "20 s open loop then closed" behavior). `fuelClosedLoopCorrectionEnabled` (lambda STFT) is a separate switch, often disabled on bench tunes.
- Cranking and idle tables share ONE scale: actual ETB opening = table % x `etbIdleThrottleRange` / 100 (`EtbController::getSetpointEtb`, `etbIdleAddition`). Raising the range to give warm idle headroom REQUIRES dividing `cltCrankingCorr` by the same factor to preserve cranking openings (m74_9: range 2->8, corr /4).
- **Stock idle torque-reserve scheme (m74_9, per user decision 2026-08-27)**: fixed throttle blade, torque regulated ONLY through ignition advance (no rpm-target or air adders). The timing PID (`useIdleTimingPidControl`, `idleTimingPid_*`) runs ONLY in `Phase::Idling` (never in crank taper/coasting - it resets there), on `instantRpm` vs target rpm, and its output is added to the advance as `timingPidCorrection` (`getAdvanceCorrections` in ignition_state.cpp; base advance = the `idleAdvance` table when `useSeparateAdvanceForIdle=enabled`). The usable reserve = `idleTimingPid_maxValue` minus the idle-band base: the old tune had base 26-27 deg with max +30 -> ~3 deg of reserve, so any load (fan) saturated the PID instantly and sagged rpm. Stock-style numbers now in 21129.msq: base 10-14 deg at 700-1300 rpm, max +20 / min -10 (total window 0..30 deg), p 0.15, i 0.03, soft entry 1 s. A zero `idleTimingPid_iFactor` = pure P = permanent droop under load. Timing-only reserve is ~15-20% torque - enough for fan/electrical/AC/clutch engagement; stock brake-creep ALSO uses its air loop, so if it is not enough the second layer is the air RPM PID (`idleRpmPid_*`, currently all zero) with small authority - same knobs, not a different architecture.
- **m74_9 air idle loop enabled, then frequency-decoupled after the 21:23 hunt log (2026-10-29, 21129.msq):** CURRENT STATE: the airflow second layer is a slow weak trim, the timing PID is the fast authoritative stabilizer: `idleMode` "Open Loop + Closed Loop" (IM_AUTO), `idleTimingPid` p=0.05 i=0.02 d=0 min=-20 max=20, `idleRpmPid` p=0.02 i=0.01 d=0 min=0 max=10, `idlerpmpid_iTermMin`=0 `iTermMax`=12, dead zone 50 rpm, `pidExtraForLowRpm` 10%, `idlePidActivationTime` 2 s. Sign chain (code-verified): `Pid::getOutput` error = target - input -> rpm below target = positive output -> added to the open-loop position in `IdleController::getClosedLoop` -> blade via `EtbController::getSetpointEtb` (`etbIdleThrottleRange`/100 x position; range 20 -> 10 position% = 2% blade) -> positive duty = OPEN on this board. Add-only (min=0) - the blade rises on rpm drop but never closes below the open-loop table. The failed first cut (p=0.05 i=0.05 max=20 dead zone 10) produced a 3-4 s limit cycle (rpm 675..1138 around the 900 target): the air I-term saturated (24.99/25) during a load dip and held the blade open through recovery -> 1138 overshoot -> +timing retard 17.4 deg total -> next dip. DURABLE FACT from that log: the pedal (DriverThrottleIntent) reads 1.23-1.24% at rest, so `idlePidDeactivationTpsThreshold`=2 applies the `getClosedLoop` TPS taper at ~0.38 scale to BOTH air gains - the loop ran at ~38% of configured gains; raising that threshold re-multiplies the air loop ~2.6x (next lever, not yet touched).

## m74_9 Throttle Flow Model (ME17 .clb curves)

- The stock .clb "Относительная/Обратная характеристика" files are the ME17 throttle flow MODEL (direct position->flow and inverse flow->position). On 21129 there is no MAF - flow is modeled from MAP (speed-density), so 4/1350/7-12 kg/h are model outputs, not measurements. **Reference flow = 1350 kg/h (`0x1dd` = max), min = 4 kg/h**; conversion "normalized % -> kg/h" = x13.5 (range [4,1350]). The two curves: direct `0x1dc` (30 pts, position% -> relative flow 0..100%), inverse `0x331` (31 pts, relative flow% -> position 1.35..100%); corrector `0x502` (10 pts, rpm 550..5550 -> 1.0..3.0). (Supersedes the earlier "2.6 kg/h @ 0% / +2.4 kg/h per 1%" numbers, which were a near-closed zoom, not the full 0..100% curve.) Warm-idle position band: ~1.5-5%.
- Empirical airflow anchor for the 1.6 L (MAP from logs): kg/h = 0.000557 x MAP(kPa) x rpm. Healthy 21129 warm idle: MAP 25-28 kPa at ~840 rpm -> ~11-13 kg/h. Criterion for idle calibration: warm idle holds target RPM at MAP 25-28 kPa.
- Stock "position %" diagnostics are the stock's own learned/linearized range; rusEFI % is autozero-based. Measured systematic offset on m74_9: rusEFI reads ~0.4% higher than stock (real closed stop = -0.4% in rusEFI).

## m74_9 ME17 .clb table format and mg/cycle -> VE conversion (2026-09-06, 30-column tune)

Durable facts for converting stock ME17 .clb tables into rusEFI tables (m74_9
`21129.msq`, all four tables now 30 columns via `VE_RPM_COUNT 30` /
`IGN_RPM_COUNT 30` in the board prepend.txt):

- **clb layout**: `MEproCalibFormat` header, then numeric lines (2 header
  numbers for plain maps, 4 for the fill maps - the extra two are metadata),
  then the data block, then `X1..Xn=` and `Z1..Zn=` axis lines. Data is
  ROW-MAJOR with X (rpm) varying fastest: each Z row is a contiguous block of
  nX values. Verified by the physical monotonicity of the ignition maps
  (advance must fall with load).
- **Fill maps (`Базовое_модельное_цикловое_наполнение`)**: X = rpm
  (600..6250, 24 bins), Z = manifold pressure in hPa (100..1500) - NOT load.
  Output = model air charge in mg per CYLINDER per cycle. The export files
  are missing the first 2 cells of the 100 hPa row (a 22-value row) - ignore
  them, the tables are consumed only above 200 hPa anyway. IM=0 = long
  intake (low-rpm VE peak ~95%), IM=1 = short intake (high-rpm VE peak ~91%).
- **Ignition maps (`Базовый УОЗ режим ЧН/ПМ`)**: X = rpm (500..6250, 17 bins),
  Z = load in mg/cycle (50..525, 17 bins), output = advance deg. ЧН = partial
  load, ПМ = full power. rusEFI has no mg/cycle ignition-load source (options:
  None/MAP/TPS/Acc Pedal/Cyl Filling %), so the advance tables were converted
  to the MAP axis via the fill model: mg = fill(rpm, kPa*10 hPa), then
  advance = interp at that mg (clamped flat outside 50..525 mg).
- **mg/cycle -> VE% reference (matches rusEFI exactly)**: rusEFI's 100% VE =
  idealGasLaw(V_cyl, 101.325 kPa, 20 C) with V_cyl = displacement/cylinders
  = 0.4 L and R = 0.28705 (`getStandardAirCharge` in fuel_math.cpp) =
  481.65 mg. So VE% = mg x 21.037 / MAP[kPa]. The SD air-mass math then
  applies the ACTUAL tCharge temperature (`getAirmassImpl`), i.e. the
  conversion normalizes to 20 C and the tune's tCharge blending absorbs the
  temperature effects - same as any imported VE table.
- **Second tables in the msq**: page 4 fields (secondVeTable etc.) live in a
  separate `<page number="3" size="...">` XML block after the page-0 block;
  the rusEFI console Load Tune DOES apply them (mergeCalibrationsWithPartial-
  Failure reads all ECU secondary pages, DefaultTuneMigrator copies secondary
  ini fields, CalibrationsUpdater burns only changed pages) - NO board-code
  defaults are needed or wanted. Page number = 0-based index into the ini
  page table (0x0300 second tables = 3); nPages in versionInfo must match.
- **30-column rpm axis**: 600, 800, ..., 6200, then 6250 (last step 50 rpm -
  bins are free-form). Load axes stay 16 rows of MAP kPa (20..100). With
  IGN/VE_RPM_COUNT=30 the page sizes are: page 0 = 18500 B, page 3 (LTFT) =
  3840 B, page 4 (second tables) = 2220 B - all far below the 65536 B TS
  protocol ceiling.

## m74_9 online УОЗ (ignition advance) optimization (2026-10-29 analysis, see docs/ignition_online_tuning_analysis_2026-10-29.md)

The two signal channels for finding optimal advance on the road - and their
actual readiness:

- **Knock chain = complete hardware + DSP, but un-tuned and never validated on
detonation.** AA3 knock sensor -> SGM321/LM321 conditioner -> PA0 = ADC1 IN0
(shared with the slow ADC; the slow chain is aborted/resumed around each
window). Software: biquad bandpass at knockFrequency (21129.msq = 7000 Hz ==
2 x bore2frequency(0.082) ~= 6988 Hz), window knockDetectionWindowStart
(=20 deg) + knockSamplingDuration (=15 deg of samples), per-cyl RMS in
RELATIVE dB (10*log10 mean square - not physical dB), per-cyl peak hold 50 ms,
threshold = knockBaseNoise x knockNoiseRpmBins (rpm-only floor), gains
knockGains[c] (rpm x load), retard controller (knockRetardAggression = % of
distance-to-minus-20-deg per event; reapplyRate in deg/s; maxKnockRetardTable).
21129.msq state: aggression=0, baseNoise=-20 dB flat, gains=0 -> the loop
measures/logs but is EQUIVALENT TO OFF (never protects, never searches).
First real work item for any knock-based advance tuning: map the noise floor
vs rpm (spectrogram: enableKnockSpectrogram=yes; or medians from
m_knockLevel/Knock: Cyl MLGs) and set floor + 4-6 dB, aggression 40-50%,
max retard 8-10 deg. knocktest/knockpin are the bench diagnostics.
- **Torque = DynoView virtual dyno** (EFI_DYNO_VIEW, dynoview.cpp): wheel
acceleration from VehicleSpeed (Largus CAN on this board) -> hp/torque TS
channels, updated in the 20 Hz slow loop; Lua getOutput("hp")/getOutput(
"torque") reach them. dynoCarGearRatio=1.0 in the msq (absolute Nm need the
real gear; the sweep argmax is scale-invariant).

**Correction order (load-bearing for any trim design), engine2.cpp L223-285:**
timingAdvance[c] = [map + blends + idle table + idle timing PID + IAT/CLT +
luaTimingMult/Add] - knockRetard - limpRetard + getCylinderIgnitionTrim(c, rpm,
load) + sparkHardwareLatency. Lua add applies BEFORE the knock retard (a search
riding on setTimingAdd stays protected); the per-cylinder board hook
custom_board_getCylinderIgnitionTrim (ignition_state.cpp L292, board_overrides.h)
is the permanent per-cyl trim injection point.

**Method taxonomy (durable):** (A) knock-limited borderline search for high
load (quiet 2 s -> +0.5..1 deg; event -> -2..3 deg + mark cell, final = last
quiet minus 2 deg street-fuel margin) - sharp signal, but detonation risk; the
tuned stock controller IS the safety net. (B) torque-plateau sweep for mid
load (+-3 deg, 3-5 s per point, parabola argmax; sensitivity near MBT is
0.5-1.5%/deg so road noise caps accuracy at +-1.5..2 deg) - flat road, fixed
gear/throttle, frozen STFT/LTFT required. (C) CA50 combustion phasing - NO
hardware on m74_9 (no pressure sensor, no ion sense; only the Saab CDM path
cdmInputPin -> engine->knockLogic remains in rusEFI).

**Context facts:** the 30x16 advance map is the stock ME17 .clb conversion - the
online search is a +-2..4 deg TRIM on factory-calibrated base, not a
from-scratch tune; a per-cell anomaly is FIRST suspected as MAP-axis mapping
error (mg->kPa), verified by cheap 1D sweeps. Narrowband lambda AK3 is unusable
as a mixture reference (1:1 input, curve not re-anchored, 14.0 AFR ceiling) -
high-load knock search needs the rich WOT zone confirmed by other means.
Advance must NEVER be varied in idle (separate idle table + timing PID =
another controller; gate any trim on isIdlingOrTaper/TPS threshold). Persist
results by hand into ignitionTable after a session - no TS-burn while driving
(MFS stalls).

## m74_9 stock idle УОЗ (ignition advance) reverse-engineered (2026-12-05, see docs/m749_idle_ignition_analysis.md)

Durable facts for porting the STOCK idle ignition chain (companion to the
air/torque side in docs/m749_throttle_idle_*.md):

- **LSB of all stock УОЗ maps = 0.375° = 3/8°** (`raw = deg × 8/3`), NOT a
  power-of-2 Q. This is why rebind-by-Q (docs/.m749_throttle_idle/rebind_moment.py)
  finds 0 matches for ignition maps — match by `raw × 3/8` instead. Moment-model
  УОЗ maps (`0x6d0`..`0x6d3`) are ×128 finer (`raw = deg × 1024/3`).
- **Base idle advance** = map `0x19a` (=`0x1a8` ЧН =`0x1a9` ПМ, identical in this
  calib), 17×17, axes rpm 500..6250 × load 50..525 mg/cycle, values 31.5..43.5°
  (flash `0x08067648`/`0x080670C4`/`0x08067308`). Min-advance `0x19e` (−15..28.5,
  `0x08067BF0`) / `0x1a0`; optimal `0x6d2`. All in group `0x0803C004`.
- **Idle ignition PID** = `FUN_080a41cc` (caller `FUN_08099d1c`, NOT the idle hub
  `FUN_0802a54e`): P=`0x6b2`=205 → **0.4004 °/rpm** (`(205·err)>>3`, Q6 ÷64°),
  I=`0x6b3`=17 (`acc32 += 17·err·256`, Q16), I-clamp `0x6b4`/`0x6b5`=[−960,1280] =
  **−15..+20°**, enable window `0x6b6`=[9216,13440]=**576..840 rpm** (rpm×16,
  inferred). Output reserve УОЗ → RAM `0x200040EC` (Q6).
- **Torque↔УОЗ efficiency** curves: `0x6cd`/`0x1bf` (identical, Q14, deviation
  0..81/78° → 1.0..0.01), `0x6cc` (inverse, 195 pts, 57..0°), `0x1c0` (lambda).
- **Corrections**: lambda `0x1af`=−5.25° (0.375°/LSB), fill `0x1ac` (1.0..0.30),
  CLT `0x1ab` (0..0.857), temp `0x1a6`·`0x1a7` (=0 here), dyn `0x543`/`0x545`,
  multiplier `0x541`. Reserve `0x200040EC` goes into the moment chain
  (`FUN_08033a6c`/`FUN_0801a228`) and dwell (`FUN_080906a4`→`FUN_080904c0`), NOT as a
  direct add to base advance.
- **Spark executor (chain closed statically 2026-12-05):** УОЗ `0x20001F08` (0.375°/LSB)
  → `FUN_08024298` (rate-limit, ×1, clamp −30..+60°) → `FUN_08023680` (base angle) →
  `FUN_08023a94` `angle = 480−base − 0x706·freq·phase/8192/375000` (const
  `0x165E9F81=2⁴⁷/375000`) → `0x20001FCC` → `FUN_08005eec` → TIM8 CCR1 `0x40010434`;
  charge/dwell `FUN_0801c2c4` → TIM8 CCR2 `0x40010438`. `0x20003D42`=tooth freq
  (180 MHz/period), `0x20003D44`=RPM — both NOT УОЗ. Reserve `0x200040EC` enters the
  moment chain + dwell, NOT the base advance directly.
- **Stock-vs-rusEFI УОЗ gap analysis** (idle + non-idle, incl. knock tables
  `0x252..0x26c` + controller `FUN_08025d8c`, and the concrete `21129.msq` changes) —
  `docs/m749_ignition_stock_vs_rusefi.md`.
- **Idle УОЗ PID implementation plan** (closest-to-stock smoothing/rate-limit/gates,
  WITHOUT torque model; pseudocode + new config fields) —
  `docs/m749_idle_timing_pid_plan.md`.
- **Calibration decoding gotchas (non-УОЗ, 2026-12-05):** RPM calibration = Q1 (÷2) but
  runtime filtered signal = rpm×16 (`rpm×2 → ×5 → ×2/5 → ×8`); `rebind_moment.py` reads only
  `raw[0]` for N-element scalars (false matches); knock tables `0x252..0x26c` use a different
  descriptor format; УОЗ maps use LSB 0.375° (not power-of-2). See
  `docs/m749_calib_decoding_workflow.md` §9.

## Building in a git worktree (merge validation)

- Gradle fails if the worktree directory name starts or ends with '.' ("project name must not start or end with a '.'") - name the worktree dir without dots (e.g. `wt-master`).
- `gen_config_board.sh <board_dir> <short_name>` needs `java_tools/configuration_definition/build/libs/config_definition-all.jar` (build with `./gradlew :config_definition:shadowJar`) AND `tunerstudio/generated/signature_<board>.txt` (run `firmware/gen_signature.sh <board>` first).
- `make` in unit_tests/firmware triggers `git submodule update --init`, which FAILS on the rusEFI ChibiOS fork commit (not on the remote). Workaround for worktrees: symlink the populated submodule dirs from the main checkout. List needed so far: firmware/ChibiOS, firmware/ChibiOS-Contrib, firmware/libfirmware, firmware/ext/lua, firmware/ext/uzlib, firmware/ext/magic_enum, firmware/controllers/lua/luaaa, firmware/controllers/can/wideband_firmware, misc/hex2dfu, java_console/luaformatter, java_console/peak-can-basic, unit_tests/googletest.
- ARM toolchain on this Mac: /opt/arm-gnu-toolchain/bin (add to PATH for board compiles).

## m74_9 / 21129 lessons from the 2026-08-22 idle marathon (car-tested)

- **🔴🔴🔴 RED - Bench/debug ECU resets every ~5 s after boot - KNOWN DEBUG BEHAVIOR, NEVER INVESTIGATE, NEVER ASK, NEVER RE-DIAGNOSE. 🔴🔴🔴** Console logs show `Reset Cause: NVIC_SystemReset or by debugger` + `SW resets: 1` / `WD resets: 0` (or, after the 260822 bundle build, `Reset Cause: Power on/power-down reset` + `SW resets: 0`) on a ~5 s period (seen in efi_log_2026-08-22_14_59_57 and efi_log_2026-08-22_20_44_08). The user confirmed this is a deliberate debug behavior of the bench build; treat those resets as expected background noise when diagnosing other symptoms. The reset-cause label can differ between builds - that does NOT make it a new bug.
- **ETB duty sign: positive = OPEN on this board** (the pedal works through the +21 bias). The old `etbBiasValues` had a NEGATIVE zone (-17..-20 duty at 0-4% targets) that sat exactly on the idle target zone at range 20-30: the idle got a closing feedforward, the blade sat on the physical stop (0.6%) and the engine stalled after cranking. Range 50 "worked" by accident: the target (5.5%) landed in the positive zone and the blade hung on the limp-home spring equilibrium (~6%) while a start-rail integral kept the net duty negative. The blade cannot go below 0 - 0 is the physical stop (tpsMin 4.517V > tpsMax 0.37V, inverted sensor, correctly calibrated). Bias curve now -12/-10/-8/-5/0/21/22/25 at bins 0/1/2/4/7/98/99/100 (ETB_BIAS_CURVE_LENGTH=8): zero at the spring rest (7% bin), gentle closing below, high end 21/22/25 untouched. **The earlier 9-value list (-12/-10/-8/-5/0/20/21/22/25) broke tune load with `IllegalStateException: etbBiasValues: 9 values while expecting 8 by 1 total 8` - the array is fixed 8x1.**; range = target_TPS / base% (30 with the warm base 11%).
- **`revolutionCounterSinceStart` counts decoder SYNC events, not real 720 deg cycles** (increments on trgEventIndex==0 gated by lastSyncWasClean). A desync at the catch (real gap ratio stretched to 4.1 > window) makes wasSynchronized=false, which bypasses the position/elapsed-time gates -> sync storm (trgSync 0->20->31 in 0.3 s) -> the counter races 5-10x -> the crank-to-idle taper and cranking-cycle tables advance on fake cycles -> throttle collapse -> stall. Measured gap0: 2.19-2.63 clean, up to 4.1 at the catch collapse -> triggerGapOverrideTo1 = 4.5.
- **During a trigger storm the rpm sensor value flaps 0/300+ at ~1 kHz.** Never key logic on `SensorType::Rpm == 0` or `>= 300` without hysteresis: the first VRS ramp re-arm did exactly that and toggled the L9779 VRS config start/end at 1 kHz (800 SPI frames in 1.6 s, 14:34 log), feeding the storm. Use `rpmCalculator.isStopped()` + a 500 ms stopped-time debounce.
- The L9779 VRS registers are write-only and survive a quick key cycle on m74_9 (SBC holds VCC, KEY is logic-only): the old ramp END (max hysteresis floor) from the previous run swallowed the next cranking's teeth -> C9002 at the catch. As of 2026-08-22 the driver replicates the STOCK 4-step ramp (IC_EMS config script at 0x4EF8C in the stock dump): REG5 0x0C->0x0D->0x0E->0x0F, REG4 0x0B->0x0A->0x09->0x08, REG6 0x07->0x05->0x06, stepped at 150/300/600 rpm from the driver thread and re-armed on engine stop (500 ms debounce) or ignition off - do not regress it to a latch. The chip's peak detector is NOT readable (write-only registers), so rpm is the only amplitude proxy.
- **CORRECTION 2026-08-24: of the stock ramp's three registers, ONLY REG5 (0x05) is VRS. REG4 (0x04) is power management (PWL_TIMEOUT_CONF/ISO_SRC/LOCK), REG6 (0x06) is power management + WDA time base (PWL_EN_N, PSOFF, VDD5_UV RST/WDA masks, CONFIG6 bit1 = f_clk 64/39 kHz).** The stock's REG6 steps 0x07->0x05->0x06 FLIP THE WDA TIME BASE to 39 kHz at some ramp point (the 0x05 has bit1=0): response time becomes (1+101*10)/39kHz = 25.9 ms, window [25.9, 38.5] ms, while the feed is clamped to 27 ms -> misses -> EC climb -> WDA kill pulses during the catch. The ramp is GONE now (see the VRS section): CONFIG_REG6 is written ONCE (`L9779_CONFIG6_PWR`=0x06 at init + chip_heal_out_dis(true)), the time base never flips. CONFIG6 bit2 (VDD5_UV WDA mask) MUST stay 1: unmasked, a VDD5 undervoltage pulls WDA low and kills the blade on every cranking rail dip.
- **The revolution counter counts ENGINE CYCLES (720 deg), NOT crank revolutions.** `trigger_central.cpp`: `getCrankDivider(FOUR_STROKE_CRANK_SENSOR) = 2` -> `triggerIndexForListeners == 0` (and therefore `revolutionCounterSinceStart++`) fires once per 2 crank revolutions on the m74_9 60-2. Expected rate = rpm/120, not rpm/60. `afterCrankingIACtaperDuration` ("cycles") is therefore in 720 deg cycles: 20-30 cycles at 1500 rpm = **1.6-2.4 s** (not 0.8-1.2 s). The only writer is `onNewEngineCycle()` from `rpmShaftPositionCallback` (clean-sync + not-disturbed + time-gate guards) - no other bump site exists.
- **Console MLG 'time' axis compresses during the ISO-TP TX stall** - the console's 16-bit record-header timeline bunches records when responses stall, so delta-rev / delta-mlg-time shows a fake "race". For timing analysis ALWAYS use the ECU-side `running_timesincecrankinginsecs` (plain timer, engine2.cpp) and synctrace (nt= timestamps). Verified 2026-08-22 late night: x2026-08-22_23_32_34 showed tSinceCrank=2.3 s at MLG t=+0.3 s.
- **Post-fix state (2026-08-22 23:32-23:35 logs): the counter race is GONE.** Counter tracks rpm/120 exactly in settled running; only a residual +2-8 cycle spike in the first 0.1-0.2 s of the catch (decoder anchor drift). The taper now lives ~2.3 s of ECU time (27/30 cycles) instead of collapsing to ~0.2 s. VRS signal at running rpm is clean: synctrace 32/32 syncs countErr=0, rawtrg shows only rare isolated glitch pairs (e.g. 7250/3193 us) that the decoder absorbs without count errors.
- **OPEN: the car catches well and then falls/stalls** (23:32:34: rpm 0 at tCrk 3.5 s; catch ~1100-1678 rpm then decay to 0). Next investigation: post-catch airflow - taper blend (21.94 -> 17.78 -> 10.x basePos), idleMode = Open Loop (no PID catch), warm idle table values ~9-10% at 944-960 rpm target.
- **Unit-test mock clock gotcha**: the host mock NT tick is 10 ns (`US_TO_NT_MULTIPLIER 100` in `firmware/libfirmware/mock/global.h`) and the mock clock starts at 0 (`lib-time-mocks.cpp`). A `lastNt == 0` sentinel in time-gated code collides with a real timestamp (the first callback at mock time 0 stores 0) - use a separate bool flag (`hasCountedRevolution` pattern). Also: direct `rpmShaftPositionCallback` tests never compute cycle RPM (no trigger events fed -> `engineMovedRecently` false), so time gates that key on `cachedRpmValue` sit at their floor - prime with `setRpmValue()` in the test.
- **Firmware wedge signature (14:39, still open):** C9007 (tooth ~135 deg error) + C9002 -> TLE9201 outputs disabled -> MFS SD write 2441 ms (status 2) -> "CRITICAL error: gap in time" flood with IDENTICAL `now=` forever. `getTimeNowMs()` (NT/TIM5) froze: the trigger ISR storm starves the TIM5 ISR, the whole angle scheduler dies, the ETB duty freezes (throttle stays driven - "not released"), ignition-off does not help (the gates live in the dead slow loop), only a power cycle recovers. Planned fix: efiWatchdog detects the frozen NT clock and does NVIC_SystemReset instead of limping.

## m74_9 narrowband lambda (AK3/PF3) - input is 1:1, NO divider

- **The lambda input AK3 -> PF3 (EFI_ADC_37, ADC3_IN9, slow path) has NO divider - it is a direct 1:1 input.** Proven from logs on 2026-08-22 with a known-very-rich mixture: a rich narrowband saturates at ~0.85-0.9 V and PF3 raw read exactly 0.77-0.87 V (MLGs 13_02_39 min 0.843 V, 14_46_52 min 0.770 V still falling as the sensor warmed). A 2:1 divider would have shown ~0.42-0.45 V, the board's 1.555 divider ~0.55 V - neither matches. So the correct reference voltage for the AFR curve is the sensor's own 0.1-0.9 V read directly: stoich ~0.45 V, very rich ~0.85-0.9 V.
- **Current bug: `analogInputDividerCoefficient` (2.0 in the tune) IS applied to EFI_ADC_37** because m74_9's `getAnalogInputDividerCoefficient()` only special-cases MAP/TPS/PPS (1.555) and falls through to the global for everything else. `getAfr()`/`rawAfr` use `adcGetScaledVoltage()` = raw x divider, so every lambda voltage reads 2x: hot rich 0.85 V shows as 1.7 V, above the curve top 0.9 V, and `interpolateMsg` EXTRAPOLATES below the 0.9V->14 AFR point into meaningless AFRs (11.4-13.2 in the 14:46 log were extrapolation artifacts, not measurements).
- **Cold/disconnected sensor reads the rail: PF3 raw = 3.23 V ("input" 6.46 V with the 2x coeff)** - the board input has a pull-up for open-circuit detection. This is the sensor-not-ready signature, NOT a mixture value. There is NO voltage-based readiness gate for the analog narrowband: `FunctionPointerSensor` (init_lambda.cpp) is always valid while the channel is configured, and `lambdaCurrentlyGood` (lambda_monitor.cpp) is the lambda-PROTECTION monitor (disabled in the tune), not sensor readiness - so closed loop can chase a cold sensor on the rail. Needs a voltage threshold (~<1 V) and/or heater before STFT trusts the reading.
- **The O2 heater IS configured/enabled in the tune: `o2heaterPin = "Oxygen sensor 1 heater"` (L9779_OUT_5)** - the old report.md note "heater left off as requested" is outdated. Firmware chain verified (2026-08-22): `Engine::periodicSlowCallback` (engine.cpp) sets `heaterControlEnabled = forceO2Heating || rpmCalculator.isRunning()` and drives `enginePins.o2heater` (initPin in efi_gpio.cpp, unconditional). So the heater is ON only while the ENGINE IS RUNNING (`forceO2Heating` is "no" in the tune) - on the bench without a running engine it stays OFF by design (set `forceO2Heating=yes` for bench testing). On m74_9 L9779_OUT_5 is a direct-driven output: its CONTR enable bit is latched permanently at boot (o_oe_mask in l9779.cpp chip_init_data), the actual switching is the parallel input IN5 = direct_gpio[8] = PG5 (palSetPort on ON). OUT5..7 are NOT in the watchdog-forced-off set (only OUT1..4 + IGN1..4), so a WD fault does not disable the heater. Nothing in the m74_9 board code touches o2heaterPin (the commented meta entry in OUTPUTS[] is cosmetic only). Verify at runtime via the `isO2HeaterOn` live-data channel.
- **CONNECTOR FACT (2026-09-08, user-buzzed): AC4 -> L9779 OUT5 = lambda 1 heater, AK4 -> OUT7 = lambda 2 heater, AE4 -> OUT6 = EVAP.** The original m74_9.yaml had AC4=OUT_6 (heater) and AE4=OUT_5 (EVAP) - WRONG. Fixed in the yaml: AC4 -> OUT5, AE4 -> OUT6 (AK4 -> OUT7 was right all along). The parallel-input MCU pins are also now buzzed and differ from the old code: IN5 = PG7, IN6 = PG5, IN7 = PG6 (the old direct_gpio was a cyclic rotation PG5/PG6/PG7); direct_gpio in board_configuration.cpp l9779_cfg is now [8]=PG7 [9]=PG5 [10]=PG6. Consequence of the old mapping: the heater never heated (it toggled PG5 = IN6 = EVAP - the canister-purge solenoid was driven ON whenever the engine ran: fuel vapors into the intake = rich/unstable idle). The tune's o2heaterPin is name-based ("Oxygen sensor 1 heater" -> OUT5 after the yaml fix); lambda 2 heater (OUT7) is NOT driven by the heater logic - only heater 1 has an o2heaterPin.
- **m74_9 has NO "Narrow Band" preset - the only option is afr_type Custom.** The current msq curve is Custom with afr_v1/afr_value1 = 0.1 V/15.0 AFR, afr_v2/afr_value2 = 0.9 V/14.0 AFR. (The shared tunerstudio.template.ini does list a "Narrow Band" settingOption with those same values, but it is not available/used for this board - user confirmed.) With the divider fixed to 1.0 this curve tops out at 14.0 AFR at full rich, so "very rich" will display ~14.0 and a closed-loop target of 13.2 is unreachable (STFT keeps enriching to its authority) - the curve needs re-anchoring (e.g. 0.9V->12.5) as a separate tuning decision.
- adcdebug evidence that PF3 is the lambda (efi_log_2026-08-21_21_20_17): PF3 is the ONLY pin that leaves its rail and tracks exhaust heat (3.231 -> 1.479 -> 0.623 -> 0.79-0.95 -> 1.19-1.34 V as the engine ran and re-caught with C9002). PF4 switched once 2.96->2.09 V and stayed; PF5/6/7/9/10, PC5 flat; PC0/1/3 (pedal/TPS) move only with the throttle.

## Console self-burn loop ("nobody pressed Burn" mystery) - root cause (2026-08-24)

## m74_9 CLT/IAT: bias rail is battery-TRACKING VTRK (VBATT/2.5), NOT regulated 5V (analysis 2026-08-29, corrected)

Chain (all verified from code + logs): NTC -> 2:1 divider (REAL, on the board) -> ADC3 slow (EFI_ADC_32=IAT/EFI_ADC_39=CLT; VDDA = L9779 V3V3, measured stable at 3.37V via internalVref channel across sessions) -> x 2.0 (global analogInputDividerCoefficient - CORRECT for the physical 2:1 divider, do NOT change to 1.0) -> ResistanceFunc (supply HARDCODED 5.0V in init_thermistors.cpp) -> Steinhart-Hart.

The thermistor pull-up rail is the L9779 VTRK tracking supply =
VBATT/2.5 (battery-proportional BY DESIGN; "5V" only at a 12.5V
battery), while the firmware assumes fixed 5.0. Model fits ALL
observations: at VBATT 14.4 (VTRK 5.76): +5C real reads -33C (the
user's -30), 90C reads 86.4, 100C reads 94.7 - the hot zone "a few
degrees off" exactly as the user reported; at VBATT 12.5 everything
reads exact. "Values wander with voltage" is the same mechanism: the
bias is f(VBATT). The cold-end error explodes because the junction
voltage approaches the rail where R = 1500/(5/V-1) is steepest. The
08-25 bench fit proves the chain exact: rawclt 0.702V -> 245 ohm ->
89.5C. P0118/P0113 are CORRECT open-circuit detection (open input = rail
through the 2:1 divider = >4.9V scaled).

Fix plan: (1) firmware - use the real bias = measured VBATT x 0.4
(VTRK = VBATT/2.5, confirm in the L9779 datasheet, board constant);
VBATT already measured on PA6 (8.02 divider). (2) optional VREFINT
rescale - cosmetic, VDDA is stable. (3) hardware - move the pull-ups to
VDDA: fully ratiometric, battery-independent, full cold range.

UPDATE 2026-09-18: the firmware tracking fix (1) was IMPLEMENTED and then
REMOVED. It made CLT/IAT JUMP with battery voltage instead of holding steady:
the resistance math read the live BatteryVoltage sensor (20 Hz low-pass) as
the bias supply, while the thermistor raw voltage is 2 Hz low-passed - so on
any battery transient the supply stepped fast and the raw lagged, producing a
spurious temperature spike. Reverted to the fixed 5.0 V supply. The static
bias error at a non-12.5 V battery is back; the durable fix is option (3),
move the pull-ups to VDDA (regulated, ratiometric).

STOCK ground truth (2026-12-06, see docs/m749_clt_iat_stock_analysis.md): the stock ECU
stores CLT/IAT as 17-point VOLTAGE->temperature lookup curves (CLT id 0x12A, IAT id 0x106),
NOT resistance->temperature, with NO stored R_pullup/V_supply. ADC = 10-bit @ 3.3V (ADC3,
CLT=PC3/ch13, IAT=PC4/ch14, 480-cycle sample), and a firmware divider scalar 0x910 = 6221
(=1.5188, i.e. ~0.66:1 board divider - NOT the clone's 2:1 + x2.0). Equivalent NTC:
R/R_pullup = X/(1023-X), beta ~3966K (CLT) / ~3378K (IAT), R25 ~1.20x / 0.86x R_pullup;
table clamps at -41.5C (~3.23V). Open/short thresholds live in FUN_080aa0b4 (lower 0x20004730,
upper 0x20004758, status 0x2000471C), open = ADC at full scale.

## m74_9 / CAN dump tool for the stock ECU (can_dump.sh, 2026-08-29)

`java_console/bin/can_dump.sh` -> `:mcp_can:fatJar` -> `com.rusefi.candump.CanDump`:
PCAN-USB .trc recorder for macOS capture sessions with the STOCK ECU.
- Listen-only by default (no ACK on the bus - the capture does not
disturb the ECU). `--active` for normal mode, `--channel N`,
`--bitrate 500k|250k|1m` (vehicle bus = 500k), `-o file.trc`,
`--duration <s>`; Ctrl+C flushes and closes.
- Writes PCAN-View .trc v1.1: standard IDs 4 hex digits, extended IDs
8 hex digits right-aligned in a 13-char field; time offset with 3
decimals (ms) from the driver's 1 us timestamps (nanoTime fallback).
- $STARTTIME serial = LOCAL wall-clock as UTC / 86400000 + 25569
(PCAN-View does the same - verified against orig_1.trc: 2026-08-12
18:21:08.298 MSK -> 46246.7647).
- Status transitions (BUSOFF/BUSHEAVY/BUSLIGHT/QOVERRUN) recorded inline
via PCAN_ALLOW_STATUS_FRAMES (SetValue may fail on old drivers - non-fatal).
- Same PCAN exclusivity rule as the console/flasher: close the rusEFI
console before starting a capture (it holds the adapter).
- Formatting is unit-tested (CanDumpFormatTest); smoke-tested on the
bench: captured live m74_9 dash frames (0x0189/0x0186/0x018A at 10 ms).
- Known limits: error FRAMES are written if the driver delivers them
(USB adapters usually don't); RTR frames carry DLC but no data bytes.

The periodic "MFS: Writing storage ID 1/2 (17544 bytes)" bursts in console logs are the CONSOLE's own TS-protocol burns, triggered by the Tune tab upload loop - NOT TunerStudio, NOT fuel trim (LTFT = separate ID 3, 2048 bytes).

Chain (all verified in code + logs):
- Any Tune-tab edit event -> TuningToolbarWidget.onEdit -> 100 ms upload timer -> BinaryProtocol.uploadChangesWithoutBurn(sessionImage) -> diffs sessionImage vs the console's cached ECU image (getControllerConfiguration) -> chunk-writes only differing regions ("Need to patch: Pair{first=..., second=...}" log) -> isBurnPending=true.
- uploadChangesWithoutBurn does NOT update the cached ECU image (comment in BinaryProtocol.java L321-324). Once cache and session image diverge, EVERY subsequent edit event re-diffs and re-writes the SAME regions forever (observed: identical patch twice 26 ms apart, 110250.792/.808 in efi_log_2026-08-24_10_52_50_618).
- A burn follows (bp.burn(), "Need to burn"/"BURN OK"). On the ECU, page-0 burns are deferred: "TS -> Burn, waiting for CRC" -> console NEVER sends the CRC-check command (BurnCommand.execute only checks the BURN_OK response) -> 2 s later "TS burn CRC timeout" -> "Finishing pending TS burn" -> requestBurn() -> setNeedToWriteConfiguration() -> writeToFlashNowImpl() (flash_main.cpp) writes BOTH copies UNCONDITIONALLY - no compare against existing flash, no CRC skip. AT32/MFS: 168 ms per copy, ~2.3 s on GC, no read-while-erase -> full CPU stall (this is the stall class that sits next to several WDA kills).
- The diff never converges because the debug ECU resets every ~5 s (cache only refreshes on full reconnect, ~every 1-3 min) while the tune is actively evolving - the patched fields (idleRpmPid_iFactor, fan2ExtraIdle, coastingFuelCut*, noFuelTrimAfterDfcoTime, dfco*, etb_*, cltIdleCorrTable) are EXACTLY the fields the msq commits around the sessions were changing (8837fa256e5 "upd msq" etc.), and the pushed values are the intermediate values of that tuning.

Fixes:
- CONSOLE (IMPLEMENTED 2026-08-24): the Tune tab no longer uploads live - the 100 ms edit-upload
  timer is gone, and the Burn button is the ONLY configuration writer:
  TuningToolbarWidget.onEdit only does undo bookkeeping; burnToEcuAndThen calls
  BinaryProtocol.uploadChanges(image) (diff + patch changed regions + burn + advance cache),
  so with no differences it is a complete no-op. uploadChangesWithoutBurn now advances the
  cached image to the uploaded snapshot (setConfigurationImage after the chunk loop) so no
  caller can re-diff the same regions forever. Remaining user-gated writes outside the Burn
  button: the offline-reconcile dialog on connect (TuningPane.reconcileOfflineEditsOnConnect,
  explicit dialog choice), KnockPane start/stop toggle, wizard panels.
- FIRMWARE (still pending, strongest against ECU-side stalls): writeToFlashNowImpl() - skip the
  storageWrite calls when the new persistentState matches what is already stored (compare crc
  read back, or RAM lastWrittenCrc). Kills the 168 ms/2.3 s stall for no-op burns.
- CONSOLE diagnostic: log field NAMES in "Need to patch" (currently raw byte offsets) - the offset->ini mapping is what took hours.
- "TS burn CRC timeout" is NORMAL console behavior (the console never sends the CRC check; the 2 s timeout path is how console burns complete) - not a bug by itself.

## L9779 WDA timing: window center measured 115 ms, single window per cycle (2026-08-24)

- The VDA watchdog is tied to the CHIP's internal monitoring cycle (~112 ms: ~99 ms response phase + ~12.6 ms answer window), NOT to engine cycles and NOT to MCU time. The answer (4 bytes keyed by the 4-bit question) must land INSIDE the ~12.6 ms window; the cycle restarts at the accepted RESP_BYTE0. An answer outside the window (early OR late) is reported via the REQUHI flags and INCREMENTS the EC - so answering more often is impossible and harmful: extra answers land outside the single window and each one is a miss (EC++, kill pulse). 2x/5x feeding = 2x/5x kills + extra SPI traffic. The only lever is phase precision.
- Measured on m74_9 (16:21:41 log): the window center is ~115 ms after the previous accepted answer (the old 105 ms start value sat BEFORE the window). With the feed at 115 ms the loop locks with ZERO misses over 206 answers; the feed's dispatch jitter is <=150 us against the 12.6 ms window. The 5 ms adaptation step (half the window) recenters in 1-2 cycles from any drift. Starting at 115 ms removes the boot-convergence misses that fired the kills=2 pulses.
- Residual miss source: the chip's internal oscillator drifting (temperature / supply sag) shifts the window relative to the feed; the +-5 ms step catches it with at most one single miss. If misses reappear, read the instrumented warning line (delay=/defer=/kills=) - delay walking = chip clock drift (points at the L9779-side supply again), defer growing = thread/executor SPI contention.

## L9779 WDA datasheet facts (DOC059802167 rev 2, section 6.15) - drives the drift-proof feed

- **The WDA timing runs on the chip's internal oscillator CLK1, accuracy +-5%** - it drifts with supply and temperature (the user's power hypothesis, confirmed by the datasheet). The response time = (1+101*RESPTIME) * 1/f_clk, f_clk = 64 kHz default (CONFIG6 bit1 High; 39 kHz if Low); the fixed answer window = 8*101/64kHz = 12.6 ms. Default RESPTIME=0x3f -> response time 99.4 ms, cycle ~112 ms. +-5% of ~100 ms = +-5 ms = half the window - a fixed feed period can miss when CLK1 drifts (measured window center 115 ms one boot, >120 ms the next).
- **Only the END of the LAST answer byte (RESP_BYTE0) must fall inside the window** - "Except the last answer byte, the previous answer bytes may also be written earlier than the beginning of the time window". The bytes must be written in order BYTE3, BYTE2, BYTE1, BYTE0 (RESP_CNT counter tracks progress: '11'=waiting BYTE3 ... '00'=waiting BYTE0). The cycle restarts at the RESP_BYTE0 write end (or auto-restarts at window end if unanswered - then EC++ via NO_RESP).
- **EC semantics**: 3-bit counter, initial 6 after reset/startup/overflow; correct in-window response decrements by one, wrong value / wrong timing increments by one. EC > 4 -> WDA_INT='1' and the power stages are forced off. EC > 7 = overflow. Question (REQU[3:0]) repeats until answered correctly in value AND time, so a wrong-timing answer keeps the same question - the value can be retried.
- REQUHI bits (DIA_REG15): RESP_CNT[7:6], RESP_ERR[5], RESP_Z0[4], CHRT[3], W_RESP[2], NO_RESP[1] (late/none, cleared by READ, timer auto-restarts), RESP_TO_EARLY[0] (cleared at sequencer-run). A too-late response may report as RESP_TO_EARLY of the NEXT cycle (datasheet says so).
- **Writing RESPTIME increments EC by one** and starts a fresh cycle (anchors the window). RESPTIME=0 is poisoned: EC++ per correct answer. So: write RESPTIME once at init (EC 6->7, recovered by ~3 answers), never per-cycle.
- **The drift-proof strategy (implemented 2026-08-24, commit d6b319ce95c)**: RESPTIME=10 -> response time 15.8 ms, cycle 28.4 ms, drift +-0.8 ms (8x margin vs the 12.6 ms window). ONE executor event per cycle: pipelined REQUHI/REQULO reads + period adaptation + the whole 4-byte response (RESP_BYTE3..0) as a single atomic burst positioned so RESP_BYTE0's END lands at the window center (period = wd_delay_ms in [17, 27] ms, 5 ms adaptation steps). The burst must never be split across executor events - see the RESP_CNT desync note in the WDA-executor section.
- The EC=7 state after a first-answer miss at EC=6 (16:31 log) latched the outputs off despite 77 accepted answers - unexplained by the decrement rule; healed via need_init (SW_RST + re-init) after ~10 consecutive EC=7 feeds.

## Trigger edge polarity: capture it in the fast EXTI IRQ, never in the handoff (m74_9, fixed 2026-08-25)

`digital_input_exti.cpp` two-stage capture: the fast IRQ (priority 0) latches `{timestamp, channel, level}` into the 32-deep queue and STIRs the handoff (priority 4), which runs the whole decode chain. The edge DIRECTION must be captured in the fast IRQ (`palReadLine` there, ~2-3 us after the edge): reading it in the handoff was the root cause of the high-rpm trigger corruption - the handoff runs up to ~1 ms late (decode + scheduling in the same ISR), longer than the 113 us edge interval at 4557 rpm, so the read returned the level of a LATER edge -> phantom eaten/extra decode teeth, C9002 "too many teeth" sync misses (that message = `!isValidIndex`, a MISSED sync point, not extra teeth), C9007 +11.9 deg / C9008 -11.3 deg pairs, and same-edge runs in rawtrg (misreported polarity with correct timestamps - deltas stay clean). The L9779 output filter clamps min edge spacing to ~4 us, so the fast-IRQ read is inside the quiet zone (20x margin at 7000 rpm). `ExtiCallback` is now `void(*)(void*, efitick_t, bool level)` - all `efiExtiEnablePin` users take the level param; do not add a new pin-read in any callback. `orderingErrorCounter` is disabled for RiseOnly wheels, so polarity corruption never shows as ordering errors. The timer ICU (hardware direction latch) exists in the at32 mcuconf (STM32_ICU_USE_TIM12/13/14) but is unexercised on AT32 and PF8's timer AF is unverified - the stock ME17 latches direction in hardware, which is why the same L9779 works to 7000 rpm there.

## Trigger edge polarity: option A vs option B (decision record, 2026-08-25)

Problem: the m74_9 high-rpm sync losses were caused by reconstructing the edge
direction from a late pin read. Two candidate fixes, both recorded here:

- OPTION A (IMPLEMENTED): capture the pin level in the fast EXTI IRQ together
  with the timestamp, carry it through the queue, callbacks receive it. ~15
  small edits, no fork changes. Correct because the L9779 filter guarantees
  >=4 us between output edges and the fast IRQ reads within ~2-3 us (20x
  margin at 7000 rpm). Residual weakness: level and timestamp are ~2-3 us
  apart (not atomic); only matters for edges closer than ~3 us = pure noise.
- OPTION B (NOT DONE, follow-up): timer input capture (ICU) - the hardware
  latches direction + timestamp atomically, exactly what the stock ME17 does.
  Blockers: (1) PF8's timer AF on AT32F435 must be confirmed from the Artery
  datasheet (F429-style TIM13_CH1/AF9 is likely but unverified - the repo has
  no AF table); (2) STM32_ICU_USE_TIM12/13/14 exist in the at32 mcuconf and
  the TIMv1 icu_lld compiles, but the ICU driver has never been exercised on
  the AT32 port; (3) TMR13 shares its interrupt vector with TMR8_UP (F4
  layout) - dispatch plumbing unverified. If the AF exists, B is the
  production-grade upgrade (also removes the 2-3 us timestamp jitter from the
  IRQ latency).

On-car validation of A: rawtrg at 4000+ rpm must show clean alternating F/R
(no same-edge runs) and the high-rpm C9002 events must disappear.

### Option B re-analysis (2026-08-29): ICU = TMR13_CH1 only, VectorF0 is PWM-occupied, latency gain ~2-3 us

Code-verified facts that sharpen the option-B record above:
- **PF8 has ONLY TMR13_CH1** (getIcuParams in stm32_icu.cpp: F8 -> ICUD13/CH1, GPIO_AF_TIM13=9). TMR13 is a ONE-channel timer -> the stock ME17's atomic direction latch (PWM-input mode, IC1+IC2) is IMPOSSIBLE on this pin. Direction must still be read from the pin in the IRQ (race with the L9779 ~4 us min spacing unchanged); the gain is the HARDWARE-latched timestamp (CCR1 at the edge, jitter 0, 250 ns quantization at PSC=71) plus the CC1OF overcapture flag (coalesced EXTI edges are invisible today).
- **VectorF0 (TMR8_UP/TMR13) is ALREADY defined by the PWM driver**: STM32_PWM_USE_TIM8=TRUE without STM32_TIM8_SUPPRESS_ISR makes hal_pwm_lld.c emit OSAL_IRQ_HANDLER(STM32_TIM8_UP_HANDLER)=VectorF0. Enabling STM32_ICU_USE_TIM13 double-defines it. Fix: STM32_TIM8_SUPPRESS_ISR TRUE (safe - no m74_9 output uses TIM8; its pins are C6/C7/C8/C9) + STM32_TIM13_SUPPRESS_ISR TRUE + one combined VectorF0 handler calling icu_lld_serve_interrupt(&ICUD13).
- TMR13 clock = TIMCLK1 = PCLK1 x 2 = 288 MHz (PPRE1=DIV2) -> PSC=71 = exactly the NT domain (4 MHz, 250 ns, 32-bit wrap 1073 s); boot-time offset calibration (TIM5.CNT - TIM13.CNT, drift 0 - one PLL) makes captures directly NT-domain. Do NOT run raw 288 MHz (14.9 s wrap needs overflow accounting).
- Both-edge capture on the 1-channel TMR13 needs CC1P=0/CC1NP=1 written after icuStart (outside the ChibiOS ICU API - single-edge modes only).
- Absolute latency gain is small: the current EXTI timestamp error is ~1.5-3 us (IRQ entry + EXTI PR RMW + pin read + TIM5 read) = ~0.1 deg at 7000 rpm and fractions of a percent in the [1.6, 3.75] gap ratio - the C9002 storms were polarity (full tooth), already fixed by option A. ICU is hardening + diagnostics, not a live bug fix.
- **The de-risking test (do this first)**: run EXTI and TMR13 AF capture on PF8 SIMULTANEOUSLY (AF input and EXTI coexist on one pin - EXTI watches the level regardless of GPIO mode), tag rawtrg entries by source, compare. One bench session proves the AF9 candidate AND measures the real timestamp error before any cutover. Keep the hardware ICxF input filter OFF by default (it would blind rawtrg noise diagnostics); software debounce and the pri-3-executor/pri-4-handoff invariants stay untouched.

## TMR2 delay spikes + CAN stall correlation (user take 2026-10-03, OPEN)

DURABLE RULE (user, 2026-10-03, SECOND refutation of the same class - the 2026-09-25 printGaps refutation was the first): if warnings were printed, they would be IN THE CONSOLE LOG. The user checks the log. Any hypothesis that a formatted print from ISR context explains a measured delay class is REFUTED BY LOG ABSENCE - the delay growth happens in windows with ZERO console output. Numbers from the 2026-10-03 16:10-16:17 session (~850 rpm, 8 lockstats windows): exactly ONE error/warning the whole session (C9009 16:12:07, counter-fall=4 = the benign rpm-flap prevSparkName desync), while the angclk xsec >=10us counts are HUNDREDS per window (w3: dwell 327 + spark 475 + open 362 + close 435 = 1599 entries) and the triggerIsr 100-250us bucket holds thousands of teeth - prints cannot mathematically be the driver of the 60-80 us class. Never lead with print-based explanations again; verify against the log first.

User directive/hypothesis from the 2026-10-03 16:10-16:17 car session (~850 rpm, 8 lockstats windows; docs/lockstats_analysis_2026-10-03.md + docs/tmr2_can_stall_user_take_2026-10-03.md + FULL top-down code analysis in docs/tmr2_latency_analysis_2026-10-03.md): TMR2 delays have a 5-10 us baseline that can hold for a while, then events/code errors/interrupts/timer glitches throw TMR2 to 60-80 us. Measured facts from that session: angclk maxLateUs 24-95 us, per-type xsec maxUs 81-95, and the xsec split shows ser >> handoff (w3: spark ser=179 vs handoff=14) - the 60-80 us TMR2 entries are same-prio serialization on the shared vector (previous handler still executing its action bodies), NOT the trigger decode. The single ~1.2 ms stall (w1, 4986 ticks = 1247 us) lives in trgPostDecode; TMR2 only inherits it. User-observed CAN impact: the console link to the ECU is briefly interrupted at such spikes, and the dash stream stalled once (check light, gauges dead - 0x0189 heartbeat timeout, CAN at prio 12). Causal chain NOT proven - no TER/TEC captured at the stall instants. Next data points: lockstats + CAN error counters immediately after a stall; per-type TMR2 action-body duration counters to name the ser= tail; timestamp cross-check of the check-light event.

CODE-VERIFIED FACTS for the print-free 60-80 us ser= class (2026-10-03 static analysis): (1) the four action bodies contain NO heavy print-free paths - dwell = getTimeNowNt + 4x startDwellByTurningSparkPinHigh (Rpm lookup + GPIO) + overdwell executor insert + angleClockCancelSpark + scheduler.cancel + armSparkFromNow; spark = fireSparkBySettingPinLow + cancel + recordSparkFire ring push + getDwell + prepareCylinderIgnitionSchedule (float math only); open = output->open + armInjectionCloseFromNow or TIM5 fallback; close = output->close + InjectionEvent::update (one division). Body sums are ~5-15 us each; a 4-channel co-due entry = ~30-50 us; (2) the xsec classification is three-way: handoff= (triggerReentrant>0 at entry), ser= (dueCcr <= s_lastHandlerEndTick), and the UNCLASSIFIED remainder - and the data shows the unclassified is the MAJORITY (w3: dwell 327 entries = 6 handoff + 52 ser + 269 unclassified; spark 475 = 14 + 179 + 282; open 362 = 5 + 39 + 318; close 435 = 13 + 142 + 280). By the NVIC ladder (exti=0, T2=3, handoff=4, executor=5, WDA=6, all nvic-verified on car) the only things that can delay a prio-3 fire are: prio-0 EXTI (~2-3 us), BASEPRI/PRIMASK windows from any context, and same-prio serialization - and ARMv7-M PORT_IRQ_PROLOGUE is EMPTY (ChibiOS os/common/ports/ARMv7-M/chcore.h:662), so the unlocked handoff at prio 4 does NOT block fires, it is preempted. The unclassified >=10us class therefore requires a >=10us BASEPRI/PRIMASK window outside the handoff (a thread-context CS or a long lock) - the in-code inventory of such windows is THIN (executor popDue CS spin up to US2NT(8), single_timer_executor.cpp:79; the rest are sub-us), so the exact masker is NOT pinned by static reading. IMPLEMENTED (2026-10-03): capture-at-entry instrumentation in angle_clock dispatch(): every fire with late>=10us pushes an AngleClockLateCapture {ch, immediate-origin flag, PRIMASK, BASEPRI, triggerReentrant, lateTicks, dueCcr-vs-stamp delta, NVIC->IABR[0]} into an 8-entry ring (angleClockLateCaptureGet(i), i=0 newest), and every fire measures its action-body wall time (angleClockBodyMaxTicks/Late per type, CNT deltas around act.execute(), includes fast-EXTI preemption). The channel struct gained a bool immediate flag (set by the refresh due-now arm, cleared by writeChannel). lockstats prints 'angclk body maxUs dwell=.. late=.. | spark=.. | open=.. | close=..' and 'angclk late>=10us captures=N' + N ring lines 'ch=.. late=..us imm=.. prim=.. base=0x.. reent=.. dccr-stamp=.. iabr=0x..' (iabr bit 31 = I2C1_EV handoff active below the fire; bit 28 = TMR2 itself; reent=-N = handoff running). Reading guide for the first capture: imm=1 + large late = even the due-now fire was blocked -> a real >=10us mask; imm=0 + reent=0 + dccr-stamp<=0 (ser) = previous-body serialization (compare body maxUs); imm=0 + reent=0 + dccr-stamp>0 + base=0 + prim=0 = masked by something the ring cannot see (thread CS) -> correlate with iabr and the executor/scheduler counters. Reset with lockstats (angleClockResetStats). Build: compile_m74_9.sh OK; AngleClock unit tests 4/4; the 15 failing unit tests are the documented pre-existing injection/trigger scheduling class, untouched.

**FIRST CAPTURE DATA (evening session 2026-10-03 19:02-19:10, five windows ~830-2500 rpm, see docs/report.md 2026-10-03 evening entry) - the xsec class DECODED:** all displayed captures are identical in shape: imm=0 prim=0 base=0x00 reent=0, dccr-stamp POSITIVE, iabr=0x10000000 (TMR2 only) - except a handful with bit19/bit21 (CAN1 TX/RX1) where TMR2 PREEMPTED a running CAN ISR. Consequences (durable): (1) CAN does NOT block TMR2 - prio 3 beats 12, the co-occurrence is benign preemption in the OPPOSITE direction of the afternoon CAN-stall hypothesis; (2) the handoff does not block (reent=0 everywhere); (3) the majority 'unclassified' class is SAME-ENTRY co-due serialization: late is measured per channel in dispatch() pass 2 JUST BEFORE its action executes, so a spark/open/close that co-fires with dwell in the SAME entry inherits dwell's body time - and the ser= stamp (dueCcr <= s_lastHandlerEndTick) only catches CCR-matched-during-PREVIOUS-entry, so same-entry co-due lands in 'unclassified' by construction. Evidence: xsec spark maxUs (85-91) ~= dwell body max (81) + ~10, close maxUs (56-106) ~= dwell body max + entry, spark n > dwell n (a co-due pair counts spark but not dwell - the pair's dwell late stays <10 us); (4) for dwell itself (first channel, nothing to inherit) the 10-21 us captures are a genuine ~8-18 us ENTRY block whose mask closed before entry - the capture reads only IABR[0], so holders in IABR[1] (TIM5=50/TMR7=55/SPI1=35/USART=39) and IABR[2] (USB=67/SDIO=49) are INVISIBLE; the executor popDue CS spin (<=8 us) and the WDA I-class SPI locks fit the ~10 us dwell captures; (5) the rare 56-106 us maxima: maxLateUs == the xsec maxUs EXACTLY in all five windows (90/93/61/106/56) - no separate hidden class; the maxima belong to dwell in W1/W2 (90/93 us = a genuine ~90 us entry block, once per window) and to close in W3/W4/W5 (co-due tail after dwell's up-to-81 us body); (6) NEW UNEXPLAINED FACT: the action bodies themselves occasionally run ~70-110 us - spark heaviest in EVERY window (85-111, close 80-108, dwell 69-81, open 55-74) and the max-body fires were ON TIME (late=3-5 us), so it is execute() wall time, not entry blocking; bodies are light statically (no print paths), leading candidate = flash-fetch cost (the action callees are NOT TRIGGER_RAM_CODE; flashperf puts flash ~4-5x slower than RAM) + cold-cache paths - per-callee split pending; (7) the close-busy storm returns in the loaded/high-rpm windows (542/244), 1:1 to the TIM5 fuel fallbacks, self-clears. NEXT INSTRUMENTATION (not implemented): a max-late LATCH capture (the ring keeps the last 8, the rare ~90 us event has rolled out by dump time) + read IABR[1]/IABR[2] into the capture - one evening lockstats then names the ~90 us masker.

**SECOND CAPTURE DATA (19:45:12-19:45:22, five windows ~1000-1050 rpm, see docs/report.md 2026-10-03 19:45 entry) - THE RARE CLASS CAPTURED LIVE, ser= PROVEN:** W4 (19:45:19) caught the ~36-75 us events in the ring BEFORE they rolled out, and their dccr-stamp is NEGATIVE (-133..-287 ticks = -33..-72 us): the CCR matched while the PREVIOUS TMR2 entry was still executing its action bodies. That IS the ser= class - same-priority serialization on the single shared vector (equal priorities never preempt), the fire waits for the previous entry's bodies, late = remaining body time. W4 xsec agrees: dwell n=14 ser=11, close n=13 ser=10. The ser= bursts are EVENT bursts (compression windows), not a steady state - the other four windows at the same rpm are the same-entry co-due class (positive stamps). CONSEQUENCE (durable): BOTH late classes (same-entry co-due 10-25 us AND previous-entry ser= 36-75 us) reduce to ONE root - THE ACTION BODIES THEMSELVES RUN ~50-110 US, NOT ~5-15 us as the afternoon static analysis assumed. Body maxima are stable across all 10 windows of both sessions: spark is the heaviest in EVERY window (85-111 us), dwell 62-92, close 76-89, open 55-74. The cost scales with callee-chain length (spark = longest chain; open = ~2 calls yet still ~55-74 us) -> per-call/per-fetch cost, not one heavy callee. Bodies are statically light and print-free (verified) -> leading candidates: (a) flash-fetch penalty (callees NOT TRIGGER_RAM_CODE; this chip's flash runs ~1/5-1/6 of RAM speed, the flashperf saga) and (b) DMA bus contention (SD logging / USB bursts - also explains the variability and the bursty ser= windows). NEXT: per-callee body split (max per getDwell / prepareCylinderIgnitionSchedule / scheduler schedule+cancel / recordSparkFire / output open-close) + a session with SD logging off.

**FLASH-FETCH CHECK PART 1 (2026-10-03 static + experiment, per user directive to verify flash before more logging):** (1) flash config in this build is already optimal - hal_lld.c sets DIVR=/3 (96 MHz, F435 limit 100), CONTR[31] continue-read ON, NZW_BST OFF (hangs the chip); (2) placement: dwell/spark bodies + core helpers already in .fast_text (19.3 KB of 64 KB ram_fast); the OPEN/CLOSE bodies were entirely flash (turnInjectionPinHigh/Low inlined into their flash trampolines + InjectorOutputPin::open/close + InjectionEvent::update chain + NamedOutputPin::setHigh/Low); (3) INSTRUCTION-COUNT REFUTATION of pure flash-fetch: close body ~350 instr at 76-89 us max = ~62-73 cyc/instr - even flashperf-worst flash (~6.5 cyc/instr) gives ~8 us; the RAM bodies run ~30-40 cyc/instr too (spark ~650 instr at 85-111 us) while the handoff's RAM code runs ~2 cyc/instr (trgPreDecode/decode phases) - THE BODIES ARE STALLED ~90% OF THE TIME by something static analysis cannot pin (typical body ~10-25 us from the co-due late distribution, max ~60-111 us ~once per window, entry on-time late=3-5); (4) DMA/preemption REFUTED for these sessions: only the 6 kHz fast-ADC DMA runs (user: no USB/SD/sniffer/console-binary-log), the only ISR above TMR2 is the prio-0 EXTI (~1/ms at 1000 rpm = at most one 2-3 us preemption per body), no flash writes while running, no spin/wait in any body callee (executor schedule/cancel CS-scoped, LogTriggerTooth bails with the sniffer off). EXPERIMENT (built, not bench/car-tested): the complete open/close chains moved to .fast_text via TRIGGER_RAM_CODE (turnInjectionPinHigh/Low, InjectorOutputPin::open/close/setHigh/setLow, NamedOutputPin::setHigh/setLow, OutputPin::setValue both, InjectionEvent::update/updateInjectionAngle; noinline pulls the bodies out of the flash trampolines which shrank to veneers); .fast_text 19.3 -> 20.7 KB; dwell/spark bodies left as the control group. Prediction for the next bench/car lockstats: open/close body maxUs collapse ~55-89 -> ~15-30 us = flash is a major component (then move the shared callees too); unchanged = flash exonerated (then per-callee timing inside the bodies). Bench self-stim suffices (same code paths).

**FLASH-FETCH CHECK PART 2 - CAR DATA 2026-10-04 (12:57-13:23, eight windows) - flash CONFIRMED, residual floor remains:** open body maxUs 55-74 -> 34-57 (down ~20 us), close 76-89 -> 44-56 (down ~30 us), while the dwell/spark control group is unchanged (67-82 / 85-107) - the effect is specific to the moved bodies, flash-fetch is a real major component. Bonus: ser= ~0 in clean windows (the shortened bodies no longer overlap the dwell/close pair), clean angclk maxLateUs 33-41 us - the best of the whole investigation (was 56-106). RESIDUAL FLOOR (durable): fitting all 8 windows gives body ~= 24-30 us FIXED + ~18 cycles/instr; the moved open body is ~250 RAM instr with NO CS and NO executor ops, ~55 flash instr left - yet 34-57 us (~10x its code). The floor is NOT flash, NOT CS/executor, NOT prints (clean windows are log-clean). STORM WINDOWS = LOG-VISIBLE PRINTS: 13:07:01 shows dwell body maxUs=295 + sched dwell cbmaxUs=253 + maxLateUs=784 + close busy=3546 with the C9009 warnings VISIBLE in the same log (13:04:48/13:06:51) - the 295 us body IS the C9009 print path (the durable print rule holds: prints explain only the log-visible windows). The c9009diag lines (off=2-12, early=0, counter-fall==1, ~1350 rpm) are the documented Mode A/B double-schedule, untouched by this experiment. Accounting exact (4324=400+3924, 1013=97+916). NEXT (zero code): bench self-stim with the same build - same bodies, same silicon, no car (no L9779/VRS/electrical, no real EXTIs). Same maxima on the bench -> silicon/code-level floor -> per-callee timing on the bench; clean bench -> car-side (electrical/EXTI).

**TMR2 BODY PATH - FULL FLASH INVENTORY (2026-10-04, analysis; see docs/tmr2_flash_inventory_2026-10-04.md):** per-body objdump call analysis of the post-move ELF. Remaining flash on TAKEN paths: every dwell = Sensor::getOrZero (36 B) + LogTriggerTooth (268 B, bails) + scheduleTimerCallback (272 B) + chSysGetStatusAndLockX/chSysRestoreStatusX (kernel, 1-3 CS per body); every spark = LogTriggerTooth + assertPinAssigned (40 B) + scaled_channel<short,50,1> ctor (32 B) + scheduleTimerCallback; every close = OutputPin::isInitialized (16 B) + RpmCalculator::isCranking+thunk (48 B); every pin write = isBrainPinValid (14 B) + addEngineSnifferOutputPinEvent (60 B, inner bail); every dispatch entry = newlib memset (due[] init); every fire = action_s trampoline (4 B flash veneers). NOT taken: warning/firmwareError. SPECIAL: the kernel CS functions live in the ChibiOS fork (separate git repo) and the bootloader linker (m749_openblt.ld) has NO .fast_text - marking them needs a build gate or a fork commit. Move list of 11 edits recorded in the doc.

**FLASH REMOVAL IMPLEMENTED (2026-10-04, commit):** moved Sensor::getOrZero (out-of-line in sensor.cpp - sensor.h is included by TUs without global.h, the inline body cannot see the macro), Sensor::get, RpmCalculator::isCranking, OutputPin::isInitialized, assertPinAssigned, SingleTimerExecutor::scheduleTimerCallback, LogTriggerTooth, isBrainPinValid, addEngineSnifferOutputPinEvent + the action_s trampoline templates; .fast_text 20.2 -> 22.3 KB; per-body re-analysis shows every taken-path target now RAM (direct calls, no veneers). DROPPED: the scaled_channel float ctor - GCC emits constexpr ctors as aliases and the section attribute does not propagate ('section of alias must match section of its target' for every instantiation; explicit instantiation fails the same) - 32 B stays in flash, one call per spark. HEADER-ORDER GOTCHAS (durable): scheduler.h is included from global.h BEFORE the TRIGGER_RAM_CODE define -> the define block must sit above the single_timer_executor.h include (efifeatures.h available via common_headers.h) with an #ifndef guard; unit_tests/global.h defines the empty macro AFTER test_executor.h (which pulls in scheduler.h) -> must sit above it; NEVER use TRIGGER_RAM_CODE in headers included before global.h (sensor.h, scaled_channel.h) - move the function out-of-line instead. Validation: compile_m74_9.sh OK; unit tests 1169/15 (the 15 pre-existing, nothing new); AngleClock 4/4.

## 2026-10-04 (19:25-19:28) - m74_9: full flash removal CAR-VERIFIED (six clean windows, ~1000-1400 rpm)

Body maxUs: dwell 62-92 -> 44-53, spark 85-111 -> 65-75, open 55-74 ->
33-44, close 76-89 -> 41-47 (across BOTH waves; the callee move cut
 dwell/spark ~20 us each). angclk maxLateUs in clean windows 25-35 us - the
best of the investigation (was 56-106); ser= ~0 everywhere; accounting
exact; bonus: the executor callback trampolines moved to RAM too (the
action_s template section). Residual: ~33-35 us fixed + ~6 cyc/instr +
spark's extra ~15-20 us (scaled_channel ctor + longest chain) - the fixed
floor is NOT flash/CS/prints (the moved open body with no CS and no
executor still runs 33-44 us); per-callee timing inside the bodies is the
next diagnostic.

## Cross-platform and WeAct SLCAN notes (from master merge)

Pixi's Windows m2-bash can report OSTYPE=cygwin while uname -s reports MSYS_NT. Platform checks based on uname must include MSYS as well as CYGWIN and MINGW.

### WeAct SLCAN discovery after binary HELLO

Live WeAct V1.0.0.6_4fa52575 can discard the V query when CR/V/CR follows
binary TS HELLO in a single write, returning only BELL. Separate the CR
and V writes with a bounded separator-response read; this restored live
detection in 8/8 scans versus 0/8 for the combined write.

### WeAct console ISO-TP arbitration retries

WeAct USB2CANFDV1 defaults to one-shot CAN TX. On a live M74.9 bus, a
request or flow-control frame could disappear despite a complete USB write;
the console then received only four TS body bytes and timed out. Configure
`A1` while CAN is closed, before `O`, for a recognized WeAct version. Keep
this vendor command out of generic Lawicel setup. A fixed 20 ms host delay
improved but did not eliminate failures. Do not replay whole tune-write or
burn requests to compensate: controller arbitration retries address the
unsent CAN frame. WeAct can acknowledge setup commands even though CANable
2 omits them; both support the existing V-response setup barrier.
