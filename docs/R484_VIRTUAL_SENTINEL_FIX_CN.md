# R484 QNX 虚拟设备类型修复
R483 run 46483772011 job 142077751777：预检、桥接编译通过，virtual.c 第25行 _RESMGR_DEFAULT 与 int 比较触发 -Werror=sign-compare。仅将比较两侧转换为 unsigned int，保留返回值、严格编译及拒绝真实认证命令的行为。原厂归档未重复下载。本次修改不改变认证安全规则、不替代实体芯片；四方测试尚未运行。
