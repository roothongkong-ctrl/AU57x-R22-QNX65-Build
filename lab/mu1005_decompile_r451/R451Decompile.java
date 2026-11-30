// Read-only interoperability research; no patch, no execution of vendor code.
// @category MU1005
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.*;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import ghidra.program.model.mem.*;
import java.util.*;
import java.io.*;
import java.util.regex.*;

public class R451Decompile extends GhidraScript {
    private final Map<Function, LinkedHashSet<String>> selected = new LinkedHashMap<>();
    private void add(Function f,String why) {
        if(f!=null && !f.isExternal())
            selected.computeIfAbsent(f,k->new LinkedHashSet<>()).add(why);
    }
    private void references(Address addr,String why,int depth) {
        if(depth<0)return;
        ReferenceIterator refs=currentProgram.getReferenceManager().getReferencesTo(addr);
        while(refs.hasNext()) {
            Reference ref=refs.next();
            Function f=currentProgram.getFunctionManager().getFunctionContaining(ref.getFromAddress());
            if(f!=null)add(f,why);
            else if(depth>0 && currentProgram.getMemory().contains(ref.getFromAddress()))
                references(ref.getFromAddress(),why+" via data",depth-1);
        }
    }
    @Override public void run() throws Exception {
        String[] args=getScriptArgs();
        if(args.length!=2)throw new IllegalArgumentException("output mode");
        boolean donor=args[1].equals("donor");
        Listing listing=currentProgram.getListing();
        FunctionManager fm=currentProgram.getFunctionManager();
        Pattern markers=Pattern.compile("RFCOMM|BlueSDK|BluetoothServices|CarPlayStart|WiFiInfo|MU1102|MU1367|MU1440|fingerprint|btwcp|MFi|iap2",Pattern.CASE_INSENSITIVE);
        try(PrintWriter out=new PrintWriter(new FileWriter(args[0]))) {
            out.println("STATIC INTEROPERABILITY REVIEW ONLY / NO INSTALL");
            out.println("PROGRAM "+currentProgram.getName()+" LANGUAGE "+currentProgram.getLanguageID()+" BASE "+currentProgram.getImageBase());
            for(MemoryBlock block:currentProgram.getMemory().getBlocks())
                if(block.isExecute()||block.getName().contains("init_array"))
                    out.println("BLOCK "+block.getName()+" "+block.getStart()+" "+block.getEnd());
            if(donor) {
                FunctionIterator fi=fm.getFunctions(true);
                while(fi.hasNext()) {
                    Function f=fi.next();
                    if(f.getName().matches(".*(pthread_cond_wait|pthread_cond_timedwait|pthread_setname_np|dlsym).*")) {
                        add(f,"named export/import");
                        references(f.getEntryPoint(),"call to "+f.getName(),0);
                    }
                }
                MemoryBlock init=currentProgram.getMemory().getBlock(".init_array");
                if(init!=null) {
                    for(long off=0;off+4<=init.getSize();off+=4) {
                        Address a=init.getStart().add(off);
                        int word=currentProgram.getMemory().getInt(a);
                        Address p=currentProgram.getAddressFactory().getDefaultAddressSpace().getAddress(Integer.toUnsignedLong(word)&~1L);
                        out.println("INIT_SLOT "+a+" "+p);
                        add(fm.getFunctionAt(p),"init array");
                        add(fm.getFunctionContaining(p),"init array containing");
                        for(Reference ref:currentProgram.getReferenceManager().getReferencesFrom(a))
                            add(fm.getFunctionContaining(ref.getToAddress()),"init relocation");
                    }
                }
                DataIterator di=listing.getDefinedData(true);
                while(di.hasNext()&&!monitor.isCancelled()) {
                    Data d=di.next();Object value=d.getValue();
                    if(value instanceof String) {
                        String s=(String)value;
                        if(s.length()<=180&&markers.matcher(s).find()) {
                            out.println("MARKER "+d.getAddress()+" "+s.replace('\n',' '));
                            references(d.getAddress(),"marker "+s,1);
                        }
                    }
                }
            } else {
                // Exact known MU1005 landmarks from existing stock disassembly,
                // not guessed donor offsets; actual callers/callees are evidence only.
                long[] v={0x11ec98L,0x11eca0L,0x1e4b60L,0x278448L,
                    0x236668L,0x2368c8L,0x236c2cL,0x236c48L,0x12a694L};
                for(long x:v) {
                    Address p=currentProgram.getAddressFactory().getDefaultAddressSpace().getAddress(x);
                    Function f=fm.getFunctionContaining(p);
                    out.println("STOCK_LANDMARK "+p+" "+(f==null?"NO_FUNCTION":f.getEntryPoint()+" "+f.getName()));
                    add(f,"existing landmark "+p);
                    references(p,"landmark reference "+p,0);
                }
            }
            out.println("SELECTED_FUNCTIONS "+selected.size());
            DecompInterface dec=new DecompInterface();
            dec.toggleCCode(true);dec.toggleSyntaxTree(true);
            if(!dec.openProgram(currentProgram))throw new IOException("decompiler open failed");
            int done=0,limit=donor?36:18;
            try {
                for(Map.Entry<Function,LinkedHashSet<String>> ent:selected.entrySet()) {
                    if(done>=limit||monitor.isCancelled())break;
                    Function f=ent.getKey();
                    out.println("\nFUNCTION "+f.getEntryPoint()+" "+f.getName()+" REASONS "+ent.getValue());
                    for(Function called:f.getCalledFunctions(monitor))
                        out.println(" CALL "+called.getEntryPoint()+" "+called.getName());
                    for(Function caller:f.getCallingFunctions(monitor))
                        out.println(" CALLER "+caller.getEntryPoint()+" "+caller.getName());
                    DecompileResults res=dec.decompileFunction(f,20,monitor);
                    if(!res.decompileCompleted()||res.getDecompiledFunction()==null)
                        out.println(" DECOMPILE_UNAVAILABLE "+res.getErrorMessage());
                    else {
                        String[] lines=res.getDecompiledFunction().getC().split("\n");
                        // Keep bounded excerpts, not a reconstructed complete program.
                        for(int i=0;i<Math.min(lines.length,100);i++)out.println(lines[i]);
                        if(lines.length>100)out.println("EXCERPT_TRUNCATED "+lines.length);
                        done++;
                    }
                    out.flush();
                }
            } finally {dec.dispose();}
            out.println("DECOMPILED_FUNCTIONS "+done);
            if(done==0)throw new IOException("no selected function decompiled");
        }
    }
}
