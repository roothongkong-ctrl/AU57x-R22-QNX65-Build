/* R83 host candidate only. One-pass copy/patch and source digest; staged readback.
 * No mount, rename, or live writes. Existing transaction owns those actions.
 * Target length, hash and ranges are separately pinned by the adapter.
 */
import java.io.*;
import java.util.StringTokenizer;
public final class KzbStreamR83 {
 static final long SIZE=53119874L, APPEND=(SIZE+3)&~3L;
 static final long ENTRY=232852L, OLD_OFF=50959600L;
 static final int OLD_PNG=22989;
 static final String STOCK="c5206df5814e48e5f521203ac18cc72ed136afaa06f7fef8f285e64a42a2111e";
 static final String R82="320631c09b5bbc68d1f4909cde9823e028e4597e3ff65bbbbed133ae619abc35";
 static void ck(boolean b,String s)throws IOException{if(!b)throw new IOException(s);}
 static boolean clean(File f)throws IOException{return f.getCanonicalPath().equals(f.getAbsolutePath());}
 static boolean hex(String s){if(s==null||s.length()!=64)return false;for(int i=0;i<64;i++)if("0123456789abcdef".indexOf(s.charAt(i))<0)return false;return true;}
 static byte[] read(File f,int n)throws Exception{
  ck(clean(f)&&f.isFile()&&f.length()==n,"bad file "+f);byte[] b=new byte[n];
  DataInputStream in=new DataInputStream(new FileInputStream(f));try{in.readFully(b);ck(in.read()==-1,"trailing data");}finally{in.close();}return b;
 }
 static String hash(byte[] b){return LegacySha256R63.digest(b);}
 static void put(byte[] b,int off,long x){for(int i=0;i<4;i++)b[off+i]=(byte)(x>>>(24-8*i));}
 static byte[] word(long x){byte[] b=new byte[4];put(b,0,x);return b;}
 static byte[] entry(long offset,long n){byte[] b=new byte[8];put(b,0,offset);put(b,4,n);return b;}
 static final class Row{
  long o;int n;String name,before,after;byte[] data;boolean replace;
  Row(long a,int b,String c,String d,String e,byte[] f,boolean g){o=a;n=b;name=c;before=d;after=e;data=f;replace=g;}
 }
 static void transfer(DataInputStream in,FileOutputStream out,LegacySha256R63 digest,LegacySha256R63 target,long n,byte[] buf,boolean write)throws Exception{
  while(n>0){int k=(int)Math.min(n,buf.length);in.readFully(buf,0,k);digest.update(buf,0,k);if(write){out.write(buf,0,k);target.update(buf,0,k);}n-=k;}
 }
 static void emit(FileOutputStream out,LegacySha256R63 h,byte[] b)throws IOException{out.write(b);h.update(b,0,b.length);}
 public static void main(String[] a)throws Exception{
  ck(a.length==10,"upgrade|restore src dst native.manifest oldBackup nativeBackup newSlots mainPngLen targetHash mainPngHash");
  boolean up=a[0].equals("upgrade");ck(up||a[0].equals("restore"),"mode");
  File src=new File(a[1]),dst=new File(a[2]),man=new File(a[3]),old=new File(a[4]),supp=new File(a[5]),slots=new File(a[6]);
  int pn=Integer.parseInt(a[7]);String want=a[8],ph=a[9];long newSize=APPEND+4+pn;
  ck(pn>OLD_PNG&&pn<=1000000&&hex(want)&&hex(ph)&&!want.equals(STOCK)&&!want.equals(R82),"candidate");
  ck(clean(src)&&src.isFile()&&src.length()==(up?SIZE:newSize)&&clean(dst)&&!dst.exists()&&!src.equals(dst),"source or destination");
  ck(clean(man)&&man.isFile()&&man.length()<8192,"manifest");
  ck(clean(old)&&old.isDirectory()&&read(new File(old,"complete"),1)[0]==66,"old backup");
  ck(clean(supp)&&supp.isDirectory()&&read(new File(supp,"complete"),1)[0]==77,"native backup");
  byte[] png=null;
  if(up){png=read(new File(slots,"main-full.png"),pn);ck(hash(png).equals(ph)&&png[0]==(byte)137&&png[25]==2,"main PNG");}
  Row[] rows=new Row[19];BufferedReader br=new BufferedReader(new FileReader(man));long end=ENTRY+8;int found=0,main=0;
  try{
   ck(R82.equals(br.readLine()),"manifest target");
   for(int i=0;i<19;i++){
    String line=br.readLine();ck(line!=null,"missing row");StringTokenizer t=new StringTokenizer(line);ck(t.countTokens()==5,"row");
    long o=Long.parseLong(t.nextToken());int n=Integer.parseInt(t.nextToken());String before=t.nextToken(),after=t.nextToken(),name=t.nextToken();
    ck(o>=end&&n>0&&n<=65536&&o<=SIZE-n&&hex(before)&&hex(after)&&name.endsWith(".png.slot")&&name.indexOf('/')<0&&name.indexOf((char)92)<0&&name.indexOf("..")<0,"range");
    for(int j=0;j<i;j++)ck(!rows[j].name.equals(name),"duplicate");
    end=o+n;boolean isMain=name.equals("MIB1_WizardRing.png.slot");if(isMain){main++;ck(o==OLD_OFF+4&&n==OLD_PNG,"main slot identity");}
    byte[] orig=read(new File(isMain?supp:old,name),n);ck(hash(orig).equals(before),"original backup hash");
    boolean icon=name.equals("d4_wizard_maingroups_media_enabled.png.slot")||name.equals("d4_wizard_maingroups_nav_enabled.png.slot");if(icon)found++;
    byte[] repl=up?(icon?read(new File(slots,name),n):null):orig;
    if(up&&icon)ck(repl[25]==6,"icon alpha");
    rows[i]=new Row(o,n,name,before,after,repl,!up||icon);
   }
   ck(br.readLine()==null&&main==1&&found==2,"manifest completeness");
  }finally{br.close();}
  ck(dst.createNewFile(),"staging exists");boolean ok=false;
  try{
   LegacySha256R63 sh=new LegacySha256R63(),th=new LegacySha256R63();
   DataInputStream in=new DataInputStream(new FileInputStream(src));FileOutputStream out=null;
   try{
    out=new FileOutputStream(dst);byte[] buf=new byte[65536];
    transfer(in,out,sh,th,4,buf,true);byte[] b=new byte[4];in.readFully(b);sh.update(b,0,4);
    ck(hash(b).equals(hash(word(up?SIZE:newSize))),"header length");emit(out,th,word(up?newSize:SIZE));
    transfer(in,out,sh,th,ENTRY-8,buf,true);b=new byte[8];in.readFully(b);sh.update(b,0,8);
    ck(hash(b).equals(hash(up?entry(OLD_OFF,OLD_PNG):entry(APPEND,pn))),"directory entry");emit(out,th,up?entry(APPEND,pn):entry(OLD_OFF,OLD_PNG));
    long pos=ENTRY+8;
    for(int i=0;i<rows.length;i++){
     Row r=rows[i];transfer(in,out,sh,th,r.o-pos,buf,true);b=new byte[r.n];in.readFully(b);sh.update(b,0,b.length);
     if(up)ck(hash(b).equals(r.after),"R82 slot mismatch");
     if(r.replace)emit(out,th,r.data);else emit(out,th,b);
     pos=r.o+r.n;
    }
    transfer(in,out,sh,th,SIZE-pos,buf,true);
    if(up){emit(out,th,new byte[(int)(APPEND-SIZE)+4]);emit(out,th,png);}
    else transfer(in,out,sh,th,newSize-SIZE,buf,false);
    ck(in.read()==-1,"source trailing");
    ck(sh.finish().equals(up?R82:want),"source full fingerprint");
    ck(th.finish().equals(up?want:STOCK),"staged calculated fingerprint");
    out.getFD().sync();
   }finally{try{in.close();}finally{if(out!=null)out.close();}}
   ck(dst.length()==(up?newSize:SIZE)&&LegacySha256R63.digestFile(dst).equals(up?want:STOCK),"staged readback");
   ok=true;System.out.println(up?"R83_STREAM_UPGRADE_OK":"R83_STREAM_FACTORY_OK");
  }finally{if(!ok)dst.delete();}
 }
}
