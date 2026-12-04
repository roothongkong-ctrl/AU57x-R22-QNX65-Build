# MU1367 → MU1005 主屏无线 CarPlay：移植准入

目标：MHI2_CN_AU57x_K1006_2 / MU1005。只做无盒、无 USB 的主屏无线。保留原厂有线 CarPlay、蓝牙电话和现有仪表投屏。外版仅用于参考，不交叉刷写。

| 层 | 现有证据 | 移植决定 |
| --- | --- | --- |
| 大众实车参照 | [MU1367 v1.6.1](https://github.com/tomasz-twardzicki/MHI2-Carplay-Maps/releases/tag/MU1367-v1.6.1) 的实测目标是 K4525/P4521 + AID 791 | 参考其接入和回滚分层，不装它的包；不引入 AID 或地图功能 |
| 车内画面与声音 | MU1005 有线实车已通过；[上游库对照](https://github.com/MacsInSpace/mib-cluster-map/blob/main/docs/CarPlay.md) 对 MU1367 报告的 AirPlay 指纹与本项目既有 MU1005 样本一致。这只证明该文件一致，不证明其余组件、无线接入或整机兼容 | 以保留原厂画面和声音链路为方案，不改这层，也不重跑已通过的有线基础测试 |
| 无线会话入口 | 既有实车记录只证明普通蓝牙/Wi-Fi 连接，没有可归属于同一次无 USB 尝试的 CarPlay 接入与正常认证记录；[云端](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/45570311855) 仅验证了隔离接收端和测试流量 | **阻塞。** 需准确适配 MU1005 的受支持接收端或接口，且保留正常认证。不得用历史有线记录、同名库、模拟流量或 CI 绿灯代替 |
| 包装与恢复 | 现有原型可复用，尚不等于实车恢复包 | 暂不产出安装包。候选到位后仅验证新增组件、原厂文件不受影响和可回滚；再安排一次驻车测试 |

下一关只看新增证据：准确对应 MU1005 的候选接收端/接口，能把真实 iPhone 的无线请求传给正常认证路径。满足后才把现成的交接和恢复代码接起来做增量验证。最终驻车一次验收：无 USB、无盒首连，主屏有画面和车载声音，断开后自动重连，再确认原厂有线和仪表未受影响。

本文件为兼容性记录，不包含上游代码、原厂二进制、实车日志或安装操作。

## 接收端复核

- [MU1367 v1.6.1 验证清单](https://github.com/tomasz-twardzicki/MHI2-Carplay-Maps/blob/main/MU1367/wireless-native/stable/VERIFICATION.json) 单独记录真实车辆运行与 QNX 安装流程测试。后者未执行接收器主程序，也未打开硬件。清单中的独立接收器 SHA-256 为 `f195665b0e9fb8a592618e64b7201ddfc536a9b082c6dd35db214b99d5e01de1`，与本项目已有的 omonob 接收端记录相符。不同发布名称不代表另一套可直接适配的接收器。
- [MHI2Q 项目](https://github.com/congobg/MHI2Q_WiFi_CarPlay/blob/main/docs/README.md) 补充了 3638/MU0917 在相同 Qualcomm 平台上的初测，以及 5092 的无线画面/控制记录。这是不同平台的借鉴，不是 MU1005 的入口或认证证据。
- 决策：不再基于同一接收器换发布名重复跑通用模拟。没有适配 MU1005 且保留正常认证的接入证据，保持不安装、不交叉刷写。

## 原厂蓝牙应用接口核对

- [QNX CAR 蓝牙架构](https://support7.qnx.com/download/download/26204/QNX_CAR_Architecture_Guide.pdf#page=44) 和 [PPS/SPP 文档](https://www.qnx.com/developers/docs/6.6.0.update/com.qnx.doc.car.ppsref/topic/bluetoothspp.html) 描述 QNX 自带的可选汽车中间件。通用蓝牙串口可以传数据，但并非 iPhone 无线 CarPlay 接入服务。不能由 QNX 版本或有蓝牙配对推断奥迪固件有该接口。
- [MU1005 既有固件盘点](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/47076083039) 没有发现该通用 PPS 路径。找到名称相关的库，不代表车上已经有应用可以接收的通道。[MU0678 的开发者记录](https://github.com/joeyQuery/MHI2-wirelessCarPlay/blob/main/docs/roadmap.md) 也未证明原厂蓝牙本身能发起完整无线 CarPlay。
- 结论：不按通用 PPS/SPP 写车上适配器。接收端继续保留；只有找到匹配 MU1005 的受支持蓝牙交接接口或可验证的同机接收模块，才开启下一轮集成。无新增实车测试。

## 奥迪两条参考路线：下一轮云端验证范围

| 参考 | 能借鉴的结论 | 不能当作 MU1005 证据 |
| --- | --- | --- |
| [奥迪 MHI2Q P5092 实车记录](https://github.com/congobg/MHI2Q_WiFi_CarPlay/blob/main/docs/README.md#5-verified) | 新增无线接收与保留原厂 CarPlay 画面、声音是可分开的工作 | Qualcomm MHI2Q 不是 Harman/Tegra MU1005；不直接搬二进制或其他车型固件 |
| [奥迪 MHI2 MU0678 研究记录](https://github.com/joeyQuery/MHI2-wirelessCarPlay/blob/main/docs/roadmap.md) | 同为 MHI2，值得参考如何区分“发现相关名字”和“真正收到请求” | 开发者确认部分看起来会设置网络接口的函数实际不做事；同名函数及研究进展都不等于无线链路已通 |
| [斯柯达 MU1440 V3.2](https://github.com/omonob/VW-MHI2-Wireless-Carplay-Maps/releases/tag/v3.2) | 保留本机原厂连接管理程序，单独补无线 | 已查本机保存样本和包内基线：原厂蓝牙及连接管理两个文件版本都不同。文件不同不证明接口必然不同，也不是直接移植依据 |

新候选入场条件：明确支持 `MHI2_CN_AU57x_K1006_2 / MU1005` 的可用接收入口，或同版本实机的无盒、无 USB 接收证据。候选到位后，GitHub Actions 只验新增模块能否在目标环境启动、能否向原厂路径交接、失败时能否不影响原厂功能。云端通过不能替代真手机连接和正常认证。未找到该候选前，不重跑旧模拟、不改原厂文件、不出安装包。

### 第一步：既有 GitHub Actions 覆盖复核

- [原厂程序清点](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/47076083039) 和 [直接依赖核对](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/47081079036) 各用最多 20 个工作线程读取同一批 778 个 MU1005 ARM 文件。一个代理库里出现了相关名称，直接依赖核对未认出调用者或服务提供者。两轮文件数不能相加。
- [启动配置检查](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/47086234837) 查看 1,030 份配置与脚本；没有找到该代理的显式启动配置。[原厂组件包检查](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/47088477505) 读取 80 包中 6,426 个归档成员；只命中服务描述。旧脚本还会把正常目录条目标为“部分检查”，因此不能把日志里的 75 理解为 75 个包都漏了代码，也不能据此断言所有非目录成员都已覆盖。专用容器未做结构化解码。
- 下一次静态增量只补真正没读到的非目录成员和嵌入的服务声明，分别记录目录、大小限制和解码失败，不重扫原有 ARM 文件。若仍是名字或描述而没有可用接口，留作未证实，不作为写介接程序的依据。运行时加载与真实 iPhone 的无线请求仍须单独验证。本轮未启动新的 Actions 或生成车载包。

### AU57x 欧版音频项目对照

[CPVOICE24 的作者记录](https://github.com/emelin2004/mib2-carplay-hq-nav-prompts)将 K3663_1/MU1425 的原厂 `libairplay.so` 限定为 694088 字节。已留存的 K1006_2/MU1005 原厂样本为 703688 字节，两者不是同一文件。该项目改的是 CarPlay 连上后的导航语音，不是无线蓝牙接入。此对照只用于排除直接套用该组件，不证明无线接口不存在；不做交叉刷写。
