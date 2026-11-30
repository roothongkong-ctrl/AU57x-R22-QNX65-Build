/* 匆匆那年 | R62 host/staging review only. Never edits the source file. */
import java.io.*;
public final class KzbUndoR63 {
    static final long SIZE=53119874L;
    static final String BASE="c5206df5814e48e5f521203ac18cc72ed136afaa06f7fef8f285e64a42a2111e";
    static final String MODIFIED="6c3bfe5710aa0d056f7580ea320f2fc8d7ec9d38b27e5b7c8a06da5bb7d75404";
    static void require(boolean ok,String msg) throws IOException { if(!ok) throw new IOException(msg); }
    static String digest(byte[] b){return LegacySha256R63.digest(b);}
    static String digestFile(File f)throws Exception{return LegacySha256R63.digestFile(f);}
    static byte[] read(File f,int n)throws Exception {
        require(f.isFile()&&f.length()==n&&f.getCanonicalPath().equals(f.getAbsolutePath()),"unsafe slot");
        byte[] b=new byte[n];DataInputStream in=new DataInputStream(new FileInputStream(f));
        try{in.readFully(b);require(in.read()==-1,"extra slot data");}finally{in.close();}return b;
    }
    public static void main(String[] args)throws Exception{
        require(args.length==5,"backup|restore source destination manifest slots");
        boolean backup=args[0].equals("backup");require(backup||args[0].equals("restore"),"mode");
        File src=new File(args[1]),dst=new File(args[2]),manifest=new File(args[3]),slots=new File(args[4]);
        require(src.isFile()&&src.length()==SIZE&&src.getCanonicalPath().equals(src.getAbsolutePath()),"source path/size");
        require(!dst.exists()&&dst.getCanonicalPath().equals(dst.getAbsolutePath())&&!src.equals(dst),"destination must be new");
        require(dst.getParentFile().isDirectory(),"destination directory");
        require(manifest.isFile()&&manifest.length()<8192,"manifest length");
        String sourceHash=backup?BASE:MODIFIED;
        require(sourceHash.equals(digestFile(src)),"unknown source");
        long[] offsets=new long[18];byte[][] data=new byte[18][];String expected;String[] names=new String[18];
        BufferedReader br=new BufferedReader(new FileReader(manifest));RandomAccessFile orig=new RandomAccessFile(src,"r");
        try{
            expected=br.readLine();require(MODIFIED.equals(expected),"manifest version mismatch");
            long end=0;
            for(int i=0;i<18;i++){
                String line=br.readLine();require(line!=null,"missing slot");
                java.util.StringTokenizer st=new java.util.StringTokenizer(line);require(st.countTokens()==5,"slot syntax");
                long off=Long.parseLong(st.nextToken());int n=Integer.parseInt(st.nextToken());
                String old=st.nextToken(),now=st.nextToken(),name=st.nextToken();
                require(off>=end&&n>0&&n<=65536&&off<=SIZE-n,"slot bounds");end=off+n;
                require(name.endsWith(".png.slot")&&name.indexOf('/')<0&&name.indexOf('\\')<0&&name.indexOf("..")<0,"slot name");
                byte[] prior=new byte[n];orig.seek(off);orig.readFully(prior);
                require(digest(prior).equals(backup?old:now),"live slot hash");
                for(int j=0;j<i;j++)require(!name.equals(names[j]),"duplicate slot");
                names[i]=name; offsets[i]=off;
                if(backup){data[i]=prior;}else{data[i]=read(new File(slots,name),n);require(digest(data[i]).equals(old),"backup slot hash");}
            }
            require(br.readLine()==null,"extra manifest rows");
        }finally{br.close();orig.close();}
        if(backup){
            require(dst.mkdir(),"backup directory already exists");
            for(int i=0;i<18;i++){File p=new File(dst,names[i]);require(p.createNewFile(),"backup slot exists");FileOutputStream out=new FileOutputStream(p);try{out.write(data[i]);out.getFD().sync();}finally{out.close();}require(digestFile(p).equals(digest(data[i])),"backup readback");}
            require(digestFile(src).equals(BASE),"source changed");
            File marker=new File(dst,"complete");require(marker.createNewFile(),"backup marker");FileOutputStream out=new FileOutputStream(marker);try{out.write(66);out.getFD().sync();}finally{out.close();}
            System.out.println("R63_BACKUP_OK");return;
        }
        require(slots.isDirectory()&&slots.getCanonicalPath().equals(slots.getAbsolutePath()),"backup directory");
        byte[] marker=read(new File(slots,"complete"),1);require(marker[0]==66,"incomplete backup");
        require(dst.createNewFile(),"destination already exists");
        boolean ok=false;
        try{
            InputStream in=new FileInputStream(src);FileOutputStream out=new FileOutputStream(dst);
            try{byte[] b=new byte[65536];int n;while((n=in.read(b))!=-1)out.write(b,0,n);out.getFD().sync();}finally{in.close();out.close();}
            RandomAccessFile staged=new RandomAccessFile(dst,"rw");
            try{for(int i=0;i<18;i++){staged.seek(offsets[i]);staged.write(data[i]);}staged.getFD().sync();}finally{staged.close();}
            require(dst.length()==SIZE&&digestFile(dst).equals(BASE)&&digestFile(src).equals(MODIFIED),"staged final hash");
            ok=true;System.out.println("R63_UNDO_OK");
        }finally{if(!ok)dst.delete();}
    }
}
