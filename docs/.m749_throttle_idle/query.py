import json
import pyghidra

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

with pyghidra.open_project("/tmp/ghidra_proj", "m749", "Read_FULLFLASH_I865LB52_w2404b1____(240626_103727).bin") as flat_api:
    program = flat_api.getCurrentProgram()
    fm = program.getFunctionManager()
    refm = program.getReferenceManager()
    space = program.getAddressFactory().getDefaultAddressSpace()

    funcs = []
    for f in fm.getFunctions(True):
        funcs.append((f.getEntryPoint().getOffset(), int(f.getBody().getNumAddresses()), f.getName()))
    funcs.sort()

    func_periph = {}
    for pa, name in PERIPH.items():
        refs = refm.getReferencesTo(space.getAddress(pa))
        for r in refs:
            from_addr = r.getFromAddress().getOffset()
            f = fm.getFunctionContaining(space.getAddress(from_addr))
            if f is not None:
                fe = f.getEntryPoint().getOffset()
                func_periph.setdefault(fe, set()).add(name)

    out = {
        "num_functions": len(funcs),
        "functions": [{"addr": a, "size": s, "name": n} for a, s, n in funcs],
        "func_periph": {hex(k): sorted(v) for k, v in sorted(func_periph.items())},
    }
    with open("/tmp/m749_query.json", "w") as fp:
        json.dump(out, fp, indent=1)
    print("functions:", len(funcs))
    print("funcs touching peripherals:", len(func_periph))
    # reset vector
    mem = program.getMemory()
    try:
        b = mem.getBytes(space.getAddress(0x08000000), 8)
        import struct
        sp, reset = struct.unpack("<II", bytes(b))
        print("SP=0x%08X reset=0x%08X" % (sp, reset))
    except Exception as e:
        print("vec read err", e)
