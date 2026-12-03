import pyghidra
import jpype

PROJ = "/tmp/ghidra_proj"
PROJ_NAME = "m749"
PROG_PATH = "/Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"

# The ETB PWM duty lives in RAM 0x20011F4C; the pointer to it is at flash 0x08002E58.
# Find every function that references the pointer (0x08002E58) or writes to the RAM struct.
targets = [0x08002E58, 0x08002E5C, 0x20011F4C, 0x20011F4D, 0x20011F4E, 0x20011F4F]

def main():
    pyghidra.start(install_dir="/opt/homebrew/Cellar/ghidra/12.2/libexec")
    project = pyghidra.open_project(PROJ, PROJ_NAME)
    with pyghidra.program_context(project, PROG_PATH) as program:
        fm = program.getFunctionManager()
        refm = program.getReferenceManager()
        space = program.getAddressFactory().getDefaultAddressSpace()
        listing = program.getListing()

        for t in targets:
            refs = refm.getReferencesTo(space.getAddress(t))
            fns = set()
            for r in refs:
                f = fm.getFunctionContaining(r.getFromAddress())
                if f:
                    fns.add(f.getEntryPoint().getOffset())
            print(f"refs to 0x{t:08X}: functions {[hex(x) for x in sorted(fns)]}")

if __name__ == "__main__":
    main()
