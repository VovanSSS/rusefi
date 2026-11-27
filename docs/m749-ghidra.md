# Ghidra headless workflow for m749 loader analysis

Запуск **без GUI и без локов**. Два способа.

## 1. Импорт + автоанализ бинаря с базовым адресом (analyzeHeadless)

```bash
/opt/homebrew/Cellar/ghidra/12.2/libexec/support/analyzeHeadless \
  /tmp/ghidra_proj myproj \
  -import "/Users/vladimir/Downloads/Read_FULLFLASH_I872GA02_(091026_145329).bin" \
  -processor ARM:LE:32:Cortex \
  -loader BinaryLoader \
  -loader-baseAddr 0x08000000 \
  -overwrite
```

- `-processor ARM:LE:32:Cortex` — Cortex-M4 (Thumb-2).
- `-loader BinaryLoader` — raw bin.
- `-loader-baseAddr 0x08000000` — флеш стартует с 0x08000000 (файловый offset == flash addr - 0x08000000).
- Результат сохраняется в проект `/tmp/ghidra_proj/myproj`.

## 2. PyGhidra-скрипт (headless, без GUI)

```bash
/Users/vladimir/Library/ghidra/ghidra_12.2_PUBLIC/venv/bin/python3 -m pyghidra \
  --install-dir /opt/homebrew/Cellar/ghidra/12.2/libexec \
  /tmp/script.py
```

В скрипте используй `pyghidra.open_program()` / `program_loader()` / `open_project()`.

## НЕ запускать

- `pyghidraRun` без флагов — поднимает **скрытый GUI** (и вешает лок проекта).
- `pyghidraRun --console` — поднимает **видимый GUI**.
- `pyghidraRun --headless` — это просто обёртка над analyzeHeadless, но проще звать analyzeHeadless напрямую.

Перед повторным импортом чистить лок: `rm -rf /tmp/ghidra_proj && mkdir -p /tmp/ghidra_proj`.
