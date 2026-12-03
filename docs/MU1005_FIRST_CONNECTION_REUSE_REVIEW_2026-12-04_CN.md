# MU1005 首连优先：公开成果复用专项（2026-12-04）

依据已冻结的60个成功反编译函数以及本轮并行公开源码核对。最多20路是资源上限，不代表同时运行20路。仅新增兼容性证据，不重跑原厂固件扫描。

## 可参考的公开成果

1. LuKa MHI2Q MU1316/P5087：
   - https://github.com/luka-dev/mib2q-carplay-rgi/blob/20c94f51c0f0ae88b154c12e4f604643ba23022c/docs/wireless-carplay/WIRELESS_PRODUCTION_CHANNELS.md
   - 作者报告2026-10-21实车主屏视频、输入和AltScreen得到接受；音频、启动重连仍未通过。保留原厂有线及恢复设计。不能视作MU1005可安装方案。
   - https://github.com/luka-dev/mib2q-carplay-rgi/blob/20c94f51c0f0ae88b154c12e4f604643ba23022c/docs/wireless-carplay/GRAFT_LAUNCHER_LIFECYCLE.md
   - 缩减QEMU环境也遇到原厂持久化服务启动/回调问题；补充启动原厂persistenceTNG_mibhigh后观察到/dev/eso/persistence发布，后续仍有就绪问题。这是模拟环境的观察，与本项目R612超时相互印证，但不是实车故障或相同ABI的证明。不复制诊断替代值。

2. Tomasz MU1367：
   - https://github.com/tomasz-twardzicki/MHI2-Carplay-Maps/blob/main/README.md （本次文件blob 35670d084c00169a7902543290da0d4e33d8d110）
   - https://github.com/tomasz-twardzicki/MHI2-Carplay-Maps/blob/main/MU1367/wireless-native/v161/README.md （blob c868515e7d4e4e7080139ce17cc00489af4a0288）
   - https://github.com/tomasz-twardzicki/MHI2-Carplay-Maps/blob/main/LICENSE （GPL v3，blob f288702d2fa16d3cdf0035b15a9fcbc552cd88e7）
   - v1.6.1作者报告MU1367/P4521或K4525、AID791无线实车成功；源码文档列出独立组件构建、输入适配、启动管理、安装备份/恢复及来源校验，已有无线接收器来源为omonob，不是独立完整协议实现。
   - 优先借鉴版本校验、安装恢复、生命周期及诊断设计；不移植不兼容的二进制、不覆盖仪表、不将其他车型的成功直接认定为MU1005成功。实际代码复用须逐文件核对许可证与接口。

3. Harman-f 2026-11-25复核：
   - https://github.com/harman-f/mhi2_altscreen_carplay/blob/42bd6f991124789d3256595fa06f1369fe09f9c4/docs/atlas/ATLAS_REFRESH_2026-11-25.md
   - MU1440两条公开实车报告（有/无VC）属于特定车型及配置，不代表MU1005。V3.2完整接收器及可复现构建链未独立公开。已知同源方案去重，不算两套独立接收器。

## 工程结论与停止条件
- 原厂方案继续优先；下一次云端集成须有明确新输入、真实服务就绪观测能力或独立合法接口。先使用已有正常认证与有线链，禁止猜测配置、虚构认证或将模拟结果当实车首连。
- 保留MU1005现有恢复和日志模块，比较成熟项目流程，不重写已经通过的组件。
- 本轮五组公开关键词搜索与文档核对完成，无已验证可直接接入MU1005的新增实现。未发起额外云端反编译/模拟启动，未修改生产代码或安装包。
