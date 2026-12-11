import argparse
from pathlib import Path

import pyghidra

ROOT = Path(__file__).resolve().parents[3]
BINARY = ROOT / "Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"
BASE = 0x08000000


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("addresses", nargs="+", type=lambda value: int(value, 0))
    parser.add_argument("--no-analysis", action="store_true")
    args = parser.parse_args()

    pyghidra.start(install_dir="/opt/homebrew/Cellar/ghidra/12.2/libexec")
    from ghidra.app.decompiler import DecompInterface
    from ghidra.program.flatapi import FlatProgramAPI
    from ghidra.util.task import ConsoleTaskMonitor

    loader = pyghidra.program_loader().source(str(BINARY)).language("ARM:LE:32:Cortex")
    results = loader.load()
    program = results.getPrimaryDomainObject()
    transaction = program.startTransaction("Set flash base")
    program.setImageBase(program.getAddressFactory().getDefaultAddressSpace().getAddress(BASE), True)
    program.endTransaction(transaction, True)
    api = FlatProgramAPI(program)
    monitor = ConsoleTaskMonitor()
    transaction = program.startTransaction("Analyze angle functions")
    if not args.no_analysis:
        api.analyzeAll(program)

    space = program.getAddressFactory().getDefaultAddressSpace()
    decompiler = DecompInterface()
    decompiler.openProgram(program)
    for value in args.addresses:
        address = space.getAddress(value)
        function = api.getFunctionContaining(address)
        if function is None:
            api.disassemble(address)
            function = api.createFunction(address, None)
        print("=" * 100)
        print(f"REQUEST 0x{value:08x} FUNCTION {function}")
        if function is None:
            continue
        result = decompiler.decompileFunction(function, 120, monitor)
        if result.decompileCompleted():
            print(result.getDecompiledFunction().getC())
        else:
            print(result.getErrorMessage())
    decompiler.dispose()
    program.endTransaction(transaction, True)
    results.close()


if __name__ == "__main__":
    main()
