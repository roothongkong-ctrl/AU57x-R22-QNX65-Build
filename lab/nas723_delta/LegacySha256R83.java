/* 匆匆那年 — legacy-compatible SHA-256, independent of installed JCE providers. */
import java.io.*;
public final class LegacySha256R83 {
    private static final int[] K={
    0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
    0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
    0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
    0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
    0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
    0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
    0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
    0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
    private final int[] h={0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    private final int[] w=new int[64]; private final byte[] block=new byte[64];
    private int used=0; private long count=0; private boolean done=false;
    private static int r(int x,int n){return (x>>>n)|(x<<(32-n));}
    private void compress(byte[] data,int start){
        for(int i=0;i<16;i++){int p=start+i*4;w[i]=((data[p]&255)<<24)|((data[p+1]&255)<<16)|((data[p+2]&255)<<8)|(data[p+3]&255);}
        for(int i=16;i<64;i++){int x=w[i-15],y=w[i-2];w[i]=w[i-16]+(r(x,7)^r(x,18)^(x>>>3))+w[i-7]+(r(y,17)^r(y,19)^(y>>>10));}
        int a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],z=h[7];
        for(int i=0;i<64;i++){int t=z+(r(e,6)^r(e,11)^r(e,25))+((e&f)^(~e&g))+K[i]+w[i];int q=(r(a,2)^r(a,13)^r(a,22))+((a&b)^(a&c)^(b&c));z=g;g=f;f=e;e=d+t;d=c;c=b;b=a;a=t+q;}
        h[0]+=a;h[1]+=b;h[2]+=c;h[3]+=d;h[4]+=e;h[5]+=f;h[6]+=g;h[7]+=z;
    }
    public void update(byte[] bytes,int off,int len){
        if(done||off<0||len<0||off>bytes.length-len)throw new IllegalArgumentException("invalid SHA update");
        count+=len;
        if(used>0&&len>0){int n=Math.min(64-used,len);System.arraycopy(bytes,off,block,used,n);used+=n;off+=n;len-=n;if(used==64){compress(block,0);used=0;}}
        while(len>=64){compress(bytes,off);off+=64;len-=64;}
        if(len>0){System.arraycopy(bytes,off,block,used,len);used+=len;}
    }
    public String finish(){
        if(done)throw new IllegalStateException("SHA finished");done=true;long bits=count*8;block[used++]=(byte)128;
        if(used>56){while(used<64)block[used++]=0;compress(block,0);used=0;}
        while(used<56)block[used++]=0;for(int i=7;i>=0;i--)block[used++]=(byte)(bits>>>(i*8));compress(block,0);
        StringBuffer b=new StringBuffer(64);String hex="0123456789abcdef";for(int i=0;i<8;i++)for(int j=28;j>=0;j-=4)b.append(hex.charAt((h[i]>>>j)&15));return b.toString();
    }
    public static String digest(byte[] b){LegacySha256R83 s=new LegacySha256R83();s.update(b,0,b.length);return s.finish();}
    public static String digestFile(File f)throws IOException{LegacySha256R83 s=new LegacySha256R83();InputStream in=new FileInputStream(f);try{byte[] b=new byte[65536];int n;while((n=in.read(b))!=-1)s.update(b,0,n);}finally{in.close();}return s.finish();}
    public static void main(String[] args)throws Exception{if(args.length!=1)throw new IllegalArgumentException("one input required");System.out.println(digestFile(new File(args[0])));}
}
