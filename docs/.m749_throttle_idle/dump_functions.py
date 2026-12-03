import json
import pyghidra

BIN = "/Users/vladimir/Downloads/Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"

with pyghidra.open_program(BIN, project_location="/tmp/ghidra_proj", project_name="m749_throttle",
                            analyze=True, language="ARM:LE:32:Cortex") as flat_api:
    program = flat_api.getCurrentProgram()
    fm = program.getFunctionManager()
    decomp = flat_api.getDecompiler()
    space = program.getAddressFactory().getDefaultAddressSpace()

    funcs = sorted(fm.getFunctions(True), key=lambda f: f.getEntryPoint().getOffset())

    out_lines = []
    for f in funcs:
        a = f.getEntryPoint().getOffset()
        flash = a + 0x08000000
        size = int(f.getBody().getNumAddresses())
        name = f.getName()
        # callers
        callers = []
        for r in f.getEntryPoint().getReferencesFrom() if hasattr(f.getEntryPoint(), "getReferencesFrom") else []:
            pass
        # decompile
        try:
            res = decomp.decompileFunction(f, 60, None)
            c = res.getDecompiledFunction().getC() if res and res.decompileCompleted() else ""
        except Exception as e:
            c = "/* decompile error: %s */" % e
        out_lines.append("=" * 100)
        out_lines.append(f"// FUN @ flash 0x{flash:08x}  (offset 0x{a:08x})  size {size}  name {name}")
        out_lines.append("=" * 100)
        out_lines.append(c if c else "/* no decompilation */")
        out_lines.append("")

    with open("/tmp/m749_decompiled.txt", "w") as fp:
        fp.write("\n".join(out_lines))
    print("dumped", len(funcs), "functions -> /tmp/m749_decompiled.txt")
