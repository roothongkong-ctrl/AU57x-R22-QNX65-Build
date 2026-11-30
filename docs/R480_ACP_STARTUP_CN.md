# R480 原厂认证启动断点
R479 四项 host 全通过：idle、fragmented、stale、partial-timeout。R477 联合测试原厂字节校验、三进程启动、模拟手机接桥成功，但原厂 transport init/rx/tx 全未观察到；原厂日志 i2c/ACP/auth 类17次，不能仅凭词频认定具体错误。R105.020 实际静态证据原厂顺序 mount→ACP→driver→transport。R480 新增只读专项针对精确原厂 ipod-acp-i2c.so 的初始化函数/外部设备调用及 mm-ipod 调用关系，复用已有归档，不再启动 QNX，不模拟认证或绕过硬件。当前修正后联合任务仍运行；若证实实体设备前置条件，不继续重复缺硬件 guest。剩余3步，未到可装车交付。
