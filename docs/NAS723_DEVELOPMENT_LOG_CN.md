# 奥迪 MMI 背景美化开发日志与防踩坑清单

维护作者：匆匆那年。更新：2026-11-30。
适用范围：MHI2_CN_AU57x_K1006_2 / MU1005；NAS v3.723 壁纸项目。其他固件未验证，不自动认定兼容。此文档只记录壁纸研发，不改变 CarPlay、仪表投屏或其他项目。

## 1. 当前基线和目标

- NAS 网站基线 v3.722；早期音乐壁纸实车成功参考 v3.719（历史用户反馈）；当前车机安装基线为 R42，已有实车日志。
- 四张图、一个 JAR、一套安装和恢复程序。图像 800×480；音乐 28999，系统 29001，收音机 29002，车辆 29003。新增三个图片共用已验证的音乐资源目录，不能按界面名称另选目录。
- 四类计划覆盖九个用户界面：音乐列表、附加曲目信息、音乐设置；系统主菜单、系统设置；收音机播放、电台列表、收音机设置；车辆设置。
- 实车结果：音乐列表、系统主菜单、收音机播放已显示；其余子界面需要覆盖或排查遮挡，车辆设置尚待确认。收音机不是整体失败。
- 作者标识：匆匆那年；保留第三方版权。标识在 JAR 备注、安装和恢复脚本及日志，不改变 Java 类、不得依赖目标系统没有的命令。
- 文件名固定 mh.zip / hf.zip，版本清晰区分；按对应版本使用恢复包。不能声称跨所有固件通用。

## 2. 已知错误与修复记录

| 版本/阶段 | 现象与证据 | 原因、修复与防复发 |
|---|---|---|
| 早期音乐壁纸 | 用户实车反馈直接替换原厂图片失败，补丁方案后来成功 | 复用已验证 JAR + 图片的机制；不得退回盲目替换原厂图片 |
| R28 | QNX Flash 基础文件读写、同步、文件锁、重命名测试通过 | 复用历史 run 46328972792。仅为基础设施测试，不代表 HMI 渲染成功 |
| R09/R30 | 候选资源编号未发现文件名冲突；ABI 检查通过 | 无冲突不等于资源可加载；保留证据，不反复跑相同测试 |
| R37/R38 | 静态调用链 FwHMI -> TerminalContext -> ResourceManager -> HMIRegistry / HMIBundle | R38 实际字节码显示 HMIRegistry 以 imageId / 10000 选择 bundle；29001–29003 与 28999 同属 index 2。不能将新编号分别放入系统、收音机、车辆资源目录。R39 修正为音乐资源目录。文件存在仍不单独证明所有界面实际显示 |
| R40 | 真实候选生成、ABI 和桌面 JVM 图形替身检查成功 | 桌面替身不是 QNX/J9 真机渲染；不可将云端通过标作实车通过 |
| 首次实车失败 | result(20261130-013936): ERROR: payload verification failed；update_run=1；固件匹配 | 失败发生在安装校验阶段，不是四张图片都显示失败。V2 清单校验是改动点，但首次失败具体子条件未独立证实；保留诊断，不编造根因 |
| R41 实车失败 | result(20261130-015001): transaction.sh[60]: printf: cannot execute - No such file or directory；update_run=126 | 新增脚本命令与目标 QNX 环境不兼容。禁止在目标安装/恢复脚本新增 printf；使用实车验证过的输出方式。桌面 shell 通过不能证明目标命令可执行 |
| R42 实车安装成功 | result(20261130-020102): manifest syntax OK；checksums OK；四张 PNG 与 JAR inventory；COMMIT journal/disable/write/receipt/enable/clear；R32_CORE_OK；MUSICSKIN_OK；final_trace 返回 0 | 删除不兼容 printf、清单校验沿用 AWK 风格。R42 安装恢复流程为后续基线；不可无故重写或关闭校验。作者“匆匆那年”已在该日志显示。旧 rotation_diagnostics 是安装前导出的旧 V1 receipt，不能把它当作新补丁运行结果 |
| R42 子界面覆盖 | 实车音乐列表、主菜单、收音机播放成功，若干设置/列表未显示 | 界面由不同 ScreenBag/ScreenFactory 方法创建；没有背景调用与有调用但被原厂图层遮挡应分别诊断，不能混为安装失败。保持成功调用点不变 |
| R43 | run 46339112037 成功，mediaSetupUniversal、tunSetupFM、tunSetupAM 各注入一次，ABI=0 | 仅证实编译、链接检查，不代表实车显示。其他遗漏位置仍需核实 |
| R44 | run 46339681943 已提交，最近查询仍在运行 | mainSKSetupMain、dataPlayerAudioNowPlayingInterAction 为待验收目标；不能预报通过 |

## 3. 以后研发前必须检查

- 先读本日志、统一方案和最新 Actions 结果，再改代码；先核对基线实际文件及哈希。
- 已实车成功且内容不变的功能不重测；仅测试变更及受影响的安装/恢复契约。QNX 工具链不冷重建；有既有缓存才复用，缺失就明确报告。
- 只针对用户确认的媒体、主菜单、收音机、设置页面。禁止为追求覆盖率盲目注入所有 ScreenBag，尤其驾驶辅助、警告、摄像头等无关界面。
- 核对实际原厂方法签名、每个注入点、调用次数、资源编号、路径、层级和原有方法保留情况。深度 500 已在部分界面显示成功，其他页面图层仍需验证；不能无条件提升所有层级。
- 统一 JAR 增长必须先实测最终大小并核对 R42 安装器的实际限制（历史整合代码限制 128 KiB）。若超限先尝试优化并审查限制；不得静默放宽、移除完整性保护或拆成多套安装。
- 修改 JAR 或图片后，重新生成与实际文件相符的清单、长度、校验值；验证内容、清单、安装器、恢复器完全匹配。作者标识也会改变 JAR 文件字节，必须重算。
- 目标 QNX 脚本只使用已验证语法与命令。检查新增代码是否含不可用命令；保留事务、备份、校验和失败回退。
- 交付前区分：代码已提交、云端运行中、编译/静态检查通过、模拟通过、实车安装成功、实车显示成功。没有实际证据就明确写待确认。
- 实车仅在停车、稳定供电下测试；取最新 result、final_trace、必要时 rotation_diagnostics；安装成功后按日志取卡并重启 MMI。无需重复要求已提供文件。
- 不发布未经授权的原厂固件、二进制、个人资料或密钥；GitHub 仅保存研发规则、去标识化的证据摘要和运行索引。历史记录不删除，新增结论注明来源。

## 4. 交接与剩余事项

1. 读取 R44 真实运行结果；核对未覆盖的电台列表与附加曲目信息的原厂方法及图层。
2. 从实际 R42 JAR 增量整合，验证原有成功调用及最终文件大小；R42 安装恢复程序原则上不动。
3. 选定四张奥迪风格壁纸；必要时先使用中文测试图便于定位，正式图需 800×480 且不挡文字。校验并打包 mh.zip / hf.zip。
4. 仅新增界面实车验收；同步更新本日志的实车状态、失败原因及修复。

## 5. 历史证据索引

- QNX R28: https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46328972792
- R03 原厂 screen route: https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46327785704
- R37 静态映射: https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46332795563
- R38 原厂 registry: https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46333196210
- R40 候选: https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46333807923
- R43: https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46339112037
- R44: https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46339681943

今后每轮研发结束，追加：版本/日期、实际修改、失败现象、确定根因或未决假设、验证证据、影响范围和下一步。没有证据的结论不得写成已确认事实。


## 6. R45 整合验收（2026-11-30）

- R44 run 46339681943/job 141588129858 成功：mainSKSetupMain、dataPlayerAudioNowPlayingInterAction 各注入一次，ABI=0。
- 以实车成功的 R42 JAR 为基线，合入 R43/R44 实际候选；增量补齐 dataPlayerAudioNowPlaying、tunSelectFM/MW/AM/LW、tunListFavoriteMainEmpty、tunListAmFmSubmenu，均恰好注入一次。对修改的 R42 类逐方法比对，71 个非目标方法反汇编一致；4 个原有类字节完全一致。完整合并 JAR 为 196902 字节，11 个类。
- 防踩坑：R42 安装及恢复共用的 verify_payload.sh 对 JAR 原上限 131072 字节，新增页面后实际超限。仅对 V2 调至 262144 字节，V1 原上限不变；安装与恢复同步修改。边界测试：V2 262144 接受、262145 拒绝；V1 131072 接受、131073 拒绝；payload 与 receipt 均通过预期判断。保留所有其他校验。
- 主机隔离文件级模拟：实际 R42 包 -> R45 实际 JAR/图片 -> 配套恢复，三个事务均 R32_CORE_OK；原始启动脚本和无关原厂文件保留，新增资产清除。使用原有 Java 批量校验工具。不是 QNX/J9 实际启动或渲染。
- R45 仍保留四张中文测试图，以便判断缺失界面；正式奥迪风格壁纸尚未装入。作者标识保留，日志版本更新为 R45。安装入口、事务核心、恢复核心、Java 校验工具和原四张图均不变。
- 打包复核：压缩包 CRC、原包清单及预期修改项对比通过。打包程序不得直接复用会被写操作修改的 ZipInfo 实例，复制后再写，避免校验原包时产生假 CRC 错误。
- R45 本地主机候选包已生成；新增界面实车显示、完整 J9 运行及车辆设置仍待确认。不将主机模拟标作实车通过。务必配套使用 R45 恢复包，R42 恢复包不能识别超 128KiB 的新 receipt。

## 7. R45 实车反馈（2026-11-30 10:30–10:31）
- 用户上传的 result(20261130-023215) 明确为 R45，固件匹配，清单与校验通过，事务写入 JAR、receipt、enable、clear 完成；final_trace(20261130-023214) 返回0。图片未重新写入，符合沿用上一版测试图的情况。安装前导出的 diagnostics 中 receipt 为旧 R42 的113868字节 JAR，不能当作本次安装后运行证据。
- 照片确认 R45 音乐歌曲列表、附加曲目信息、系统主菜单、系统设置、FM电台列表均正常显示各自背景。R42 FM控制界面已显示，但 R45 未提供同一控制页面照片，不能称本轮回归已验证。
- R45 FM电台详情（96.9 MHz、右侧FM图标、无控制按钮的详情卡片）仍为原厂背景。区别于此前已成功的FM控制页面和本次已成功的电台列表。下一轮只定位该详情页面真实方法及图层；不可假定是某个方法或直接调整全局深度。
- 音乐设置、收音机设置、车辆设置仍缺本轮实车照片。累计6个不同页面有成功照片（含R42控制页），并非9个计划全部完成；电台详情应作为独立页面列入范围，总计10个。正式图去掉测试大字、保证原车信息可读。
- 保留 R45 安装逻辑和作者标识，不动 CarPlay、仪表投屏；仅做新增页面差异验证。

## 8. R45 补充实车照片（2026-11-30 10:32–10:34）
- 音乐附加曲目信息再次显示成功；音乐右下角设置（设置音频文件）首次照片确认成功。
- CAR实际入口为 Audi 驾驶模式选择（经济、舒适、自动、动态、个性化），仍显示原厂背景；已有 carMainWizard/carMainWizard3D 补丁未证明覆盖该实际入口。保留原厂驾驶模式、车辆模型及所有控制/安全提示；只研究可独立调整的装饰背景，不改驾驶模式功能或全局层级。若不能确保分离则保持原厂。
- 累计7个页面有成功照片（含R42收音机控制）；FM电台详情未显示，收音机设置仍无照片。剩余3项为两处未显示、一处待确认。不可把累计成功当作全部R45回归验证。

## 9. R45 收音机设置实车确认（2026-11-30 10:35）
- 用户照片显示 FM 右下角设置页（声音设置、电台名称、删除预设）正确显示“收音机背景测试”。收音机设置实车通过。
- 累计8个页面有成功照片：音乐3/3、系统2/2、收音机3/4（控制页为R42照片）、车辆0/1。剩余FM电台详情与Audi驾驶模式选择页。保留所有已成功入口，驾驶模式只考虑独立装饰背景且必须保持原厂信息可读，不改控制功能。R46尚未验收。

## 10. R46/R47 剩余两页研发
- R46 布局检查 run 46342102841 成功，原厂 FM/AM NowPlayingScreen 位于 TunerScreenBag3，独立于已成功的电台列表、控制与设置页。实际 R45 JAR 增量候选 radio-review.jar 为196907字节，ZIP CRC检查通过；仅 TunerScreenBag3 的 tunFmNowPlayingScreen 与 tunAmNowPlayingScreen 各新增一次原有 NasBackground723 调用；23个非目标方法反汇编一致，另外10个类字节一致。未做实车显示验收。
- 汽车 charismaMain 与 charismaMain3D 返回 ScreenWidget3D；原厂 background 装饰控件默认隐藏并受原厂条件控制；车辆模型另有 ChoiceImageWidget，深度60/59，原厂装饰深度500。不能强行开启已有背景或改变驾驶模式、提示、条件、原厂控件层级。R47 仅生成独立装饰层候选并核对3D add接口；提交3b9b842b00cb47cbbdc8cefe3ded43c34871750c，未验收、禁止把候选标作可安装包。正式车辆图需深色低干扰，确保原车提示可读；不能证实则保留原厂背景。
- 现阶段仍8个累计实车成功，剩余2个；保留 R45 安装恢复流程和作者标识。未交付 R46/R47 安装包。

## 11. R48 / R48A（2026-11-30）
- R47 run 46342560030 失败发生于 javap 对 ScreenWidget3D 的直接方法列表 grep，实际该类 extends ScreenWidget，不能将继承方法未在子类声明误判为接口不存在。R48 修正继承检查并审查 paint/render/has3DBackground；run 46343421021，尚未证实实际显示。
- R48A 以 R45 实际包为基线，仅 TunerScreenBag3.class 改动（FM/AM详情），JAR 196907字节，其他类和 JAR 注释完全一致。三张已选奥迪风格图与一张无汽车的暗金场景图转换为800×480 RGBA，不含测试大字，重新使用原 Java 校验工具生成清单。没有启用新驾驶模式3D补丁；原厂驾驶模式保持。第四图仅预置给已有车辆背景入口。
- 本地实际文件模拟：R45 安装 -> R48A 升级 -> R48A 配套恢复均 R32_CORE_OK，原厂启动脚本及无关文件保留；ZIP CRC、包内差异及脚本语法通过。安装恢复逻辑仅改变版本日志和说明；V2大小上限、所有保护不变。作者匆匆那年保留。R48A 候选仍需实车验证，不能称最终全部完成。

## 12. R48A 实车安装及 R48 云端结果（2026-11-30）
- result(20261130-025949) 显示 R48A 作者匆匆那年、固件匹配、清单及校验通过、JAR和四张PNG全部写入，receipt/enable/clear完成，R32_CORE_OK；final_trace返回0，实车安装成功。rotation_diagnostics(2) 是安装前导出的 R45 receipt（196902字节），不是 R48A 安装后渲染证据。新壁纸及FM详情显示仍待照片确认。
- R48 run 46343421021/job 141600113477 成功，CarScreenBag9 charismaMain3D 注入一次，候选30673字节，ABI=0；父类接口检查通过。仅为编译及静态接口证据，尚未证明3D实际显示或原厂信息完整可见，不进入R48A安装包。

## 13. R48A 实车反馈与 R49 主菜单/3D审查（2026-11-30）
- 用户确认 FM电台详情已显示壁纸、正式壁纸整体可以。累计9个页面背景成功（跨版本累计，非全量本轮回归）。主菜单照片显示标签、选中框和壁纸存在，但原厂图标不可见；驾驶模式仍原厂。需修复主菜单图标显示，不能标记主菜单完整验收。
- 从实际 R48A JAR 反汇编确认 mainGroupsWizard 原厂 ButtonWidget3D、WizardWidget3D及资源编号和事件调用保留，新增 NasBackground723.add(29001,500) 为普通装饰层。3D与2D合成遮挡为优先假设，非已证实根因。不得通过全局深度修改影响其他页面。
- 本地制作 menu-fallback-NO-INSTALL.jar，仅将该主菜单的10字节背景注入替换为空操作，保留原字节偏移；21个其他方法反汇编一致、10个其他类字节一致、ZIP CRC通过。仅作为原厂图标恢复对照候选，未经实车，不作为正式安装包。第一次ASM全类重写导致非目标方法常量池索引变化，改用精确偏移修改后消除差异。
- R49 提交 d44465bc4366b2733da977279b749b51783f3791，专项检查3D图标/背景合成接口，只输出接口摘要；不重跑QNX基础或已成功页面。先恢复原厂图标可见性，再考虑公开且许可允许的新款图标资源；不得直接套用不同代车机的3D模型，不改旋钮事件、原厂驾驶模式及提示。驾驶模式继续保留原厂，直到独立装饰背景可验证。

## 14. R50 两个3D页面透明装饰候选（2026-11-30）
- R49 run 46345602432/job 141607040903 成功。实际接口摘要确认 AbstractWidget.setOpacity(float)、Composite.setOpacity(float)、ScreenWidget3D.has3DBackground()、IEngine3D.startBackgroundLoading(int) 等。没有证据表明原厂3D引擎接受任意PNG作为场景纹理；勿盲目替换3D资源或全局改深度。
- 基于实车R48A实际JAR，R50主菜单仅将 mainGroupsWizard 的一个 NasBackground723.add 调用转到独立 NasMenuBackgroundR50，壁纸控件透明度0.25，沿用29001与深度500。反汇编忽略常量池编号后仅此一处调用变化，另外10个原有类字节一致。主机Java实际helper测试确认主菜单透明度0.25、旧系统设置helper仍为1.0、空值及类型异常保护有效。候选198402字节。
- R48加密候选已取回、解密，CarScreenBag9.class SHA256与原云端报告一致；R50另对实际R48A CarScreenBag1.charismaMain 新增一次29003/500独立装饰调用，并将已有CarScreenBag9.charismaMain3D的独立helper透明度调整为0.10。CarScreenBag1其他24个方法反汇编一致；其余类无改动。主机Java验证helper的编号、深度、透明度及空值保护通过。
- 合并审查JAR为229124字节，低于现有V2 262144上限，ZIP CRC通过。实际原厂3D图标/车辆模型、选择及警告可见性尚未证实；普通Java替身不等于真实3D合成。此轮不交付安装包，不声称恢复图标或完成驾驶模式；若不能验证安全显示，保留原厂驾驶模式。后续需一次性针对两个页面做停驶状态验证，必要时先恢复原厂图标。新款白色线条图标仍待资源许可、位置和动态选中状态适配。
- 本地可复用候选生成器：/tmp/r50/MenuOpacityR50.java、/tmp/r50/CarDecorationR50.java；审查产物 /tmp/r50/combined-NO-INSTALL.jar。该路径是本轮本地环境，不保证跨环境持久。已保存源代码逻辑和证据，禁止重跑旧QNX基础检查。安装恢复流程和四张正式壁纸未改。作者匆匆那年保留。

## 15. R51 主菜单独立测试包（2026-11-30）
- R51 以实际R48A为基线，仅使用R50 menu-review.jar（198402字节），仅 SystemScreenBag1.class 修改并增加 NasMenuBackgroundR50.class；其余10个原类、JAR备注、四张PNG完全一致。主菜单背景控件透明度25%，系统设置不变；车辆驾驶模式保持R48A原厂，不合入未验证的R50车辆候选。
- 实际文件检查：ZIP CRC、清单重算、包差异与全部shell语法通过；隔离主机实际脚本模拟 R48A -> R51 -> 原厂恢复，三个事务均R32_CORE_OK；原启动脚本和无关文件保留。Java -Xverify:all 替身测试输出 MENU_ALPHA_PASS / SYSTEM_SETUP_UNCHANGED / EXCEPTION_GUARD_PASS。不是实车3D图标显示证明。
- 已生成 R51 mh.zip/hf.zip 主菜单专项候选，配套恢复包保留原有逻辑。只有主菜单显示需要验证，其他页面不必重复。车辆3D候选仍无真实显示证据，保持原厂；后续不能以ABI通过代替显示验收。
- 公开 oneaudi/audi-icon README 提供16/24/48px与24px active样式，但公开仓库未找到明确再分发授权，暂不将其资源装入软件包；优先恢复原厂动态选中图标，不把静态图标画在背景上。来源 https://github.com/oneaudi/audi-icon 。

## 16. R52 统一新款A6L风格（2026-11-30）
- 用户确认统一方案：音乐银灰轿车与音波，系统纯科技空间，收音机银灰轿车与广播弧光，车辆无第二辆车；九个白色线条图标、金色选中，保留原厂动态交互。
- 实际生成并裁切第四套AI概念设计为四张800×480 RGBA PNG（非奥迪官方照片，不能证明精确C9外观）；去除拼图边框。28999/29001/29002/29003 分别444522/388298/457770/372169字节。系统页不再放汽车，降低干扰。
- R52 mh.zip 基于R51实际包，JAR逐字节相同，只有四张PNG、清单、版本日志、说明改变；hf.zip仅版本日志及说明改变。原Java校验器重算清单；ZIP CRC、预期差异、shell语法及隔离主机 R51 -> R52 -> 恢复模拟三次R32_CORE_OK，原启动脚本和无关原厂文件保留。没有增加QNX命令或资源编号。R51主菜单透明度25%仍待实车，驾驶模式保留原厂，第四张预置未启用。没有声称3D实际渲染验证。
- 原创九个图标设计稿完成，正常白/选中金，每种SVG与48/96px透明PNG，共54资源；另有预览图，已验证尺寸、透明角及ZIP完整性。不是原厂提取；独立设计包，尚未接入车机，不改变原厂事件。图标资源及动态选中状态适配、驾驶模式独立背景仍待解决；不重复测试已成功功能。

## 17. R53 一次性验收准备（2026-11-30）
- 用户要求不要分批实车测试，先统一完成菜单与驾驶模式。R52不作为新的实车测试要求。
- 本轮重新核对实际R52 JAR与既有R50合并审查JAR：仅CarScreenBag1改变，新增CarScreenBag9及NasCarDecorationR48两个类，其他类无差异，229124字节，CRC通过。仍不代表车辆界面可见性验证。未发布安装包。
- 实际mainGroupsWizard有14个ButtonWidget3D，九个目标身份为car/breakdown/smartphone/tone/tuner/media/nav/online/tel。charge/info/carPlay/androidAuto/baiduCarlife保持原厂。所有按钮共享8047，charge与car还共享其余数组；不能把这些位图直接视为独立图标或盲目覆盖。新增R53_ICON_BINDINGS_REVIEW.json记录实际身份及原始位图数组，动态选中状态和3D绘制路径仍需核实，不使用固定坐标模拟。
- R53 workflow b7c77f48687438d645206e47dcedd57a8aa7d860 / run 46349115078，stage2和app70并行检查原厂场景资源与真实图标绘制入口，只输出元数据，不发布原厂二进制。不重新编译QNX基础，不改已成功功能。R53尚在运行，未声称通过。

## 18. R53 结果及 R54 定向资源检查
- R53 run 46349115078 两个任务成功（app70 job 141618276771：6484个文件、127个匹配路径；stage2 job 141618276967：423个文件）。从实际报告确认 ButtonWidget3D.render 未调用任何位图绘制方法，WizardWidget3D.render 调用标签、选择框、提示相关方法，IEngine3DWizard 提供 initializeWizard/updateFunctionState/setFocusedFunction，但未发现自定义图标纹理接口；普通 ButtonWidget.getCurrentImage 路线不能直接套用。原生引擎资源位置与格式仍待确认，不能视为图标修复完成。
- app70 实际报告存在 mainGroups9AsiaCnASI.wlc、charisma5_MIBHigh3D 等系列布局（具体运行时选择尚未确定），资源统计包含 kzb、3ds、scs、esd 等格式。本地实际验证 R52 icons_design.zip 的九个身份、正常/选中、48/96两种尺寸共36张 RGBA PNG，尺寸和透明角、ZIP CRC通过，未接入车机。
- R54 提交 bdcb60bb64d63f4e091a86d0f032aa687e57973b，单独检查 app70 场景容器头和目标布局结构，不重编QNX，不上传原厂二进制，不修改车辆控制代码。尚未获得运行结果；没有新安装包，仍按一次性验收目标。

## 19. R54 结果与 R55 功能编号绑定
- R54 run 46350859535/job 141623810224 成功。实际报告列出36份目标布局，mainGroups9AsiaCnASI.wlc 为543字节、charisma5_MIBHigh3D.wlc 为403字节，均以 AC ED 00 05 开头（Java序列化流），不是可直接编辑的XML。eso/content.kzb 为53119874字节，头为 .KZB；发现该容器不等于已确认它保存当前主菜单图标，未修改或重新打包该容器。
- 实际 R53 反汇编摘要显示 WizardWidgetD4.initLayoutProperties 使用 getButtonPositions/getIconScaleFactors 并设置原厂按钮坐标与缩放；WizardWidget3D 有 getButtonCenterX/getButtonY、focus 及标签绘制逻辑。可评估只读复用这些数据的独立装饰绘制；不能认为普通 ButtonWidget.render 已在3D页面调用。
- R55 从实际 mainGroupsWizard 反汇编确认九个 function ID：1003 car、1004 telephone、1005 connect、1007 navigation、1008 media、1009 radio、1010 sound、1011 assistance、1012 phone_interface。1002/1006/1013/1014/1015 和未知ID不接管。新增 MenuIconStateR55.java 与 TestMenuIconStateR55.java，仅独立身份、可见/启用/焦点到实际PNG文件的映射，尚未连接绘制或修改目标JAR。实际 javac --release 8 / java -Xverify:all 运行输出 R55_IDENTITY_ASSET_PASS cases=46080 stock=8；同时检查禁用状态不接管。测试仅证明映射及资源匹配，不是车机显示验证，也不证明所有布局组合存在于原车。
- 下一步必须完成独立绘制接口和图标资源装载，不能以更多静态扫描代替实际渲染候选。车辆仍保留原厂控制、模型、警告；R50 车辆透明装饰审查候选未实车验证。仍无统一可安装新版，不要求用户分批上车。
## 20. R56 复用开源 KZB 工具（2026-11-30）
- 用户要求复用其他 GitHub 项目，找到 Toprr/audi-a6-a7-c7-mib2-high-diy-info-database-carplay-cockpit-overlay-vehicle-data-3d-car-model-kzb-mods（GPL-3.0，固定提交9585ea88907411958a58ebb01e89b3c452abc73c）。实际阅读 docs/03、04、05 及 tools/kzb/kzb_dir.py、kzbpng.py。作者在欧洲版 K3663_1 实车验证主菜单汽车图标和车辆模型。汽车图标为 content.kzb 内两张 PNG，按路径定位、保持原尺寸/格式/字节长度、原目录不移动。驾驶模式的车辆模型成功不等于背景成功。不要套用欧洲版固定索引、偏移或整包；遵守GPL及第三方资源许可。
- R56 提交15e490780eb829ce46db5da25462ee6016b4bdf5，直接运行上游固定版本目录解析器，对中国版原厂 content.kzb 枚举菜单PNG和驾驶模式背景候选；仅对已明确名称的汽车图标两状态使用R52原创图标做等长替换专项验证，验证像素、目录及非目标字节完全一致。候选只在runner临时目录，不交付原厂文件、不改车机。任务状态：[{"id":46351890330,"status":"queued","conclusion":null,"url":"https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46351890330"}]。仍需检查原厂背景合成遮挡以及其余八个图标的准确路径。未验证真实显示，不宣称已解决或交付。

## 21. R56 实际结果及 R57 三路并行（2026-11-30）
- R56 run46351890330/job141627088951：上游解析器成功识别中国版 KZB 5668条资源、1222个目录、0个数据区重叠。替换证明在 Python 第32行（假定 PNG IEND 位于条目末尾）断言失败；不能称图标替换成功。R57 改为逐PNG块解析并验证CRC、定位IEND、保留原条目尾部字节，不取消保护。
- 实际 R56 inventory 确认汽车、媒体、导航、电话、音效、收音机、道路救援、智能手机的16张普通/高亮PNG名称与尺寸；Audi connect 尚未确认真实路径。驱动模式候选含 CharismaRing、CharismaSelector、CarMenuBackGroundLabel 等，不能把选择器直接当壁纸替换。
- 按用户要求，R57 提交24b9b1d1f51b0445177cd504f335597bca952c06，矩阵 max-parallel=3，独立 icons/drive/recovery。icons 用已确认的8组名称及原创图形做等长替换证明，另列 connect 候选；drive 只定位独立背景材质、纹理及尺寸；recovery 做主机字节恢复及错误基线识别检查，不冒称 QNX 真实事务测试。原壁纸安装器尚不支持 KZB 文件，需专门事务备份、空间与回滚方案。没有上传原厂完整二进制，没有交付可安装包。最终合并必须依赖上述结果，不能提前标记完成。任务状态 []。

## 22. R57 触发修复
- 查询发现原提交的 push paths 仍指向 R56 文件，导致三个任务未触发，之前的提交不能视为已运行。已核对 R56 实际 artifact 的固件 SHA256 与 R57 固定校验一致。修正提交 7ac7c48aa1365d7cd22d8537dd19f8682fbb4c41；真实 run 46352725492 已创建，icons/drive/recovery 三项均 queued。尚无测试结果，不交付新包。

## 23. R57 首次运行失败及边界修正
- run 46352725492 三个任务均已实际运行但失败。icons 0/16；drive、recovery 均报 ValueError: missing IEND；之前排队不是最终状态。核对上游固定提交 tools/carlook/stage1b_menu_icon.py，原厂PNG条目应从 off+4 开始读取 size 字节，而R57误将4字节前缀包含在size中，导致读取末尾少4字节。此为根据源码和实际错误定位的共同候选根因，修复后尚待运行确认。
- 提交661a199d189110e72d58621d726d91b31747a79a：统一按上游读取跨度修正三个任务，附加下一条目边界保护，保留PNG CRC、等长与非目标字节检查；drive逐资源报告异常并提前保存诊断。最新运行状态 [{"id":46353296684,"status":"queued","conclusion":null,"url":"https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46353296684"},{"id":46352725492,"status":"completed","conclusion":"failure","url":"https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46352725492"}]。没有修改实际车机，没有新安装包。

## 24. R57修复后结果及R58/R59增量任务
- run46353296684：recovery job141631501555 success（主机字节恢复证明，非实车事务）；drive job141631501404 success（256张PNG、2345场景/材质/纹理候选，image_errors=0）；icons job141631501602 14/16 等长替换成功，两个失败目标 media_enabled、nav_enabled 在R56实际报告为RGB，其余要求RGBA导致断言。共同PNG截断问题已实际修复。
- R58提交072d0b93a2af880468cf5d74586cfb6674aa2dc0，单独处理两个RGB原尺寸/原色型/原透明色键及MWOnline.png、MWOnlineHighlight.png两张候选，输出角像素和原格式供审查，不能将RGB实底效果或connect映射提前视为已批准。前14张不重测。
- R57 drive报告定位AU571_PA_CharismaView_Leftsided及Rightsided的CarLocator/CarMenuBackground节点，以及Carmenue_Background等材质/纹理。R59提交58696e8f22167b7b1c1af14892079fe958512919只分析这些已确认存在的节点与引用候选，不改原厂模型/驾驶控制/警告；对齐整数匹配不能代替语义验证。
- 上游 docs/06 已核对：其安装模式要求原厂/改后指纹、备份、空间、临时文件校验和同文件系统原子替换、恢复只读挂载。须把这些适配到已有事务，不套用欧洲版固件或跳过签名校验，不覆盖仪表投屏。KZB新安装事务尚未完成。当前真实运行 [{"id":46353915955,"status":"in_progress","conclusion":null,"url":"https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46353915955"},{"id":46353782954,"status":"in_progress","conclusion":null,"url":"https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46353782954"}]。没有发新包。

## 25. R58/R59结果与R60合并审查
- R58 run46353782954/job141633030046 成功，4/4等长替换；与R57合计18/18文件格式验证通过。实际下载R58报告及PNG，确认MWOnline普通/高亮为RGBA；media_enabled为RGB 65×66白底，nav_enabled为RGB 80×50灰底，均无透明色键。实际预览显示媒体白线几乎消失、导航出现灰色矩形，不能标记视觉通过。暂保留这两张原厂RGB，避免不可读；其余16张RGBA进入合并审查。MWOnline实际使用仍待实车，未承诺图标遮挡恢复。
- R59 run46353915955/job141633457090 成功，4个AU571/S驾驶模式CarMenuBackground节点末尾均指向580；Background_Material指向5512，Carmenue_Background指向5517及5480，CarMenuBackGroundLabel指向4948。实际报告只证明引用候选，未证明哪张纹理独立服务驾驶模式。
- R60提交0fb0e9b4e72528c797dae4c453b308d99a2b586e，直接复用R57/R58 artifact中的实际候选PNG，不重画已通过图标；进行16张RGBA合并的非目标字节保护、原RGB保留及实际type120->500解析、材质和共用场景核对。运行 [{"id":46355044067,"status":"queued","conclusion":null,"url":"https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46355044067"}]。没有修改驾驶控制/提示或交付新包。KZB事务安装、回滚和实际主菜单合成仍未完成，不以文件验证替代实车显示。

## 26. R60通过及R61图标合并
- R60 run46355044067/job141637078002 成功：16张RGBA合并候选非目标字节不变；两个RGB原资源保持。实际下载报告确认驾驶模式4个AU571/S节点指向mesh580 /Mesh Data/pCylinder1，材质456 /Materials/TexturedMulti/Carmenue_Background；共19个场景使用该mesh（18个不同车型/左右舵CharismaView及EnergyFlowView_RSe）。因此不直接修改共享mesh/材质，避免影响能量流等非目标页。此前R50独立低透明度装饰仍为未验证候选，不宣称驾驶模式背景已接入。
- 本地从实际R57/R58/R60报告及R52原创图标资源生成18个等长PNG槽；媒体普通状态改深灰线条配原白色底、导航普通状态改白线配近似原灰色渐变，保留RGB色型、尺寸；媒体65×66/13037字节，导航80×50/12151字节。18项PNG编码、解码像素、字节长度及偏移不重叠检查通过。RGB不具透明度，仍需真实车机显示验收，非已证明无矩形底。
- R61提交ae5e9ae14caffb7f688084e32e39598721c27dc8，复用已通过的16张RGBA候选和修正后RGB设计，使用固定中国版原厂SHA256与每槽原始SHA256验证，18槽合并、非目标字节一致、逐槽还原后完整原始SHA256验证，仅输出原创替换槽和元数据。运行状态 [{"id":46355953112,"status":"in_progress","conclusion":null,"url":"https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46355953112"}]。未完成真实QNX安装事务，未交付可安装包，保持原车模型、提示和其他已成功功能不动。

## 27. R61完整合并及R62并行任务（2026-11-30）
- R61 run46355953112/job141639963929 success，真实18个PNG槽等长合并且逐槽恢复原始文件字节完全一致；输出原创替换槽及结果清单。候选SHA256 6c3bfe5710aa0d056f7580ea320f2fc8d7ec9d38b27e5b7c8a06da5bb7d75404，原始 c5206df5814e48e5f521203ac18cc72ed136afaa06f7fef8f285e64a42a2111e。下载artifact15348522239核对18槽。实际渲染及主菜单遮挡未证实。
- R62新增KzbStageR62.java（8bd25b2f73813815280cf5eda633b5120c006278），只读原厂文件，核验固定原始SHA256、每槽边界与前后SHA256，在全新独立临时文件中合并，检查最终SHA256；错误不替换源文件。不是实际QNX安装器，J9 SHA256 provider/旧字节码兼容、空间、挂载、全包事务回退仍需处理。R62 workflow a02c59486d1a1162a1a5e28775dd6cd272046d6a，run46356462317，两个独立任务并行：stage job141641593049正在取固件；drive job141641593229通过共享材质保护与10%叠加的条件性对比度模型检查，不等于真实Kanzi显示验证。保留原厂警告、模式控制及共享mesh580；没有生成可安装包。
- 本轮本地复核实际R52 JAR和R50 combined：仅CarScreenBag1改变，新增CarScreenBag9和NasCarDecorationR48，其他原类字节一致，JAR 229124字节、CRC通过；无需重做既有helper测试。驱动显示待实车验收；用户要求一次性测试，不再单独发中间安装包。

## 28. R62实际结果、R63增量兼容与紧凑恢复
- R62 run46356462317 两项实际通过：stage job141641593049 输出 R62_STAGE_HOST_PASS、R62_FOREIGN_AND_CORRUPT_REFUSED、R62_ATOMIC_RESTORE_HOST_PASS；drive job141641593229 对比度模型检查通过。均为主机证据，不代表真实J9或驾驶模式显示。已完成的18槽合并和壁纸不再重新研发或重复测试。
- R63新增独立 SHA256（96213a1787f8860db49de2ed0202da66782b9654），本地主机将class版本设为46后经 java -Xverify:all 验证14组输入与标准SHA256完全一致。改用已通过R62的 staging逻辑，固定原厂与目标完整指纹（e18443148757879a548fe5a8eac937d0b10f8294）。无需假定老J9存在SHA256 provider。class版本和主机验证不能等同实际J9 ABI兼容。
- 新增 KzbUndoR63（2a9654ca73ba22d1fd190a1f6d9ddb54d1c5cd88）：备份18个原厂槽共201073字节而非53MB原文件；核验完整原厂哈希与每槽哈希，恢复只生成新临时文件，要求完整备份标记与最终原厂哈希。尚未接入车机事务。
- R63 workflow提交9e59facfdd007da3b02d0b48c025cbf1e33ccc8b，只测试新增旧格式类、紧凑备份/逆向恢复及损坏备份拒绝，复用R61既有槽。运行状态 [{"id":46357252941,"status":"queued","conclusion":null,"url":"https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46357252941"}]。仍需QNX文件系统事务、原厂菜单遮挡和驾驶模式真实显示验证，未生成安装包。用户要求避免重复测试，后续只检查新增及受影响部分。

## 29. R63实际通过与R64新增事务接入审查
- R63 run46357252941/job141644124765 success：major version 46 三个类，R63_BACKUP_OK、R63_STAGE_OK、R63_UNDO_OK、R63_COMPACT_RESTORE_EXACT、R63_CORRUPT_AND_INCOMPLETE_BACKUP_REFUSED。主机以实际固件验证201073字节槽备份和完整原厂还原，未验证实际J9运行。已有资源及恢复算法不重测。
- R64 新增 KzbVerifyBackupR64.java（7cb44902b8a44cdaff81c841d74805bcdf7246fb）验证既有紧凑备份；kzb_transaction_r64.sh（f18d1fbf1568f1a631480f4dba225bedbc4eb923）仅为待审查固定路径接入钩子，原厂/目标哈希、备份、临时空间、文件权限/所有者与原子重命名保护。拟在原R52预检后执行preflight、可写挂载后prepare、原R32 journal/disable/asset verify后且receipt/enable前commit。现有R52安装/恢复ZIP未改，legacy remove分支、断电时残留不完整备份/临时文件、真实QNX df与ls输出、最终跨组件事务和真实J9仍需解决；故不发安装包。恢复后保留紧凑备份证据。不能用旧hf单独恢复新KZB。
- R64 workflow 5182ab801f0dcc65d7b0918689eee56209140ba9 只验证新增shell钩子模拟及新备份验证器的合成数据，不下载固件、不重复运行R63或先前资源检查。真实运行状态 [{"id":46357849194,"status":"queued","conclusion":null,"url":"https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46357849194"}]。车辆3D实际渲染仍未验证，保持原厂提示及控制不改。

## 30. R64实际通过与R65跨资源事务接入（2026-11-30）
- R64 run46357849194/job141646017320 success：R64_HOOK_MOCK_PASS、R64_BACKUP_VERIFIED、R64_BAD_BACKUP_REFUSED。仅模拟钩子和合成备份验证器，不是QNX实机验证。
- 本地读取实际R52 mh/hf ZIP，确认两者 transaction.sh SHA256均为675d947ea4d72ffb9faa11748a9ea11da29531f62a4ec14a4e97cbe653a0b538、transaction_core.sh SHA256均为0db91b5020cc37cebcd7b5b1a42f0fad40f6465c6b01b0e670e78e548c4e055a。R65集成脚本提交ed96de09914bdcc646dc5556ac17c8b21b6eb5e4，固定基线和锚点，预检KZB、legacy恢复拒绝未知组合、prepare、在原R32 journal/disable/asset verify后且receipt/enable前提交KZB。只生成本地审查目录，sh -n通过，未改R52原包。原驱动模式R50候选JAR复用229124字节，原Java校验器生成新清单，四PNG不变。未把R65脚本写入可安装SD包。
- 本轮专项模拟实际R52已安装快照和实际R50候选JAR，使用原事务核心、新增接入点、模拟KZB提交后端，测试提交前失败后继续、提交后失败后继续、提交后失败后恢复三种情形均输出 R65_NEW_SEAM_PASS，确认失败时journal保留且HMI启动注入禁用、继续/恢复后符合目标状态且无关文件不变。初次测试夹具的原厂启动锚点顺序错误，已改用原edit_bootclasspath.sh生成夹具后通过；不属于车机错误。此轮未重跑旧资源校验及R63算法。仍缺实际J9/文件系统行为（特别是df、ls权限、暂存残留及配套恢复路径）与3D实际显示证据，不能当作完整车机安装验证。无新可安装包。下一轮应只做真实适配边界和配套包审核，不再增加无关的模拟轮次。

## 31. R66 目标车机兼容性专项
- 用户要求先完成车机兼容性，不重复已验证资源。重新查 R28 run46328972792：flash job141554160754 success，真实QNX 6.5模拟内核文件读写、fsync、锁及rename通过；两个block任务失败，不能把flash结果当作实际车辆/mnt/app文件系统全验证。本轮不重编QNX或重跑这些检查。
- R66 workflow提交fae446dce73932a01d8f22cb9e332dd6faf92223，实际run46359011335已启动。仅取目标中国版stage2/JXE，编译四个新增Java类并核对实际JXE引用，列出新增依赖df/ls及J9等文件的存在证据。先前R63/64/65主机验证不再执行。结果只能证明静态兼容/命令资源证据，不能宣称真机J9执行、df实际输出或Kanzi渲染。原R52包未改，尚未交付新安装包。

## 32. R66通过与R67单项空间续装修正
- R66 run46359011335/job141649660210 success，目标JXE checkrefs 0 problem(s)，df、ls、sync、chmod、mv及j9文件存在。复用已有QNX文件操作及R61-R65测试，仍属静态兼容证据，实际J9运行、df输出和Kanzi显示待实车。
- R67修复完整目标暂存文件已存在仍需额外60000KB空间的问题，仅对已验证目标暂存文件放行，其余保护不变。源码fdd89c65da43dd0f06c627c38e0804fcf55ec2fa，workflow 1dfc91a14cbad15bfbd17ba10e988b5dd1de7f6f，run46359605633成功，仅新增低空间续装分支及拒绝未知暂存检查，不重跑旧测试。未生成最终包。

## 33. R68 配套验收候选实际打包（2026-11-30）
- 使用本地实际 R52 mh/hf、R50 combined JAR（229124 bytes）、R61 artifact15348522239 的18个替换槽（201073 bytes）及 R65 固定基线集成脚本；四PNG原样保留。R67 hook及4个Java源码逐一与GitHub blob SHA匹配，编译4个class并设major46，沿用R66静态ABI及R63-67测试证据。没有重跑旧测试、没有写车机。两包共用同一manifest/helper/hook/transaction/core，hf仅用车机备份、不携带18个新槽。保留原SWDL组和marker及校验，发布识别改R68，FinalScriptMaxTime从300增至900以容纳大资源校验（实车耗时及接受性未验证）。
- 本地实际生成 /mnt/data/r68_final/mh.zip（1999209 bytes，SHA256 e4fbf73144f623dd6aa00633785d334fda2694ebc9a99939cd8cf871504fcd14）及 hf.zip（47655 bytes，SHA256 be7ea2c08c4f5193716d11d1147fdcd93fc7a183f7bc487f13a7535cbbb17987）。R68_PACKAGE_PAIR_PASS 18 201073：ZIP CRC、实际增改范围、helper class版本、shell语法、SWDL final脚本与marker SHA1、18槽长度及哈希、两包清单/脚本一致性通过，非完整实车流程测试。原R52和旧包未覆盖。
- R68仅限 MHI2_CN_AU57x_K1006_2 / MU1005 固定JXE/KZB指纹，配套候选，非正式发布。真实J9执行、QNX df/权限行为、Kanzi图标/背景显示、全断电恢复未验证；不完整备份或暂存将拒绝执行，需保留日志和文件、不可强制安装或混用旧hf。需要至少60000KB临时空间（完整目标暂存可复用）。停车保持供电，单独解压空白SD卡；成功日志后取卡重启。用户最终仅需一次实车验收，异常应停止并回传日志。保留原车3D模型/驾驶控制、CarPlay和仪表投屏代码，不声称真实显示已经成功。

## 34. R69 实车验收前对照审查与单项恢复修正
- 实际打开 /mnt/data/r48_preview/mh.zip、/mnt/data/r52_unified/mh.zip、/mnt/data/r68_final/mh.zip/hf.zip 以及实车 R48A 日志 result(20261130-025949).txt、final_trace(20261130-025949).txt，确认真实日志 R42 checksums OK、5个资产写入、R32_CORE_OK、update_run returned 0。R68与实车R48A对比：SWDL入口、finalScript.sh、update_run.sh、原校验程序不变；原11个类中仅CarScreenBag1、SystemScreenBag1改动，新增3个独立装饰相关类，其余9个类逐字节相同。旧R48A并未证明新图标和驾驶模式显示。R68 ZIP CRC通过。
- 发现新风险：在首次KZB备份或暂存中断时，即使完整原厂KZB尚未改动，R68恢复预检也会拒绝旧背景恢复。R69仅增加MODE=remove且完整KZB原厂SHA256匹配时提前返回，保留不完整备份与暂存不动；prepare/commit原有同指纹无操作分支保持。已修改KZB或未知指纹仍要求原安全检查。主机专项模拟 R69_STOCK_RESTORE_WITH_INCOMPLETE_BACKUP_PASS、R69_MODIFIED_AND_UNKNOWN_STILL_REFUSED 通过。未重跑已通过资源/算法/QNX旧测试。
- 本地实际生成 /mnt/data/r69_final/mh.zip 1999418 bytes SHA256 6913dca11deb4909cef857929ef527fd1e2b4687b09ef92e0f09932def673ac5；hf.zip 47864 bytes SHA256 36185b057a71b1f0b11606f5fb5e661547f385eec350615b113086d2a91bf5cf。与R68相比两包各仅变更恢复钩子、事务版本显示、metainfo版本、README；全部payload、JAR、18槽、校验器、原事务核心与SWDL启动代码逐字节不变。R69_PAIR_DELTA_OK、shell语法及ZIP CRC通过。R68保留未覆盖。R69为配套实车候选，不保证实际J9完整执行、空间输出或3D渲染，也不保证断电后所有状态可自动恢复。已修改KZB且备份/暂存不完整仍会安全停止；保留日志，不强制写入或混用旧包。原车驾驶控制、CarPlay、仪表投屏不修改。

## 35. R70-A 用户选定方案A黑金商务夜景壁纸
- 从用户选定的实际方案A概念图裁去标题和边框，按各功能焦点裁剪并适配800×480 RGBA：28999音乐（汽车+声波）、29001系统（商务夜景留白）、29002收音机（广播波纹）、29003驾驶模式（无车辆展厅，保留原厂模型）。未生成不同构图，不修改九个图标及JAR或安装逻辑。
- 实际本地生成 /mnt/data/r70_a/mh.zip 2040050 bytes SHA256 da7c3a6157e06bc675d68dac4e43e5f1483aa1915c4aefd3d4de0ce2a92882bb；hf.zip与R69逐字节相同 SHA256 36185b057a71b1f0b11606f5fb5e661547f385eec350615b113086d2a91bf5cf。ZIP CRC、4图尺寸色型及POSIX cksum、manifest与恢复配对通过 R70_A_DELTA_PASS；与R69仅四PNG、rotation.manifest、README、metainfo显示版本变更，旧SWDL marker及程序原样保留。主菜单25%和驾驶模式10%候选叠加效果仍需实车确认。本轮不重测已通过程序或云端固件。预览 /mnt/data/r70_a/preview.jpg 为实际背景原图拼图，不是车机渲染。

## 36. R70-A 实车日志与R71-A元数据修正
- 用户上传 result(20261130-060754).txt、final_trace(20261130-060754).txt、rotation_diagnostics(3).txt。真实车机 firmware/J9/旧校验均通过，R63_BACKUP_OK、R64_BACKUP_VERIFIED、R63_STAGE_OK，随后 R64 file metadata mismatch; no write、ERROR: KZB prepare、update_run returned 1。已安装receipt仍是旧JAR 196907；本次停止在正式KZB提交与普通资产事务之前。实车J9新helper及紧凑备份/暂存已实际成功，未证明新界面渲染。原厂/暂存具体权限、UID/GID未记录，不能断言具体哪一字段不同。
- R71-A仅修复KZB临时文件权限匹配：不再固定chmod644，严格解析原厂ls -ln普通权限及数字UID/GID，必要时仅对已验完整目标哈希的暂存文件chown，再chmod原权限并逐项复核，提交前再比对；若解析、所有者或权限不能匹配则安全拒绝。新增日志输出原厂和暂存实际元数据。保留R69恢复保护和R67已验证暂存续装逻辑，不删除实车已有备份/暂存。Linux专项测试7种权限(444,555,640,644,664,755,775)及不同UID/GID通过，特殊权限拒绝；未验证QNX实际chown可用性及具体ls输出。
- 实际生成 /mnt/data/r71_fix/mh.zip 2040750 bytes SHA256 725ae4a18ff6b841b8116941817c03e9e56d23d377acebf9b23b9748f2cf77ad；hf.zip 48440 bytes SHA256 5fe0dd4f3e6e7a3ae491038bad650c6095e1d9584d2c13bcc14ad600d9cdc844。两ZIP CRC及配对通过；相对R70-A只变更kzb_transaction_r67.sh、transaction.sh版本输出、metainfo2显示版本、README。JAR、4张方案A壁纸、18个图标、Java校验工具、事务核心及SWDL入口不变，不重跑旧测试。安装需停车稳定供电，使用干净SD卡，保留匹配恢复包，失败保留日志不要强制写入。未验证R71-A真实车机元数据匹配及最终显示。

## 37. R71-A 实车安装成功及两处3D遮挡
- 实车 result(20261130-061745).txt：原KZB 777 uid/gid0，暂存644，匹配后777，R71_METADATA_MATCH_OK、R64_KZB_COMMITTED、R32_CORE_OK、MUSICSKIN_OK；final_trace returned 0。安装/J9/KZB写入实车验收通过，不再重复。
- 用户实车照片 IMG_0631/IMG_0630：主菜单9个文字正常而图标不可见；驾驶模式新展厅背景已生效，原厂3D车辆不可见。R50的25%/10%效果未达到预期，不能认为KZB图标替换或3D模型绘制已视觉验收。原厂控制逻辑不动。其他页面不因本次问题修改。
- 已复用R53 render-routes确认独立3D引擎绘制图标/车辆，Java DecoratorWidget 独立2D composite。R72 workflow 3d8207549e6443a2307f0d2f9d66738301849b50 并行检查目标原厂compositor的透明度/层级关键调用及KZB原生背景引用、共用范围，禁止共享模型及材质盲改。只处理新实车问题，不重测旧安装、图标等长或旧壁纸。运行 [{"id":46365866412,"status":"in_progress","conclusion":null,"url":"https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46365866412"}]。未生成新车机包，先确认绘制路径，必要时仅取消两个遮挡背景以保留原厂显示。

## 38. R72实际完成与R73原生背景专项
- R72 run46365866412 两job均成功。实际下载15352681856 compositor和15352397608 native报告。DecoratorWidget.initializeDefaultComposite调用Composite.setOpacity，AbstractWidget.setOpacity记录opacity；ScreenWidget3D.paint独立调用IEngine3D.startRendering，render走2D父层及topbar。真实R71照片覆盖仍存在，故不再猜测调整opacity/depth，不能以Java调用证明跨渲染层透明效果。R72 KZB报告确认中国版MainWizard2D*_cn_9材质引用各纹理，Car_Menue_Texture与Carmenue_Background绑定；部分图标资源（特别online等）是否实际对应已替换PNG仍需精确核对。
- 实际从R71-A mh.zip提取229124字节JAR，用ASM只将NasMenuBackgroundR50.add及NasCarDecorationR48.add改为return。/tmp/r72actual/r72-fallback-NO-INSTALL.jar 228966 bytes，CRC及major46检查通过，14类中其余12类逐字节相同，javap确认两个方法只有return。原厂菜单/驾驶模式预计不再受这两张图遮挡，尚未实车验证；仅备用审查JAR，未生成安装包，保留已有壁纸及KZB图标资源，不能承诺保留这两个新背景。
- R73提交c08d4d09400f6f8f7a7a10a8be90be244c17d442，专查MainWizard实际节点至mesh/material及驾驶模式独立背景/纹理绑定和共用范围，不盲改共用模型、驾驶控制或安装器。实际运行 [{"id":46366513549,"status":"in_progress","conclusion":null,"url":"https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46366513549"}]。R71实车安装认证不重复；仅两个显示缺陷待解决。

## 39. R73实际通过及R74主菜单原生纹理
- R73 run46366513549/job141673368092 success，实际 artifact15352108792 核对8个精确mesh解析/重建，0错误。主菜单独立BackGroundPlane mesh578只在MainWizard背景使用，材质441 Background_Material；R72/R59已证实材质payload+24指向5512 Background_Texture。R73纹理候选列表空，原因待确认（此前从blob头而非payload对齐扫描）。不能称已找全图像链路。驾驶模式mesh580仍由19个场景（包括EnergyFlowView）共用，不修改共享材质；R72撤遮挡备用候选仍保留。
- R74 workflow 62c40b98a1acd03e2349c697cd09f1f2ea21e082，精确检查texture payload+20、实际图像色型和容量、引用范围，使用合成低复杂度梯度仅做编码容量检查，不是用户最终方案A背景。运行 [{"id":46367032086,"status":"in_progress","conclusion":null,"url":"https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46367032086"}]。原厂资源变更还需考虑R71已安装KZB指纹及原厂备份的配套升级/恢复，不能沿用固定18槽假设直接写入。没有新安装包，不重测实车成功安装、旧图标及其他页面。驾驶模式保留新展厅背景尚未解决，不以共享背景修改换取表面进度。

## 40. 开源方案复核、R74实际通过与R75原生增量
- 用户要求继续借鉴GitHub和网上成功方法。Toprr C7.5欧洲版K3663的原生KZB等长PNG替换和场景节点引用修改已实车成功；Audi-MIB2-Toolbox公开说明图形美化主要支持子菜单；MiB Customs商业页面列同代800×480主菜单/Drive Select，但无公开实现。另mrfixpl/Audi-MHI2-RVC-fullscreen及MIB-Helper Wiki证实原生KZB纹理路线（仅参考图形容器方法，不改摄像头）。没有发现同款中国K1006-2两页自定义背景并同时保留原厂3D内容的已验证开源完整实现。尊重上游署名，仍使用自己的图片和已有安装器。
- R74 run46367032086/job141674994173 success：精确链路mesh578 -> material441 -> texture5512 -> image5279 /Resource Files/Images/MIB1_WizardRing.png，800x480 RGB 22989 bytes，单材质/单纹理引用；合成梯度1944 bytes可等长适配。只证明资源绑定及编码容量，未证明原生真实绘制效果。驾驶模式共享mesh580不改。
- R75提交46674eade8984d2c93f4d8e3f343c1820529cf27：复用R61的18槽重建实际R71候选完整指纹，使用用户已选方案A系统图压缩样本生成保持800×480 RGB、等长的第19槽背景候选；只验证新槽及恢复至R71字节完全一致，不重新测试旧图标。因22989字节限制，此候选有降采样和颜色量化，非原高清图，需看预览并最终实车核对。并检查4个驾驶模式节点属性候选，不盲改共用资源或控制。运行 [{"id":46367704695,"status":"in_progress","conclusion":null,"url":"https://github.com/roothongkong-ctrl/AU57x-R22-QNX65-Build/actions/runs/46367704695"}]。保留R72撤遮挡备用JAR，未交付新安装包；19槽升级和恢复事务仍需新增匹配指纹与备份设计，不混用旧18槽恢复。R71实车安装不重测。
