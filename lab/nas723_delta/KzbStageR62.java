/* 匆匆那年 | R62 host/staging review only. Never edits the source file. */
import java.io.*;
import java.security.MessageDigest;
public final class KzbStageR62 {
    static final long SIZE=53119874L;
    static final String BASE="c5206df5814e48e5f521203ac18cc72ed136afaa06f7fef8f285e64a42a2111e";
    static void require(boolean ok,String msg) throws IOException { if(!ok) throw new IOException(msg); }
    static String hex(byte[] a) {
        StringBuffer b=new StringBuffer();
        for(int i=0;i<a.length;i++){int n=a[i]&255;b.append("0123456789abcdef".charAt(n>>>4));b.append("0123456789abcdef".charAt(n&15));}
        return b.toString();
    }
    static String digest(byte[] b)throws Exception{return hex(MessageDigest.getInstance("SHA-256").digest(b));}
    static String digestFile(File f)throws Exception{
        MessageDigest md=MessageDigest.getInstance("SHA-256");InputStream in=new FileInputStream(f);
        try{byte[] b=new byte[65536];int n;while((n=in.read(b))!=-1)md.update(b,0,n);}finally{in.close();}
        return hex(md.digest());
    }
    static byte[] read(File f,int n)throws Exception {
        require(f.isFile()&&f.length()==n&&f.getCanonicalFile().equals(f.getAbsoluteFile()),"unsafe slot");
        byte[] b=new byte[n];DataInputStream in=new DataInputStream(new FileInputStream(f));
        try{in.readFully(b);require(in.read()==-1,"extra slot data");}finally{in.close();}return b;
    }
    public static void main(String[] args)throws Exception{
        require(args.length==4,"source destination manifest slots");
        File src=new File(args[0]),dst=new File(args[1]),manifest=new File(args[2]),slots=new File(args[3]);
        require(src.isFile()&&src.length()==SIZE&&src.getCanonicalFile().equals(src.getAbsoluteFile()),"source path/size");
        require(!dst.exists()&&dst.getCanonicalFile().equals(dst.getAbsoluteFile())&&!src.equals(dst),"destination must be new");
        require(dst.getParentFile().isDirectory(),"destination directory");
        require(manifest.isFile()&&manifest.length()<8192,"manifest length");
        require(BASE.equals(digestFile(src)),"unknown original");
        long[] offsets=new long[18];byte[][] data=new byte[18][];String expected;
        BufferedReader br=new BufferedReader(new FileReader(manifest));RandomAccessFile orig=new RandomAccessFile(src,"r");
        try{
            expected=br.readLine();require(expected!=null&&expected.length()==64,"target hash");
            long end=0;
            for(int i=0;i<18;i++){
                String line=br.readLine();require(line!=null,"missing slot");
                java.util.StringTokenizer st=new java.util.StringTokenizer(line);require(st.countTokens()==5,"slot syntax");
                long off=Long.parseLong(st.nextToken());int n=Integer.parseInt(st.nextToken());
                String old=st.nextToken(),now=st.nextToken(),name=st.nextToken();
                require(off>=end&&n>0&&n<=65536&&off<=SIZE-n,"slot bounds");end=off+n;
                require(name.endsWith(".png.slot")&&name.indexOf('/')<0&&name.indexOf('\\')<0&&name.indexOf("..")<0,"slot name");
                byte[] prior=new byte[n];orig.seek(off);orig.readFully(prior);
                require(digest(prior).equals(old),"slot original hash");
                data[i]=read(new File(slots,name),n);require(digest(data[i]).equals(now),"slot replacement hash");offsets[i]=off;
            }
            require(br.readLine()==null,"extra manifest rows");
        }finally{br.close();orig.close();}
        require(dst.createNewFile(),"destination already exists");
        boolean ok=false;
        try{
            InputStream in=new FileInputStream(src);FileOutputStream out=new FileOutputStream(dst);
            try{byte[] b=new byte[65536];int n;while((n=in.read(b))!=-1)out.write(b,0,n);out.getFD().sync();}finally{in.close();out.close();}
            RandomAccessFile staged=new RandomAccessFile(dst,"rw");
            try{for(int i=0;i<18;i++){staged.seek(offsets[i]);staged.write(data[i]);}staged.getFD().sync();}finally{staged.close();}
            require(dst.length()==SIZE&&digestFile(dst).equals(expected)&&digestFile(src).equals(BASE),"staged final hash");
            ok=true;System.out.println("R62_STAGE_OK");
        }finally{if(!ok)dst.delete();}
    }
}
