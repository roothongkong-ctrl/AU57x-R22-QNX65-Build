import java.util.zip.ZipFile;
public final class TestMenuIconStateR55 {
    public static void main(String[] args) throws Exception {
        int[] ids={1003,1004,1005,1007,1008,1009,1010,1011,1012};
        String[] names={"car","telephone","connect","navigation","media","radio","sound","assistance","phone_interface"};
        ZipFile zip=new ZipFile(args[0]);
        int tested=0;
        for(int mask=0;mask<512;mask++) for(int focus=-1;focus<9;focus++) for(int i=0;i<9;i++) {
            boolean visible=(mask & (1<<i))!=0;
            String result=MenuIconStateR55.asset(ids[i],visible,true,i==focus);
            String expected=visible?names[i]+(i==focus?"_active_48.png":"_normal_48.png"):null;
            if(expected==null?result!=null:!expected.equals(result)||zip.getEntry(result)==null)throw new AssertionError(ids[i]+" "+result);
            if(MenuIconStateR55.asset(ids[i],visible,false,true)!=null)throw new AssertionError("disabled");
            tested++;
        }
        int[] untouched={1002,1006,1013,1014,1015,-1,0,99999};
        for(int i=0;i<untouched.length;i++) if(MenuIconStateR55.asset(untouched[i],true,true,true)!=null)throw new AssertionError("stock");
        zip.close();
        System.out.println("R55_IDENTITY_ASSET_PASS cases="+tested+" stock="+untouched.length);
    }
}
