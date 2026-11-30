import java.nio.file.*;
import java.util.*;
import jdk.internal.org.objectweb.asm.*;
// R46: use only the existing R45 TunerScreenBag3 class. No other class changes.
public class RadioDetailR46 implements Opcodes {
 public static void main(String[] a)throws Exception {
  if(a.length!=2)throw new IllegalArgumentException("input and output class");
  ClassReader cr=new ClassReader(Files.readAllBytes(Path.of(a[0])));
  if(cr.readUnsignedShort(6)!=46 || !cr.getClassName().equals("de/audi/tghu/tuner/hmi/mibhigh3d/TunerScreenBag3"))throw new IllegalArgumentException("R45 tuner class required");
  ClassWriter cw=new ClassWriter(cr,ClassWriter.COMPUTE_MAXS);
  Set<String> targets=new HashSet<>(Arrays.asList("tunFmNowPlayingScreen","tunAmNowPlayingScreen"));
  Map<String,Integer> hits=new TreeMap<>();
  String sig="(Lde/audi/tghu/tuner/hmi/mibhigh3d/TunerScreenFactory;I)Lde/audi/atip/hmi/view/Screen;";
  cr.accept(new ClassVisitor(ASM8,cw){
   public MethodVisitor visitMethod(int access,String n,String d,String s,String[] ex){MethodVisitor v=super.visitMethod(access,n,d,s,ex);if(!targets.contains(n)||!d.equals(sig))return v;
    if(hits.put(n,0)!=null||(access&(ACC_NATIVE|ACC_ABSTRACT))!=0)throw new IllegalArgumentException(n);
    return new MethodVisitor(ASM8,v){
     public void visitMethodInsn(int op,String o,String name,String desc,boolean itf){if(o.equals("de/audi/tghu/hmi/view/NasBackground723"))throw new IllegalStateException("duplicate hook "+n);super.visitMethodInsn(op,o,name,desc,itf);}
     public void visitInsn(int op){if(op==ARETURN){super.visitInsn(DUP);super.visitIntInsn(SIPUSH,29002);super.visitIntInsn(SIPUSH,500);super.visitMethodInsn(INVOKESTATIC,"de/audi/tghu/hmi/view/NasBackground723","add","(Lde/audi/atip/hmi/view/Screen;II)V",false);hits.put(n,hits.get(n)+1);}super.visitInsn(op);}
    };
   }
  },0);
  if(!hits.keySet().equals(targets)||hits.values().stream().anyMatch(n->n!=1))throw new IllegalStateException("wrong returns "+hits);
  Files.write(Path.of(a[1]),cw.toByteArray()); System.out.println(hits);
 }
}
