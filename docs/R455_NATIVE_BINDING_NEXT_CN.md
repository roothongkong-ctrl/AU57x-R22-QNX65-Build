# R455 下一步：实际蓝牙与原厂 MFi 接入（NO INSTALL）

本轮只核对现有实际接入代码、实车历史报告与上游增量，不再运行已经完成的 Ghidra/无物理芯片 QEMU。未修改运行代码或生成装车包。6项不减。

## 可直接复用（避免重新开发）
- 蓝牙：`project/source/legacy_mu1005/bluetooth/native_binding.h` 的 mu_bt_native_attach / tick / withdraw / reclaim，以及原厂队列 bootstrap、真实 QNX TCP/pthread 基础已存在。缺真正合法的原厂启动调用者、BluetoothServices 实际对象、映射及生命周期证明，不能用模拟 provider 替代。
- 认证：`project/source/src/cp_step04_stock_mfi.c` 已实现从原厂已加载库借用认证入口、会话检查及有线优先。R454 确认原厂 AirPlay SAP 证书/签名调用关系，但不等于蓝牙 iAP2 的原厂运行会话或设备授权。
- 历史 R106 实车资料已证明有线、普通蓝牙进程、2.4GHz 热点基础；R417 仅找到采集脚本，未找到新的结果文件。无须重复采集已知事实。

## 方案切换条件
A：取得本车原厂实际调用入口及有线退出、恢复证据，接现有蓝牙/MFi模块。
B：取得原作者正式支持 MU1005 的蓝牙组件或可移植接口，保留已有 R448/R449 接收器。2026-12-01 核对 [omonob v3.2](https://github.com/omonob/VW-MHI2-Wireless-Carplay-Maps/releases/tag/v3.2)，最新提交与既有固定版本一致，未发现新适配。
C：[LuKa](https://github.com/luka-dev/mib2q-carplay-rgi/commit/20c94f51c0f0ae88b154c12e4f604643ba23022c)、[Congo](https://github.com/congobg/MHI2Q_WiFi_CarPlay/commit/223b42f90bf7c15fbbbef23259da36caa9bd4994) 最新提交同既有固定版本，暂无可直接替换的本车 owner。精确 MU1005/AU57x 仓库搜索未返回匹配项，不代表公开网络不存在其他方案。

## 原作者兼容性询问草稿（未发送）
Target: Audi MHI2_CN_AU57x_K1006_2 / MU1005 / Tegra / QNX 6.5 ARMv7.
Stock wired CarPlay and 2.4 GHz hotspot already work. Is MU1005 planned for supported wireless CarPlay, or is a portable, documented Bluetooth/iAP2 integration interface available? We want genuine MFi authentication, stock wired priority and safe teardown, with no changes to cluster maps. No unsupported firmware fingerprint override.
We would appreciate a supported component or interface contract rather than cross-firmware offsets.

下一步有了新的兼容组件/真实台架入口，再执行实际绑定和一次必要的目标验证；如果没有，只能明确阻塞，不能以新增版本号充当进展。用户不需要再做重复上车测试。本轮没有联系第三方。
