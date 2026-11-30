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

public class R453Decompile extends GhidraScript {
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
            long[] targets=donor?
                new long[]{0x23c14L,0x2bcacL,0x25500L,0x2aeacL,0x2f530L,0x2f7e8L,0x2fd6cL,0x31044L,0x31500L,0x322b8L,0x323a0L}:
                new long[]{0x132b6cL,0x132920L,0x279f80L,0x279d44L,0x234428L,0x27a12cL,0x27a450L,0x27a3c4L};
            for(long x:targets){
                Address p=currentProgram.getAddressFactory().getDefaultAddressSpace().getAddress(x);
                Function f=fm.getFunctionAt(p);
                if(f==null){out.println("UNRESOLVED "+p);continue;}
                add(f,"new targeted review");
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
                        // Locate specific semantic regions rather than truncating to declarations.
                        Pattern focus=Pattern.compile("devctl|i2c|certificat|signature|authenticat|pthread_equal|pthread_self|0x1b0|0xbe4|0x194|RegServer|SDP|0xaa0[0-5]|0x4300|0x5702|0x5703",Pattern.CASE_INSENSITIVE);
                        TreeSet<Integer> keep=new TreeSet<>();
                        for(int i=0;i<Math.min(25,lines.length);i++)keep.add(i);
                        for(int i=0;i<lines.length;i++)if(focus.matcher(lines[i]).find())
                            for(int k=Math.max(0,i-8);k<Math.min(lines.length,i+9);k++)keep.add(k);
                        int count=0;
                        for(int k:keep){if(count++>=180)break;out.println(" L"+(k+1)+" "+lines[k]);}
                        out.println("FUNCTION_TOTAL_LINES "+lines.length+" SELECTED_LINES "+Math.min(180,keep.size()));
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
