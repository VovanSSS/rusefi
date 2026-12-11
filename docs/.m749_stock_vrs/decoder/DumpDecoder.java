// Dump the stock trigger decoder and its immediate callees.
//@category M749
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import java.io.FileWriter;
import java.io.PrintWriter;

public class DumpDecoder extends GhidraScript {
    @Override
    public void run() throws Exception {
        String outPath = getScriptArgs().length > 0 ? getScriptArgs()[0] : "decoder_decompile.txt";
        PrintWriter out = new PrintWriter(new FileWriter(outPath));
        DecompInterface decomp = new DecompInterface();
        decomp.openProgram(currentProgram);
        Address entry = toAddr(0x0801c2c4L);
        Function decoder = getFunctionAt(entry);
        if (decoder == null) {
            decoder = createFunction(entry, "stock_decoder");
        }
        out.println("PROGRAM " + currentProgram.getName());
        out.println("DECODER " + decoder);
        dumpFunction(out, decomp, decoder);
        long[] related = {
            0x08019964L, 0x08019974L, 0x08013f54L, 0x08005c00L,
            0x08005cb4L, 0x08005cccL, 0x08005cd8L, 0x08005ce4L,
            0x08005cfcL, 0x08005d08L, 0x08005d14L, 0x08005d20L,
            0x08005dbcL, 0x08005de4L, 0x08005e54L, 0x08005e64L,
            0x0802777cL, 0x08006028L, 0x08005eecL, 0x08088650L,
            0x0809cee4L, 0x08095780L
        };
        for (long address : related) {
            Function f = getFunctionAt(toAddr(address));
            if (f == null) f = createFunction(toAddr(address), "stock_" + Long.toHexString(address));
            if (f != null) dumpFunction(out, decomp, f);
        }
        out.println("\n===== FUNCTIONS IN DECODER RANGE =====");
        FunctionIterator funcs = currentProgram.getFunctionManager().getFunctions(toAddr(0x0801c000L), true);
        while (funcs.hasNext()) {
            Function f = funcs.next();
            if (f.getEntryPoint().getOffset() >= 0x0801d400L) break;
            out.println(f.getEntryPoint() + " " + f.getName() + " " + f.getBody());
        }
        out.println("\n===== XREFS TO DECODER =====");
        ReferenceIterator refs = currentProgram.getReferenceManager().getReferencesTo(entry);
        while (refs.hasNext()) {
            Reference r = refs.next();
            out.println(r + " from function " + getFunctionContaining(r.getFromAddress()));
        }
        out.close();
        decomp.dispose();
    }

    private void dumpFunction(PrintWriter out, DecompInterface decomp, Function f) {
        out.println("\n===== " + f.getName() + " " + f.getEntryPoint() + " =====");
        out.println("BODY " + f.getBody());
        DecompileResults result = decomp.decompileFunction(f, 300, monitor);
        if (result.decompileCompleted()) {
            out.println(result.getDecompiledFunction().getC());
        } else {
            out.println("DECOMPILE FAILED: " + result.getErrorMessage());
        }
    }
}
