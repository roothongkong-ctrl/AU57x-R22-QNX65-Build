# R105.418 — 原厂 MFi 接入边界复核（NO INSTALL）
2026-11-30；基于 R36/R41/R395/R415/R417 的既有证据，不重新运行 QEMU，不接触实体芯片。

## 已收敛
1. 原厂 MU1005 的 libairplay.so 存在真正的 MFi 平台认证入口（R41 固定 ELF 指纹与函数导出）。R36 历史离线报告还记录原厂 check_auth_chip.sh、usblauncher_otg.lua 和库自身指向同一 /dev/i2c8；本轮读取的是历史报告/补丁，并非重新取得脚本或原厂 ELF。无需另造 I2C 协议或模拟芯片。
2. R41 原厂句柄适配已存在，要求真实 owner 线程、同会话、无有线占用；不能将原厂 API 存在视为无线 iPhone 认证成功。直接复用该路线作为原厂集成候选，不将 donor 的库句柄强行替换成未经 ABI 验证的 OEM 库。
3. R415 原版 wcppaird 在原厂内核 guest 实际监听 57343，但明确 MFi unavailable；wcpd 在没有真实 MFi 设备的 guest 初始化失败，未监听 57342。不是车辆芯片坏的证据。参见 [run](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46365280228)。
4. R395/R396 的 congo_daemon_start 已有 auth_device_owned、admit、listener_owned 门禁；access(F_OK) 仅检查路径存在。auth_device_owned 必须证明整个合法认证会话的授权和独占生命周期（包括合法子进程启动后）；不能用设备存在、静态 PID、一次 fd 未观察到或端口可连接替代。未定位实际 provider，不以空实现或恒真回调接线。
5. R417 只读采集脚本已存在，不重复制作。报告中的 FD NOT_SEEN 仅是一时未观察到，不能当作芯片闲置、独占授权或可用；缺 R417_RESULT.txt 不代表采集结果失败或设备不存在。旧车机 R106 有线 CarPlay 成功证据保留，不再要求重复测试有线。

## 下一步与验收
- 首选：原厂已有 MFi owner 与合法真实认证会话的接入，先确认可复用的原厂生命周期和实际句柄。现有证据不足以提供真实运行时绑定；如无新固件/原始日志证据，停止同类静态扫描。
- 备选：保留原版 donor 认证模块，只有原厂有线安全退出、真实硬件授权和真实设备可用性均确认时，才考虑在停车及可靠恢复前提下执行受控实验；不能同时让两个认证 owner 任意访问芯片。
- 两路线均不绕过 MFi、不触碰原厂有线和仪表投屏、不调用实体芯片做未经批准的测试；不得将本报告当安装指南。
- 真实手机认证成功、无线首连及恢复均未验收；未修改运行代码、未提交新 CI。车辆没有 SSH，仅 SD/绿屏入口。当前硬件/owner 证据阻塞不能靠云端重复编译解除。

参考：[R41 原厂认证](R41_STOCK_MFI_INTEGRATION_CN.md)、[R395 supervisor 源码](../lab/mu1005_congo_final/congo_daemon_start.c)、主交接最新快照。
