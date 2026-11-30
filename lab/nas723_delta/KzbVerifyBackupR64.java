/* 匆匆那年 | review-only verifier for the R63 compact backup. */
import java.io.*;
import java.util.StringTokenizer;
public final class KzbVerifyBackupR64 {
    public static void main(String[] a)throws Exception {
        KzbStageR63.require(a.length==2,"manifest backup");
        File manifest=new File(a[0]),dir=new File(a[1]);
        KzbStageR63.require(dir.isDirectory()&&dir.getCanonicalPath().equals(dir.getAbsolutePath()),"backup directory");
        byte[] marker=KzbStageR63.read(new File(dir,"complete"),1);
        KzbStageR63.require(marker[0]==66,"backup marker");
        KzbStageR63.require(manifest.isFile()&&manifest.length()<8192,"manifest size");
        BufferedReader r=new BufferedReader(new FileReader(manifest));
        try{
            KzbStageR63.require(KzbStageR63.MODIFIED.equals(r.readLine()),"manifest version");
            long end=0;String[] names=new String[18];
            for(int i=0;i<18;i++){
                String line=r.readLine();KzbStageR63.require(line!=null,"missing row");
                StringTokenizer t=new StringTokenizer(line);KzbStageR63.require(t.countTokens()==5,"row");
                long off=Long.parseLong(t.nextToken());int n=Integer.parseInt(t.nextToken());
                String old=t.nextToken();t.nextToken();String name=t.nextToken();
                KzbStageR63.require(off>=end&&n>0&&n<=65536&&off<=KzbStageR63.SIZE-n,"bounds");end=off+n;
                KzbStageR63.require(name.endsWith(".png.slot")&&name.indexOf('/')<0&&name.indexOf('\\')<0&&name.indexOf("..")<0,"name");
                for(int k=0;k<i;k++)KzbStageR63.require(!name.equals(names[k]),"duplicate");
                names[i]=name;
                KzbStageR63.require(KzbStageR63.digest(KzbStageR63.read(new File(dir,name),n)).equals(old),"backup digest");
            }
            KzbStageR63.require(r.readLine()==null,"extra row");
        }finally{r.close();}
        System.out.println("R64_BACKUP_VERIFIED");
    }
}
