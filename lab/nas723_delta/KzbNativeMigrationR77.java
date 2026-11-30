/* 匆匆那年 | R77 review only: R71 -> native background candidate, or full factory restore.
 * Never writes the live file or modifies the existing R71 backup directory.
 * The adapter must own the mount, journal, metadata, rename and sync.
 */
import java.io.*;
import java.util.StringTokenizer;
public final class KzbNativeMigrationR77 {
 static final long SIZE=53119874L;
 static final String STOCK="c5206df5814e48e5f521203ac18cc72ed136afaa06f7fef8f285e64a42a2111e";
 static final String R71="6c3bfe5710aa0d056f7580ea320f2fc8d7ec9d38b27e5b7c8a06da5bb7d75404";
 static void check(boolean b,String m)throws IOException{if(!b)throw new IOException(m);}
 static boolean clean(File f)throws IOException{return f.getCanonicalPath().equals(f.getAbsolutePath());}
 static String hash(File f)throws Exception{return LegacySha256R63.digestFile(f);}
 static String hash(byte[] b){return LegacySha256R63.digest(b);}
 static byte[] read(File f,int n)throws Exception{
  check(clean(f)&&f.isFile()&&f.length()==n,"unsafe slot");byte[] b=new byte[n];
  DataInputStream in=new DataInputStream(new FileInputStream(f));try{in.readFully(b);check(in.read()==-1,"slot trailing data");}finally{in.close();}return b;
 }
 static byte[] at(RandomAccessFile f,long off,int n)throws Exception{byte[] b=new byte[n];f.seek(off);f.readFully(b);return b;}
 static void writeNew(File f,byte[] b)throws Exception{
  check(clean(f)&&f.createNewFile(),"destination exists");FileOutputStream out=new FileOutputStream(f);
  try{out.write(b);out.getFD().sync();}finally{out.close();}
  check(hash(f).equals(hash(b)),"write readback");
 }
 static boolean hex(String s){if(s==null||s.length()!=64)return false;for(int i=0;i<s.length();i++)if("0123456789abcdef".indexOf(s.charAt(i))<0)return false;return true;}
 public static void main(String[] args)throws Exception{
  check(args.length==8,"backup|upgrade|restore source destination manifest oldBackup newBackup nativeSlot expectedTarget");
  String mode=args[0],want=args[7];check(hex(want)&&!want.equals(STOCK)&&!want.equals(R71),"target fingerprint");
  File src=new File(args[1]),dst=new File(args[2]),man=new File(args[3]),old=new File(args[4]),supp=new File(args[5]),slot=new File(args[6]);
  boolean backup=mode.equals("backup"),upgrade=mode.equals("upgrade"),restore=mode.equals("restore");
  check(backup||upgrade||restore,"mode");
  check(clean(src)&&src.isFile()&&src.length()==SIZE&&clean(man)&&man.isFile()&&man.length()<8192,"source or manifest");
  check(clean(old)&&old.isDirectory()&&read(new File(old,"complete"),1)[0]==66,"R71 backup incomplete");
  check(clean(supp)&&clean(dst)&&!dst.exists()&&!src.equals(dst),"destination");
  if(backup)check(dst.equals(supp),"supplement destination");else check(!dst.equals(supp)&&!dst.equals(old),"staging destination");
  String source=restore?want:R71;check(hash(src).equals(source),"unexpected live fingerprint");
  long[] offs=new long[19];byte[][] repl=new byte[19][];String[] names=new String[19];int nativeIndex=-1;
  BufferedReader br=new BufferedReader(new FileReader(man));RandomAccessFile raf=new RandomAccessFile(src,"r");
  try{
   check(want.equals(br.readLine()),"manifest target");long end=0;
   for(int i=0;i<19;i++){
    String line=br.readLine();check(line!=null,"missing slot");StringTokenizer st=new StringTokenizer(line);check(st.countTokens()==5,"manifest row");
    long off=Long.parseLong(st.nextToken());int n=Integer.parseInt(st.nextToken());String before=st.nextToken(),after=st.nextToken(),name=st.nextToken();
    check(off>=end&&n>0&&n<=65536&&off<=SIZE-n&&hex(before)&&hex(after),"range");end=off+n;
    check(name.endsWith(".png.slot")&&name.indexOf('/')<0&&name.indexOf((char)92)<0&&name.indexOf("..")<0,"slot name");
    for(int j=0;j<i;j++)check(!name.equals(names[j]),"duplicate slot");names[i]=name;offs[i]=off;
    boolean nativeRow=name.equals("MIB1_WizardRing.png.slot");byte[] live=at(raf,off,n);
    check(hash(live).equals(nativeRow&&!restore?before:after),"live slot mismatch");
    if(nativeRow){
     check(nativeIndex<0&&off==50959604L&&n==22989,"native slot identity");nativeIndex=i;
     if(backup)repl[i]=live;
     else {
      check(clean(supp)&&supp.isDirectory()&&read(new File(supp,"complete"),1)[0]==77,"native backup incomplete");
      byte[] orig=read(new File(supp,name),n);check(hash(orig).equals(before),"native backup damaged");
      if(restore)repl[i]=orig;
      else{repl[i]=read(slot,n);check(hash(repl[i]).equals(after),"native payload damaged");}
     }
    }else{
     byte[] orig=read(new File(old,name),n);check(hash(orig).equals(before),"R71 backup damaged");
     if(restore)repl[i]=orig;
    }
   }
   check(br.readLine()==null&&nativeIndex>=0,"manifest rows");
  }finally{br.close();raf.close();}
  if(backup){
   check(hash(src).equals(source)&&dst.mkdir(),"backup create");writeNew(new File(dst,names[nativeIndex]),repl[nativeIndex]);
   check(hash(src).equals(source),"live changed");writeNew(new File(dst,"complete"),new byte[]{77});
   System.out.println("R77_SUPPLEMENT_BACKUP_OK");return;
  }
  check(dst.createNewFile(),"staging exists");boolean ok=false;
  try{
   InputStream in=new FileInputStream(src);FileOutputStream out=new FileOutputStream(dst);
   try{byte[] b=new byte[65536];int n;while((n=in.read(b))!=-1)out.write(b,0,n);out.getFD().sync();}finally{in.close();out.close();}
   RandomAccessFile stage=new RandomAccessFile(dst,"rw");
   try{for(int i=0;i<19;i++)if(repl[i]!=null){stage.seek(offs[i]);stage.write(repl[i]);}stage.getFD().sync();}finally{stage.close();}
   check(dst.length()==SIZE&&hash(dst).equals(restore?STOCK:want)&&hash(src).equals(source),"final fingerprint");
   ok=true;System.out.println(restore?"R77_FACTORY_STAGE_OK":"R77_NATIVE_UPGRADE_STAGE_OK");
  }finally{if(!ok)dst.delete();}
 }
}
