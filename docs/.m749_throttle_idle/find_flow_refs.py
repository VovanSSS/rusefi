import pyghidra

PROJ = "/tmp/ghidra_proj"
PROJ_NAME = "m749"
PROG_PATH = "/Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"

# addresses whose referencing functions we want to find
targets = {
    0x0803C004: "group table (id=0 -> inverse descr)",
    0x20000D80: "direct char: position input RAM",
    0x20000D82: "direct char: flow output RAM",
    0x20000DB0: "inverse char: flow input RAM",
    0x20000DB2: "inverse char: position output RAM",
    0x20000D84: "nearby RAM (direct?)",
    0x20000DB4: "nearby RAM (inverse?)",
}

def main():
    pyghidra.start(install_dir="/opt/homebrew/Cellar/ghidra/12.2/libexec")
    project = pyghidra.open_project(PROJ, PROJ_NAME)
    with pyghidra.program_context(project, PROG_PATH) as program:
        fm = program.getFunctionManager()
        refm = program.getReferenceManager()
        space = program.getAddressFactory().getDefaultAddressSpace()
        for addr, meaning in targets.items():
            try:
                refs = refm.getReferencesTo(space.getAddress(addr))
            except Exception as e:
                print(f"0x{addr:08X} ({meaning}): ERR {e}")
                continue
            fns = {}
            for r in refs:
                f = fm.getFunctionContaining(r.getFromAddress())
                if f:
                    fa = f.getEntryPoint().getOffset()
                    fns.setdefault(fa, set()).add(r.getFromAddress().getOffset())
            print(f"0x{addr:08X} ({meaning}):")
            for fa in sorted(fns):
                print(f"    FUN_0x{fa:08X}  (from {', '.join('0x%x'%x for x in sorted(fns[fa]))})")
            if not fns:
                print("    (no function refs)")

if __name__ == "__main__":
    main()
