import json
import sys
import struct
import pyghidra
import jpype

PROJ = "/tmp/ghidra_proj"
PROJ_NAME = "m749"
PROG_PATH = "/Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin"

PERIPH = {
    0x40000000: "TIM2", 0x40000400: "TIM3", 0x40000800: "TIM4", 0x40000C00: "TIM5",
    0x40001000: "TIM6", 0x40001400: "TIM7", 0x40001800: "TIM12", 0x40001C00: "TIM13", 0x40002000: "TIM14",
    0x40010000: "TIM1", 0x40010400: "TIM8", 0x40011000: "USART1", 0x40011400: "USART6",
    0x40012000: "ADC1", 0x40012100: "ADC2", 0x40012200: "ADC3", 0x40013000: "SPI1",
    0x40013800: "SYSCFG", 0x40013C00: "EXTI", 0x40014000: "TIM9", 0x40014400: "TIM10", 0x40014800: "TIM11",
    0x40020000: "GPIOA", 0x40020400: "GPIOB", 0x40020800: "GPIOC", 0x40020C00: "GPIOD",
    0x40021000: "GPIOE", 0x40021400: "GPIOF", 0x40021800: "GPIOG", 0x40021C00: "GPIOH", 0x40022000: "GPIOI",
    0x40023800: "RCC", 0x40023C00: "FLASH", 0x40026000: "DMA1", 0x40026400: "DMA2",
    0x40006400: "CAN1", 0x40006800: "CAN2", 0x40004400: "USART2", 0x40004800: "USART3", 0x40003800: "SPI2",
    0x40002C00: "WWDG", 0x40003000: "IWDG", 0xE000E100: "NVIC_ISER0",
}


def main():
    pyghidra.start(install_dir="/opt/homebrew/Cellar/ghidra/12.2/libexec")
    project = pyghidra.open_project(PROJ, PROJ_NAME)

    DecompInterface = jpype.JClass("ghidra.app.decompiler.DecompInterface")
    ConsoleTaskMonitor = jpype.JClass("ghidra.util.task.ConsoleTaskMonitor")

    with pyghidra.program_context(project, PROG_PATH) as program:
        fm = program.getFunctionManager()
        refm = program.getReferenceManager()
        space = program.getAddressFactory().getDefaultAddressSpace()
        listing = program.getListing()

        funcs = []
        for f in fm.getFunctions(True):
            funcs.append((f.getEntryPoint().getOffset(), int(f.getBody().getNumAddresses()), f.getName()))
        funcs.sort()

        # peripheral cross-refs
        func_periph = {}
        for pa, name in PERIPH.items():
            refs = refm.getReferencesTo(space.getAddress(pa))
            for r in refs:
                f = fm.getFunctionContaining(r.getFromAddress())
                if f is not None:
                    func_periph.setdefault(f.getEntryPoint().getOffset(), set()).add(name)

        # callers/callees
        callmap = {}
        for a, s, n in funcs:
            f = fm.getFunctionAt(space.getAddress(a))
            callers = set()
            callees = set()
            refs = refm.getReferencesTo(space.getAddress(a))
            for r in refs:
                if r.getReferenceType().isCall():
                    cf = fm.getFunctionContaining(r.getFromAddress())
                    if cf is not None:
                        callers.add(cf.getEntryPoint().getOffset())
            # callees: scan references from function body
            body = f.getBody()
            it = refm.getReferenceIterator(body.getMinAddress())
            for r in it:
                if r.getReferenceType().isCall():
                    t = r.getToAddress().getOffset()
                    callees.add(t)
            callmap[a] = {"callers": sorted(callers), "callees": sorted(callees)}

        # decompile everything
        decomp = DecompInterface()
        decomp.openProgram(program)
        dec_text = []
        for a, s, n in funcs:
            f = fm.getFunctionAt(space.getAddress(a))
            try:
                res = decomp.decompileFunction(f, 90, ConsoleTaskMonitor())
                c = res.getDecompiledFunction().getC() if (res and res.decompileCompleted()) else ""
            except Exception as e:
                c = "/* decompile error: %s */" % e
            dec_text.append("=" * 100)
            dec_text.append("// FUN @ 0x%08X  size %d  name %s  callers=%s" %
                            (a, s, n, ",".join("0x%x" % x for x in callmap[a]["callers"])))
            dec_text.append("=" * 100)
            dec_text.append(c if c else "/* empty */")
            dec_text.append("")

        out = {
            "num_functions": len(funcs),
            "functions": [{"addr": a, "size": s, "name": n} for a, s, n in funcs],
            "func_periph": {hex(k): sorted(v) for k, v in sorted(func_periph.items())},
            "callmap": {hex(k): {"callers": [hex(x) for x in v["callers"]],
                                 "callees": [hex(x) for x in v["callees"]]}
                        for k, v in callmap.items()},
        }
        with open("/tmp/m749_full.json", "w") as fp:
            json.dump(out, fp, indent=1)
        with open("/tmp/m749_decompiled.txt", "w") as fp:
            fp.write("\n".join(dec_text))
        print("functions:", len(funcs))
        print("funcs touching peripherals:", len(func_periph))
        print("decompiled -> /tmp/m749_decompiled.txt")


if __name__ == "__main__":
    main()
