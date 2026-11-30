// Static interoperability review. No original bytes, credentials, or reconstructed code exported.
// @category MU1005
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.io.*;
import java.util.*;

public class R454AuthCallers extends GhidraScript {
    private String label(Function f) { return f.getName()+" @ "+f.getEntryPoint(); }
    private void visit(PrintWriter out, Function f, int depth, Set<Function> seen) {
        if (depth<0 || seen.size()>=80 || monitor.isCancelled() || !seen.add(f)) return;
        Set<Function> callers=new LinkedHashSet<>(f.getCallingFunctions(monitor));
        ReferenceIterator refs=currentProgram.getReferenceManager().getReferencesTo(f.getEntryPoint());
        int count=0, nonFunction=0;
        while(refs.hasNext() && count<1000) {
            Reference r=refs.next(); count++;
            Function c=currentProgram.getFunctionManager().getFunctionContaining(r.getFromAddress());
            if(c!=null) callers.add(c); else nonFunction++;
        }
        out.println("NODE "+label(f)+" DEPTH="+depth+" CALLERS="+callers.size()+" XREFS="+count+" NONFUNCTION_XREFS="+nonFunction);
        for(Function c:callers) {
            out.println("CALLER "+label(c)+" -> "+label(f));
            visit(out,c,depth-1,seen);
        }
        for(Function c:f.getCalledFunctions(monitor)) {
            String n=c.getName().toLowerCase(Locale.ROOT);
            if(n.contains("pthread")||n.contains("dispatch")||n.contains("mfi")||n.contains("auth")||n.contains("mutex")||n.contains("i2c")||n.contains("devctl"))
                out.println("RELATED_CALLEE "+label(f)+" -> "+label(c));
        }
    }
    @Override public void run() throws Exception {
        String[] args=getScriptArgs(); if(args.length!=1)throw new IllegalArgumentException("output");
        String[] names={"APSMFiPlatform_Initialize","APSMFiPlatform_Finalize","APSMFiPlatform_CopyCertificate","APSMFiPlatform_CreateSignature"};
        Map<String,Set<Function>> roots=new LinkedHashMap<>();
        for(String n:names)roots.put(n,new LinkedHashSet<>());
        FunctionIterator it=currentProgram.getFunctionManager().getFunctions(true);
        while(it.hasNext()&&!monitor.isCancelled()) {
            Function f=it.next();
            for(String n:names)if(f.getName().equals(n)||f.getName().equals("_"+n))roots.get(n).add(f);
        }
        try(PrintWriter out=new PrintWriter(new FileWriter(args[0]))) {
            out.println("STATIC_CALL_GRAPH_ONLY; NO_INSTALL; RUNTIME_OWNER_UNVERIFIED");
            for(String n:names) {
                out.println("ROOT "+n+" MATCHES="+roots.get(n).size());
                for(Function f:roots.get(n))visit(out,f,3,new LinkedHashSet<Function>());
            }
            out.println("CERT_AND_SIGN_FOUND="+(!roots.get(names[2]).isEmpty()&&!roots.get(names[3]).isEmpty()));
            out.println("LIMITATION: indirect callbacks, stripped aliases and external process callers may be missing. No runtime lease, thread ownership, or real phone authentication proven.");
        }
    }
}
