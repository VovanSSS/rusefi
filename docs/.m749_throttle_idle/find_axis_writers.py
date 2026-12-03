import pyghidra

PROJ = "/tmp/ghidra_proj"
PROJ_NAME = "m749"
PROG_PATH = "/Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"

# axis descriptors (desc+8) for the PID curves; their +4 holds the input RAM pointer
axis = {
    0x0803FF98: "I2/D (0x13e/0x142) axis",
    0x08040014: "I2/D scale (0x13f/0x143) axis",
    0x08040060: "I/FF-scale (0x139/0x13c) axis",
    0x08040140: "FF2 (0x13d) axis",
    0x0804017C: "P (0x141) axis",
    0x080401D0: "FF1 (0x13b) axis",
    0x08041C80: "out-gain (0x145) axis",
}

def main():
    pyghidra.start(install_dir="/opt/homebrew/Cellar/ghidra/12.2/libexec")
    project = pyghidra.open_project(PROJ, PROJ_NAME)
    with pyghidra.program_context(project, PROG_PATH) as program:
        fm = program.getFunctionManager()
        refm = program.getReferenceManager()
        space = program.getAddressFactory().getDefaultAddressSpace()
        for addr, meaning in axis.items():
            refs = refm.getReferencesTo(space.getAddress(addr))
            fns = set()
            for r in refs:
                f = fm.getFunctionContaining(r.getFromAddress())
                if f:
                    fns.add(f.getEntryPoint().getOffset())
            print(f"0x{addr:08X} ({meaning}): {[hex(x) for x in sorted(fns)]}")

if __name__ == "__main__":
    main()
