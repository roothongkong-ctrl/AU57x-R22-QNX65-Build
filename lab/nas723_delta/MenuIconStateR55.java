/* 匆匆那年 — review-only identity mapping, not a renderer or installable patch. */
public final class MenuIconStateR55 {
    private MenuIconStateR55() {}
    public static String asset(int functionId, boolean visible, boolean enabled, boolean focused) {
        if (!visible || !enabled) return null; // preserve stock handling for hidden/disabled items
        String name;
        switch (functionId) {
            case 1003: name="car"; break;
            case 1004: name="telephone"; break;
            case 1005: name="connect"; break;
            case 1007: name="navigation"; break;
            case 1008: name="media"; break;
            case 1009: name="radio"; break;
            case 1010: name="sound"; break;
            case 1011: name="assistance"; break;
            case 1012: name="phone_interface"; break;
            default: return null; // untouched original button
        }
        return name + (focused ? "_active_48.png" : "_normal_48.png");
    }
}
