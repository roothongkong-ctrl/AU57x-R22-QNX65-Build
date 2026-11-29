# R105.352 一次只读采集（非安装包）
适用 MU1005/K1006_2。R351 run46226572687 两项成功，原厂 BT + DIRECT DIO 软件已连接；当前缺真实 OEM 运行生命周期、MFi 库实际映射和 AP 驱动能力。不要再要求重复上传固件或 R106 已采集的有线日志。
停车、拔掉有线 CarPlay，保持原厂蓝牙配对、热点正常开启。解压外层 ZIP 及内层 tar.gz（保留执行位），复制到 SD 独立目录 /fs/sda0/mod/au57x-direct-observe。通过已有 SSH 进入 MMX，执行 sh /fs/sda0/mod/au57x-direct-observe/probe.sh。仅回传 direct-result.txt。脚本不会安装、重启、改配置、调用认证、打开或关闭热点、写车机系统分区；只写 SD 报告。不打印密码、MAC、原始进程内存、密钥、完整 argv。读取 /proc/<pid>/as 的旧只读 helper 仅针对 SHA 锁定 btstack、既有受限状态地址。
如果原有 R222 bt-live-result.txt 已经采集过可先回传，不需要重复运行该旧包；新包补 MFi 运行进程映射及 radio 查询。只读快照不能证明真实 lifecycle lease，也不能确认无线 MFi、AP association 或首连。某个查询失败保留 UNKNOWN，不修改权限、不替换原厂文件、不绕过 MFi。NO INSTALL。
