import json
import pyghidra
import jpype

PROJ = "/tmp/ghidra_proj"
PROJ_NAME = "m749"
PROG_PATH = "/Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"

# literal pool locations that hold timer base addresses (in CODE region)
POOLS = {
    0x08013078: "TIM1",
    0x08005db0: "TIM8", 0x08005e44: "TIM8", 0x08006000: "TIM8", 0x08006268: "TIM8",
    0x08006340: "TIM8", 0x08006438: "TIM8", 0x080064c0: "TIM8",
    0x08011dc0: "TIM12",
}

def main():
    pyghidra.start(install_dir="/opt/homebrew/Cellar/ghidra/12.2/libexec")
    project = pyghidra.open_project(PROJ, PROJ_NAME)
    with pyghidra.program_context(project, PROG_PATH) as program:
        fm = program.getFunctionManager()
        refm = program.getReferenceManager()
        space = program.getAddressFactory().getDefaultAddressSpace()
        listing = program.getListing()

        for pool, tname in POOLS.items():
            refs = refm.getReferencesTo(space.getAddress(pool))
            fns = set()
            for r in refs:
                f = fm.getFunctionContaining(r.getFromAddress())
                if f:
                    fns.add(f.getEntryPoint().getOffset())
            print(f"pool 0x{pool:08X} ({tname}): referenced by functions {[hex(x) for x in sorted(fns)]}")

if __name__ == "__main__":
    main()
