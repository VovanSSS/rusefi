from pathlib import Path

from pyghidra.launcher import HeadlessPyGhidraLauncher

ROOT = Path(__file__).resolve().parents[3]
BINARY = ROOT / "Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"
INSTALL = "/opt/homebrew/Cellar/ghidra/12.2/libexec"

FUNCTIONS = [
    0x08001420, 0x08001468, 0x080014a0, 0x080014d0, 0x080014e6,
    0x0800151c, 0x08001698, 0x080016c0, 0x080016fc, 0x08001938,
    0x08001948, 0x080019a4, 0x080019bc, 0x080019d0, 0x08001a9c,
    0x08001f5c, 0x08001ffc, 0x080028fc, 0x08002cdc, 0x08002e24,
    0x08011e18, 0x08011e40, 0x08011e7c, 0x08011ee8, 0x0801211c,
    0x080122e0, 0x08012360, 0x080124f0, 0x0801258c, 0x080125b4,
    0x080125e8, 0x08012638, 0x08012644, 0x080126a0, 0x080126d0,
]

DATA = [
    0x0804ecd8, 0x0804ef48, 0x0804ef8c, 0x0804ef94, 0x0804ef9c,
    0x0804efb8, 0x0804efbc, 0x0804eff0,
    0x200007ec, 0x200007eb, 0x200007ed, 0x200007ee, 0x200007ef,
    0x20011f58, 0x20011f60, 0x20011f82, 0x20011f84, 0x20011fb8,
    0x20011ffc, 0x20012021, 0x20012022, 0x20012023, 0x2001202a,
]


def load_program():
    HeadlessPyGhidraLauncher(install_dir=INSTALL).start()
    import pyghidra
    from ghidra.app.util.opinion import BinaryLoader
    from ghidra.util.task import ConsoleTaskMonitor

    results = (pyghidra.program_loader()
               .source(str(BINARY))
               .language("ARM:LE:32:Cortex")
               .loaders(BinaryLoader)
               .monitor(ConsoleTaskMonitor())
               .load())
    program = results.getPrimaryDomainObject()
    tx = program.startTransaction("Set raw flash base")
    try:
        program.setImageBase(program.getAddressFactory().getAddress("0x08000000"), True)
    finally:
        program.endTransaction(tx, True)
    return program


def main():
    program = load_program()
    from ghidra.app.decompiler import DecompInterface
    from ghidra.program.flatapi import FlatProgramAPI
    from ghidra.util.task import ConsoleTaskMonitor

    api = FlatProgramAPI(program)
    monitor = ConsoleTaskMonitor()
    space = program.getAddressFactory().getDefaultAddressSpace()

    tx = program.startTransaction("Disassemble IC_EMS and SPI")
    try:
        for value in FUNCTIONS:
            address = space.getAddress(value)
            api.disassemble(address)
            if api.getFunctionAt(address) is None:
                api.createFunction(address, "f_%08x" % value)
    finally:
        program.endTransaction(tx, True)

    decompiler = DecompInterface()
    decompiler.openProgram(program)
    for value in FUNCTIONS:
        address = space.getAddress(value)
        function = api.getFunctionAt(address)
        print("\n" + "=" * 30 + " FUNCTION %08x " % value + "=" * 30)
        if function is None:
            print("NO FUNCTION")
            continue
        print(function.getName(), function.getBody())
        result = decompiler.decompileFunction(function, 120, monitor)
        if result.decompileCompleted():
            print(result.getDecompiledFunction().getC())
        else:
            print("DECOMPILE FAILED:", result.getErrorMessage())
        callers = sorted({ref.getFromAddress().getOffset()
                          for ref in program.getReferenceManager().getReferencesTo(address)})
        print("GHIDRA XREFS:", " ".join("%08x" % caller for caller in callers))

    for value in DATA:
        address = space.getAddress(value)
        refs = sorted({ref.getFromAddress().getOffset()
                       for ref in program.getReferenceManager().getReferencesTo(address)})
        print("DATA XREF %08x:" % value, " ".join("%08x" % ref for ref in refs))


if __name__ == "__main__":
    main()
