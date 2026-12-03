import json
import pyghidra
import jpype

PROJ = "/tmp/ghidra_proj"
PROJ_NAME = "m749"
PROG_PATH = "/Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"
CALIB_LO, CALIB_HI = 0x08040000, 0x08080000

def main():
    pyghidra.start(install_dir="/opt/homebrew/Cellar/ghidra/12.2/libexec")
    project = pyghidra.open_project(PROJ, PROJ_NAME)
    with pyghidra.program_context(project, PROG_PATH) as program:
        fm = program.getFunctionManager()
        refm = program.getReferenceManager()
        space = program.getAddressFactory().getDefaultAddressSpace()
        listing = program.getListing()

        funcs = sorted(fm.getFunctions(True), key=lambda f: f.getEntryPoint().getOffset())
        result = {}
        for f in funcs:
            fa = f.getEntryPoint().getOffset()
            if not (0x08080000 <= fa < 0x080C0000):
                continue
            body = f.getBody()
            mn, mx = body.getMinAddress(), body.getMaxAddress()
            refs = []
            seen = set()
            it = refm.getReferenceIterator(mn)
            for r in it:
                if r.getFromAddress() > mx:
                    break
                if r.getReferenceType().isRead():
                    t = r.getToAddress().getOffset()
                    if CALIB_LO <= t < CALIB_HI and t not in seen:
                        seen.add(t)
                        refs.append(t)
            if refs:
                result[fa] = {"size": int(body.getNumAddresses()), "calib_refs": sorted(refs)}

        with open("/tmp/m749_calib_refs.json", "w") as fp:
            json.dump(result, fp, indent=1)
        print("functions with calibration refs:", len(result))
        for fa in sorted(result):
            print("0x%08X (%5d bytes): %3d refs" % (fa, result[fa]["size"], len(result[fa]["calib_refs"])))

if __name__ == "__main__":
    main()
