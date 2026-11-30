# R543 上游现成方案对照与剩余接线清单（NO INSTALL）

依据实际读取的固定上游技术参考：
- congobg/MHI2Q_WiFi_CarPlay @223b42f90bf7c15fbbbef23259da36caa9bd4994，docs/Wireless CarPlay on MHI2Q QC — Technical Reference.md，§4、§5及双固件地址表。
- luka-dev/mib2q-carplay-rgi @20c94f51c0f0ae88b154c12e4f604643ba23022c，GRAFT_INSERTION_PLAN、GRAFT_LAUNCHER_LIFECYCLE。
- 本仓 R542 已成功（46537539291），以及原厂固定 SHA 的历史证据。禁止将外部地址直接当作本机地址。

| 剩余接口 | 上游方法 | 本机已经定位/实现 | 尚缺 |
|---|---|---|---|
| 自动启动 | congobg 原厂 wrapper、DID trace；LuKa startup signature | 0x11ec60、0x11ec98、0x11ed10；R517 wrapper/boot binding，BT_QUEUE_BOOTSTRAP | 真实 owner 调用及生命周期 lease |
| 停止保护 | 上游保留原厂、单实例和故障回退 | 0x125968、0x11de34 -> 0x27b180；清标志晚于 stop；原有 withdraw/reclaim | 真正同步停止屏障和实际回收证明 |
| 原厂会话 | 上游 SI 生命周期 + DIO 原厂 receiver | 原厂 CMGR 查询 0x242670、RF client 0x2774c4；DIO iap2_connect PLT 0x1127f0、job 0x17a55c；R537 已链接 owner loop | 真实 paired ACL、SI/DIO provider、授权 MFi，不复用 donor 授权绕过 |
| 拔线恢复 | congobg 观察 USB DIO 退出后再发起连接 | lab/mu1005_usb_exit/usb_exit_watch.c 已有退出及同手机/USB cycle 审查；R105325/R105326 复用原厂 ACL | 实际 USB cycle/paired snapshot/owner 状态提供者 |

直接复用现有适配器，不重新编译 R537 或重复泛化地址扫描。上游 3638/5092 的地址不同，且只证明其作者报告的固件；不采用其固定延时、跳过认证、覆盖仪表配置或直接替换原厂程序。历史 001.zip 实车记录已证实有线时 DIO 启动；没有无线成功、父进程生命周期和实际认证的证据。若不能从原厂接口确定真实生命周期，则使用既有只读观察结果（优先历史日志），而非继续制造 review wrapper 或猜测入口。当前静态定位不等于实车接通，禁止安装。
