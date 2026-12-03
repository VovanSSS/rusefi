import pyghidra

PROJ = "/tmp/ghidra_proj"
PROJ_NAME = "m749"
PROG_PATH = "/Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"

# curve input RAM locations and which table they drive
inputs = {
    0x20000D1C: "I2 gain (0x13e) + D (0x142)",
    0x20000D20: "I2 clamp (0x13f) + D scale (0x143)",
    0x20000D24: "I input (0x139) + FF scale (0x13c)",
    0x20000D28: "FF2 (0x13d)",
    0x20000D2C: "P gain (0x141)",
    0x20000D30: "FF1 (0x13b)",
    0x20000F70: "output gain (0x145)",
}

def main():
    pyghidra.start(install_dir="/opt/homebrew/Cellar/ghidra/12.2/libexec")
    project = pyghidra.open_project(PROJ, PROJ_NAME)
    with pyghidra.program_context(project, PROG_PATH) as program:
        fm = program.getFunctionManager()
        refm = program.getReferenceManager()
        space = program.getAddressFactory().getDefaultAddressSpace()
        for addr, meaning in inputs.items():
            refs = refm.getReferencesTo(space.getAddress(addr))
            fns = set()
            for r in refs:
                f = fm.getFunctionContaining(r.getFromAddress())
                if f:
                    fns.add(f.getEntryPoint().getOffset())
            print(f"0x{addr:08X} ({meaning}): {[hex(x) for x in sorted(fns)]}")

if __name__ == "__main__":
    main()
