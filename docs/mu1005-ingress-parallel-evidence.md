# MU1005 无线接入：并行复核记录

本轮是读取既有 GitHub 记录，不是新开二十个 Actions，也不是上车测试。20 个分支头同时复核，下列关键结论以运行步骤及日志为准，而非仅看绿灯。

| 检查 | 已证实 | 没有证实 |
| --- | --- | --- |
| 接收后转发 | [QNX ARM 回调回归](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/45390505274) 用模拟回调验证转发、失效会话拒绝、断开后重连 | 不含原厂蓝牙进程、真实无线硬件或 iPhone |
| 原厂交接边界 | [R98 回环](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/45102141940) 和 [R103](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/45121132179) 已覆盖本地传输 | 不是手机通过原厂蓝牙送到同一会话 |
| 旧 R143 红灯 | [日志](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/45629972898) 显示编译通过；QNX 在启动探针前找不到所需的蓝牙可执行文件 | 没有进入手机接入或认证，不是车机拒绝 iPhone |
| 外版比较 | [三组件对照](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46098309814) 已分别跑蓝牙、连接和接收端的离线对照 | 对照任务通过，不代表外版能直接装 |

决策：保留已跑通的转发，停止重复回环和泛用模拟。进入下一关需要确切的 MU1005 支持接口或同机证据：无 USB、无盒时，能把真实手机请求交给接收程序，且不影响原厂有线或蓝牙。没有这个证据时不发布试装包。

## 同时复核的 20 个分支版本

- [`mu1005-owner-ingress-native`](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/commit/cad53f1684c12e61e06449e4ec0088622692e1b8)
- [`r88-mu1005-stock-rfcomm-ingress`](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/commit/79e5fbf1ebd77332c5e809a0fc7cd1711eef3493)
- [`r89-stock-btstack-rfcomm-owner-bridge`](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/commit/30a89aa116a51195f28cf95ef413579243bbb269)
- [`r98-stock-iap2-owner-transport`](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/commit/0694e5641b3a87a836744ac642434fdd3bad540f)
- [`mu1005-congo-bluetooth-only-runtime`](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/commit/609e697d9bafe08f16273f18b53daf3fd8cd9db3)
- [`mu1005-congo-pairing-helper-review`](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/commit/70ece858dfb9aaefef3a78a4fafb463e28e82f4a)
- [`mu1005-congo-pairing-native`](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/commit/a016134019b051b3f985d8d03a6180409b0819f1)
- [`mu1005-direct-upstream-bridge`](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/commit/6982eeaf613055f5602c42627adbdabe3d3046f5)
- [`mu1005-full-upstream-graft-port`](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/commit/c99d9a357672e55cbbeacf7aaeffbe85140392d4)
- [`mu1005-native-observer-review`](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/commit/a238f876d2c9f65a930c822c72c92ae1465c27df)
- [`mu1005-stock210-source-port`](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/commit/c3f1155a807a41310f3f63312f33759a1b4fe48b)
- [`mu1005-cloud-isolated-runtime-review`](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/commit/b917261402ce405ab5d3ab67bc3d5d35b0bdde80)
- [`mu1005-vw-tegra-receiver-route`](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/commit/d4b69e738356c000f649f16a014a3083be3f7534)
- [`mu1005-r143-combined-owner-observer`](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/commit/315203b67823c57ae7c9d7867bbb83c3ffd5881a)
- [`r97-stock-thread-origin-handoff`](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/commit/b882789235334b9706718fdd0562eb90f21e1249)
- [`r633-wireless-stage-gates`](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/commit/d6208705aa550c783aaf6a4ba52885f197baafcb)
- [`r99-stock-iap2-two-config-fallback`](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/commit/905b7d64e369038ec2f3ca7c466d91ae07221126)
- [`r103-upstream-iap2-link-bridge`](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/commit/760fdbe7f89db972bf99d5f4c5201dc59383b965)
- [`mu1005-stock-service-inventory`](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/commit/0d2e9522cadb9a76a06619d558d05040d5807da2)
- [`mu1005-si-cprx-real-review`](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/commit/cf1509b874611986c01f51935ef7e3812d22ef2f)

## 后续原厂启动记录

- [R612](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46591566661) 已在模拟硬件上启动原厂蓝牙进程并记录控制器初始化。老 R143 缺蓝牙程序的现象不能外推到这个启动环境，但 R143 探针本身并未借此重新验证。
- [后续原厂启动](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/47049683413) 没有原先的存储订阅超时，车机服务仍等待启动模式通知超时，手机集成进程出现但未报告就绪；记录明确无真实手机和物理认证设备。这个模型不能替代真实无线请求，也没有证明车机硬件不行。
- 所以不为旧失败重复启动模拟器，也不据此去改实际车机。现阶段可推进的条件仍是同机无线接入证据或可验证的受支持接口。

## 未来一次真机验证的可选取证

[Apple 的诊断目录](https://developer.apple.com/feedback-assistant/profiles-and-logs/?platform=ios) 列有 iOS CarPlay 专项日志与说明。当前未验证其具体日志字段或对这台车的覆盖。它只作补充，不是开启功能的配置，也不是安装前必做项。默认仅用车机最小日志与一次尝试的时间判断；仅在车机看不出请求是否启动时，征得同意再比对同一时段的 iPhone 相关片段。不把缺少手机日志项当成失败，不收集或公开整份手机系统日志，不重复普通蓝牙、Wi-Fi 和有线基线。候选接收端未就绪前，不要求另做一次上车采集。

## Joey MU0678 路线试配前检查

[Joey 的状态文档](https://github.com/joeyQuery/MHI2-wirelessCarPlay/blob/main/STATUS.md) 区分了两条链：MU0678 有原厂蓝牙 iAP 端点的实现证据，而生产 CarPlay 使用的是有线路径；尚未证实两条链可以在真机无 USB 条件下接起来。[MU1005 精确固件清单](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/47076083039) 的 778 个原厂程序/库只发现一个同类服务名称，没有找到同样的设备路径标记。[动态依赖对照](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/47081079036) 也没有识别到对应服务提供者。以上静态证据不排除间接或动态提供，只是不足以据此连接。结论：借鉴他把原厂蓝牙与有线接收链分开验证的方法，不照抄端点或配置，也不将其当成试装包。
