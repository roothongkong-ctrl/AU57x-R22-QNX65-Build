# R105.420 — 原厂认证复用与三个上游实际路线对照
2026-11-30 / NO INSTALL

## 实际证据与区别
R415 原版服务测试：真实 OEM QNX 内核下 wcppaird 监听成功但 MFi unavailable；wcpd 在无物理认证设备的 guest 中报告 coprocessor init failed 并退出1。尚未到真实 iPhone 认证阶段。不能推出实车芯片损坏或确认实际车机失败原因；没有硬件的云端重复启动没有新的验证价值。

## 上游固定版本
- [Congo](https://github.com/congobg/MHI2Q_WiFi_CarPlay/blob/223b42f90bf7c15fbbbef23259da36caa9bd4994/docs/README.md)：独立 wcpd/wcppaird 管无线引导和真实认证，原厂 DIO/iAP2/HMI 保留。适用 MHI2Q QC，不等同本车 Tegra MU1005。
- [LuKa](https://github.com/luka-dev/mib2q-carplay-rgi/blob/20c94f51c0f0ae88b154c12e4f604643ba23022c/docs/wireless-carplay/README.md)：原厂 SI 单一 DIO owner，硬件 MFi adapter 与无线 daemon 分离。[认证说明](https://github.com/luka-dev/mib2q-carplay-rgi/blob/20c94f51c0f0ae88b154c12e4f604643ba23022c/docs/wireless-carplay/IAP2_DAEMON.md) 区分真实芯片和云端夹具。文档明确未完成真实芯片操作验收，不能借其 QEMU 结果宣称本车通过。
- [omonob](https://github.com/omonob/VW-MHI2-Wireless-Carplay-Maps/blob/aec37f5b1c87a0d961d16fe4328ac3638d0a833e/README.md)：V3.2 公测说明明确 MU1102/MU1367/MU1440 的具体适配与验收边界，不支持直接安装至 MU1005；不从发布二进制推断其内部认证 ABI。

## 本工程避免重复开发
- R41 已有 cp_step04_stock_mfi.[ch] 原厂已加载 libairplay 句柄适配；不新增 I2C 实现、不伪造签名或认证结果；真实原厂 owner/会话绑定仍缺。
- integration/mu1005_donor_daemon/README_MFI_CN.md 和 adapt_mfi_sequence.py 已将固定 LuKa 硬件认证后端与 MU1005 原厂设备路径及认证顺序核对，历史 CI 45568032732/45568032715 成功，不能把它当真实认证。本轮只复核其源码和报告，不重复既有测试。
- R419 run46372382466 三项通过（软件诊断/门禁/ARM 构建），不是实体 MFi 成功。

优先原厂认证 API 复用，只有实际存在并经原厂拥有者授权的接口和有效会话才调用；Congo 原版真实硬件认证与 LuKa 现有硬件后端是两种备选，均保留真实认证及有线优先，不同时占用芯片，不强行将跨固件库混用。当前缺实际设备节点和原厂 owner/句柄证据，无法在云端补出。R417 仅只读脚本，无结果文件可用。真实首连待验证。后续云端仅做有新证据的接入及针对性测试，独立任务最多20路，不再反复启动缺硬件 guest。本轮是上游对照及现有代码核对，无新的运行代码、无新CI、无安装包。
