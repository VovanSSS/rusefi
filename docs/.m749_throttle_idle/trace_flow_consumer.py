import pyghidra

PROJ = "/tmp/ghidra_proj"
PROJ_NAME = "m749"
PROG_PATH = "/Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"

# list headers / descriptors / RAM I/O of the flow characteristics
targets = {
    0x08040600: "direct list header (-> 0x08040604)",
    0x08040604: "direct characteristic descriptor",
    0x08046F00: "inverse list region (-> 0x080407C8 @ +0x0C)",
    0x08046F0C: "inverse descriptor list entry",
    0x080407C8: "inverse characteristic descriptor",
    0x0803C004: "group table (id=0 -> inverse)",
    0x20000D80: "direct: RAM position input",
    0x20000D82: "direct: RAM flow output",
    0x20000DB0: "inverse: RAM flow input",
    0x20000DB2: "inverse: RAM position output",
}

def main():
    pyghidra.start(install_dir="/opt/homebrew/Cellar/ghidra/12.2/libexec")
    project = pyghidra.open_project(PROJ, PROJ_NAME)
    with pyghidra.program_context(project, PROG_PATH) as program:
        fm = program.getFunctionManager()
        refm = program.getReferenceManager()
        space = program.getAddressFactory().getDefaultAddressSpace()
        listing = program.getListing()
        for addr, meaning in targets.items():
            refs = refm.getReferencesTo(space.getAddress(addr))
            rows = []
            for r in refs:
                frm = r.getFromAddress().getOffset()
                f = fm.getFunctionContaining(r.getFromAddress())
                fn = ("FUN_%08X" % f.getEntryPoint().getOffset()) if f else "(data)"
                rows.append((frm, fn, r.getReferenceType().toString()))
            rows.sort()
            print(f"\n0x{addr:08X} ({meaning}): {len(rows)} refs")
            for frm, fn, rt in rows[:40]:
                print(f"    from 0x{frm:08X} {fn}  [{rt}]")

if __name__ == "__main__":
    main()
