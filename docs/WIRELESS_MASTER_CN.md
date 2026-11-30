# AU57x 无线 CarPlay｜统一研发主入口

用户已批准统一方案；基线：R454 实际日志已验收。当前状态：研发中 / NO INSTALL / 无线首连未完成。**剩余3项研发；实车验收由用户自行完成，不计入研发。**

## 目标与边界
2017 Audi A6L C7 / MHI2_CN_AU57x_K1006_2 / MU1005 / QNX 6.5 ARMv7。纯软件、原厂有线优先、保留真实 MFi，不动仪表投屏、壁纸及 SIM 项目。无 SSH，最终使用独立 SD 卡、绿屏手动试运行，停车验证并可恢复。先手动无线首连，自动连接与重连后续完善。

## 唯一研发账本
| 顺序 | 项目 | 当前事实 | 还需完成 |
|---|---|---|---|
| 1 | 蓝牙 iAP2 | 原厂普通蓝牙基础正常；R451–453 已确认静态候选，现有 ARM 研究模块与 iAP2 引擎可复用 | 真实 MU1005 蓝牙 owner、合法会话入口及退出绑定 |
| 2 | 原厂 MFi | 原厂有线已实测；R41 适配已存在；R454 原厂证书/签名入口均有静态调用关系 | 真实 owner、同一会话认证与有线仲裁 |
| 3 | 整合已有启动、接收器、SD测试及恢复包 | 普通Wi-Fi已实车连接；已有4301/5703控制模块、R446主机集成与R449目标链接；R450仅接收器包 | 绑定第1/2项的真实会话、实际接收器身份/端口/就绪、退出恢复，整合测试包；不重新开发普通Wi-Fi或启动编码器 |
| 4 | 实车首次连接验收 | 有线与热点基础已实测；无线未成功 | 停车测试无线首连、画面声音触控和恢复 |

## 三个方案共享成果
A 首选：原厂蓝牙、真实 MFi、Wi-Fi、SI/DIO；使用现有 R41、R45/R88/R103 等，不另写同功能。
B 备用：omonob 已成熟的接收器路径，R448/R449 有实际隔离启动与目标编译证据；其现成蓝牙库不支持本车 MU1005，不能强行启用或改校验。
C 备用：Congo / LuKa 可移植组件；复用现有实现及上游许可，真实接口确认后再整合。各方案不得同时占用同一 OEM 或认证资源。

## 最新证据与下一步
- [R454](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46456037163)：SUCCESS；原厂证书/签名入口均存在，均关联原厂 APSMFiSAP_Exchange，初始化/结束入口也已定位；静态图不证明实际无线 MFi 或真实会话 owner。
- [R453](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46452874971)：SUCCESS；原厂 8、参考库 11 个函数反编译，存在对象锁及真实硬件调用。不能跨固件照搬偏移。
- [R448](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46437399411)：隔离 RAM 接收器启动、监听及退出，实体网络/认证未验收。
- [R449](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46438578115)：目标 ARM 控制库通过链接，非实车入口。
- [R450](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46446236477)：接收器单项包已生成，不能连接手机；不要求用户重复上车检测。
- 下一步只做有实际新证据的接入：确认合法原厂运行入口及会话生命周期，或取得适配 MU1005 的上游组件/同型号受控台架证据。蓝牙和 MFi 可独立并行，实际绑定后再接入 Wi-Fi 与现有接收器。无新的真实证据时明确阻塞，不再循环静态扫描、空跑 QEMU 或填假回调。

## R455 接入准备
详见 [实际接口阻塞与下一步](R455_NATIVE_BINDING_NEXT_CN.md)。本车原厂蓝牙实际调用方和 MFi 会话绑定缺失，三种上游最新固定版本无变化。旧六项账本为历史记录，不重复云端外围测试。

## R456 启动模块复用
已核对 Congo 的 CarPlayStartSession 和 LuKa 4301 流程。现有 cp_csm.c、cp_wireless.c、cp_step04_session.c 及 omonob 接收器适配已经实现同类启动；R446/R449 云端通过，不再另列启动指令研发或普通Wi-Fi测试。只在第1/2项接通后集成真实会话及接收器就绪。不同接收器的 pairing identifier 与公钥字段不可混用。未宣称本车实际无线启动成功。

## R462 实际 QNX 虚拟手机测试
[两项实际运行](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46464248618)均通过：真实 QNX ARM 两进程以 loopback TCP 完成 iAP2、识别、模拟认证、5703/4301 及 ACK。真实物理蓝牙、MFi 芯片、媒体与原厂 owner 仍未接通。R463 新增实际接收器的只读 OPTIONS /info 请求，不重复启动协议测试。最多20个独立任务，不要求凑满。

## R465/R466 最新验收
- [R465](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46466685591) 四项独立模拟手机安全场景通过；原厂硬件仍未接通。
- [R466](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46468089147) 原有只读观察器 ARM 编译、六项主机脚本检查、SD ZIP 校验通过；[只读检查包](https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46468089147/artifacts/15400893778)，未上车执行，不是安装包。
- 用户明确确认旧 R417_RESULT.txt 没有生成或不存在，不再索要。已重新查看实车绿屏照片、SD目录截图、R416/R417/R425 脚本及 Custom.zip（84项，仪表投屏安装包而非无线报告）。绿屏显示 custom.sh execution finished，确认入口执行结束，不证明内部采集成功或原厂 owner 授权。R466 仅保留为可选工具，不要求用户重复上车。今后先检查已有上传、历史照片及 GitHub 归档；不重复索取已有资料，不公开照片或设备标识。真实 owner 未证实，缺新证据时如实标注阻塞。

## 更新验收标准（用户已确认）
云端仅需实际软件接口接入及必要模拟验证，不要求实体苹果手机或物理MFi成功；完整首连和真实硬件验收由用户自行停车测试，不计研发步数。真实接口仍不得以虚构 owner/证书/授权替代，安全退出与恢复必须保留。R468 已通过 ARM 编译与独立 QNX dlopen，原厂 mm-ipod exit0 但新传输 init 未观察到；R469 仅补原厂日志服务与有限诊断，不重复无证据试验。旧报告不再索要。

## 研发规则
每轮先看账本、实际日志和已有代码，再做实际接入。最多20个独立云端任务，不为凑数重复测试。版本号仅用于追踪，不代替实际进度。区分静态、编译、隔离 QNX、真实手机及车辆证据；禁止把云端 success 当实车成功。保留真实认证、兼容检查、有线优先、可恢复；不把 NO INSTALL 产物当装车包。固件原始文件及凭据不新增到公开 Git 树，已有归档只引用。
历史代码、分支、提交、CI 和旧交接原文保留，不物理搬迁，不删除。历史分支索引见 [历史成果索引](WIRELESS_HISTORY_INDEX_CN.md)，机器可读进度见 [状态账本](WIRELESS_STATUS.json)。本文件覆盖旧进度描述；历史细节查 [旧交接](MASTER_HANDOFF_AND_NO_REPEAT_RULES_CN.md)。

## R475 三方联合测试
按用户明确要求，使用实际原厂 mm-ipod、项目字节桥接、独立 ARM 模拟手机在同一 guest 联合执行，记录真实断点；不是把三者分别成功当整体成功。原厂 ACP 保留，禁止虚构认证，物理芯片留实车。详见 R475_JOINT_PHONE_STOCK_CN.md。

## R480/R481 联合结果与停止重复试验
- R479 四项桥接主机验证通过；修复后联合 run 46481293377 仍在原厂 transport init 之前停住，模拟手机到桥接已接通。
- R480 run 46481982566 精确原厂 ACP 静态分析通过：ipod_i2c_init 调用 open/devctl，ipod_main 先 ACP 再 driver/transport。与无实体 /dev/i2c8 的两次 guest 现象一致；没有保留确切运行 errno，不能断言已接通实体认证。
- R481 将联合工作流改为仅手动触发，要求新的原厂接口证据或测试环境，不再因普通桥接修改自动重复下载与启动同一硬件缺失 guest。已通过协议与安全检查保留，不重新测试。现有原厂 MFi 适配必须取得真实 owner/会话，有线优先，退出恢复。无新证据不能宣称软件接线已完成或发安装包。保留 R466 可选只读观察器，不索取用户已提交的旧资料。

## R492 后：用户批准优先直接复用 Congo 的原厂有线接收器架构（2026-12-01）
- 已核验 R492 两个 Actions 合计10/10通过（46492443148、46492443169），不重跑。保留 USB 辅助配对协调器为可选路径，不作为无线首连必须条件。
- Congo 固定 223b42f90bf7c15fbbbef23259da36caa9bd4994 的技术文档明确采用原厂 dio_manager、iAP2 client 和 HMI，额外无线组件为 libbthook、wcpd、wcppaird、libwcpstart。公开固定提交提供安装归档、脚本和技术文档，不能假定所有 C 源码公开。已有 lab/mu1005_congo_final 的 daemon/first-start/native-wire/生命周期成果直接保留，不重写。只以用户选择的架构作为优先接入路线，不把高通 QC 二进制当作 Tegra 兼容版，不动仪表投屏。实际差异：QC Cinemo /dev/otg-cinemo 与 MU1005 libiap2client/mm-ipod /dev/ipod0 不同，原厂蓝牙 owner 和 DIO 无线会话入口仍缺真实绑定；保留原厂认证和 USB 仲裁。
- 新模拟器候选 https://github.com/iscle/qemu-mhi2 ：Tegra3 模型和 H4 接口有价值，但公开支持的 AU37x P5089、VWG11 K3342、POG11 K5126 不含 AU57x K1006_2，构建器拒绝不同固件。无线文档 https://github.com/iscle/qemu-mhi2/blob/main/tools/mhi2/WIRELESS.md 明确目前只模拟车机作为 Wi-Fi 客户端接入开放 AP，不支持外部客户端接入车机热点；蓝牙需要外接 H4 后端，真实手机配对未验收。不能替代完整无线首连环境或真实 MFi，暂不重复重建 SDK/运行旧测试。可在有适配 profile 和新运行证据时作为独立实验。
- 下一步针对 MU1005 实际原厂调用者、同一认证会话和 DIO 入口；无新接口证据不强制启用 donor 或声称完成。剩余3项，本次仅核对上游原文和已有代码、更新路线，不新增运行代码、不触发 CI、不生成安装包。
