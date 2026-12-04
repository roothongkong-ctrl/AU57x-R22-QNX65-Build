# MU1005 H4 专项冻结验收与后续边界（2026-12-04，NO INSTALL）

继承 docs/WIRELESS_STATUS.json、docs/MASTER_HANDOFF_AND_NO_REPEAT_RULES_CN.md、docs/WIRELESS_HISTORY_INDEX_CN.md；不替换历史证据。独立任务最多20路，不为凑数启动任务。仅新的接口或改动影响的边界可以针对性验证。

## 禁止重复验收

- R106实车：原厂蓝牙自动连接、2.4GHz热点关联、有线CarPlay画面/声音；不要重复要求车主做基础连接。
- R613及既有云端记录：QNX ARM构建、独立模拟手机协议、接收器/启动/退出、原厂认证静态调用图均按原验收范围冻结；不把模拟认证当物理芯片认证。
- R376 run46325024127：主动RFCOMM请求到现有原厂适配器的软件转接；不重复构建或重写。
- R386/R387：已验收的入站传输及owner调度代码；仍缺真实owner，不能把入站当主动连接。
- run47149278265：Bumble H4 reset/version/address，以及独立虚拟经典蓝牙ACL/SDP/RFCOMM双向通过；BlueZ两种模式失败因为已安装版本不支持-t，放弃该旧路径。
- run47150512783：原厂MU1005 H4连接及btstack启动被观察到；没有原厂主动连接。
- run47151062814：1/7/4096字节分段的H4 socket经典蓝牙SDP/RFCOMM通过；已有原厂指令静态兼容表。
- run47151864384：prior-diff证实上一轮外部控制器仅收到0c03/1009/fc1d各两次；标准配置单独模拟未进入该配置阶段，不能将workflow success当新功能通过。
- run47152589923：三个实际dispatcher测试及四个原厂观测长度匹配，4/4通过；不重跑。
- run47152207342 job144416430949：原厂固件外接Bumble模拟中FC1D/FC07/FC28/FC29各一次被模拟音频寄存器接受；5条标准配置被处理；H4通信为true，无backend异常。guest_btstack_observed=false，inquiry/create connection/ACL/RFCOMM均为0。音频物理功能、原厂真实owner、MFi未验证。不得以CI success冒充无线首连。

## 下一步
只读取最近一次已生成的h4-summary.json：按真实命令及返回码定位新增初始化缺口；与R612已有内部控制器日志及外部控制器冻结结果对比。不再复跑以上测试、重复提取固件或无新增观测能力的模拟启动。不能凭未观测到进程断言原厂进程未运行。若出现明确新缺口，再做一次限定增量验证；真实SDP/RFCOMM owner和原厂MFi会话未绑定前不能发布安装包。最终只需安全停车首连及恢复验收，不动有线/仪表。

## 12月4日追加冻结（已核对实际 GitHub runs）
- 47153442068: 保留日志差异分析，21次完成状态中20次00、080f一次01；不再重算同一差异。
- 47157072016: 080f/080e新增模拟配置契约通过，原厂只请求scan_enable=0，独立测试设备等待page scan超时，未真正发起ACL；不再补齐无缺失的底层指令或重复同样的被动连接等待。
- 47160906291: 480秒被动观测，21次HCI完成均00，最后scan_enable=0，未观察到主动连接；UART有btstack/connectivity/HMI关键字但无DSI Bluetooth/SI标志。冻结此环境的延时观测，不再单纯延长运行时间。
- R585 run46561072456: 原厂SI队列NOOP dispatch/delete通过；不等同真实BluetoothServices owner或无线会话。
- R590 run46570987083/R591 run46571304618: 四个精确代理factory身份已确认、加载问题已解决；真实远端provider尚未alive。R593旧harness曾重复该已知缺失，禁止复现这一回归。
- R593 run46571866412: 四种孤立launcher生命周期通过，不代表子进程和无线连接。R594 run46572574208无SDIO子进程未观测，R595/596原厂硬件前置条件已查明，R612已验证原厂完整启动硬件层；不再重复旧isolated launcher、无SDIO启动或无物理认证芯片测试。
- 47163887334: 三路只读证据专项完成。R612日志中btstack/bluetooth/smartphone_integrator/connectivity_launcher有启动相关文本，未证明注册或进程持续存活；RCC公开schema无直接Bluetooth/SI provider，12项潜在冲突候选已列出（不是已证明的冲突）；R454/R585保留成果清单已核对，不再重复下载列目录或纯静态盘点。
- 47163368156: 唯一新环境差异为RCC companion，查询时仍运行；等待其实际broker注册、scan enable及native service观测结果，不启动第二个同类VM。不得将RCC默认fixture授权状态作为原厂合法授权，禁止假MFi或伪造手机身份。

后续新任务必须明确记录「历史证据run、未覆盖的具体接口、实际新输入或代码差异、可判定验收信号」。没有新增输入/接口或明确修复，不启动新CI；已失败但条件不变也不重试。最多20并发为上限，不以数量为目标。用户iPhone截图仅说明保存AUDI MMI及允许锁屏使用，不证明无线会话或当前无线配对；保留已有记录。仍缺真实原厂Bluetooth/iAP2 owner和同会话MFi；NO INSTALL。

## RCC 完成结果与新持久化证据（2026-12-04）
- run47163368156 job144456656778 SUCCESS仅代表观测完成：broker attempts=6、registered markers=38、keypanel_registered=false、feature publication markers=0、traceback=0；上游 rcc_peer.py:114-120 在发送注册请求后立即打印 Registered，并不是原厂确认。guest_btstack_observed=true，scan_enable=0，inquiry/create/ACL/RFCOMM均0。无真实iPhone/MFi/owner。冻结该配置的再次启动。
- 直接读取既存R612 artifact15459582748 (uart.log 2058行)，不是重跑测试：L486 persistence_mibhigh startup timeout；L940 smartphone_integrator startup timeout，L956 traceserver connected；L1178/1181/1184 RCC persistence backend subscription timeout；L1182/1185 手机集成 IPersistenceA.subscribe backend timeout；L1199/1200/1204/1207 connectionmanager IPersistenceA.subscribe backend timeout。L1547/1549/1576/1588 明确原厂进程存在记录。超时证明该模拟环境持久化服务链未正常工作，不证明实车存在该缺陷，也不是唯一无线阻塞原因。
- 上游固定78b8cb2d34d7c08f34fc33c0cab1ab960edfc000 的 rcc_services.py/ rcc_persistence.py 已有 Attributes subscribe 实现，上一轮RCC已包含；不可再重写。vehicle_profile.json 两个通用诊断属性存在，另外两个连接管理属性仅Porsche分支有初始化；绝不套用异固件值或人为启用FEC。最新RCC原始会话日志未归档，只有计数，无法确认原厂是否实际调用Attributes及收到回复。下一步仅在能新增实际服务应答观测或获得本机合法配置证据时验证该边界；不把补齐配置猜测当认证成功。保留既有有线及仪表，无实车写入，无安装包。

## 47203263238 配置缺口按调用者缩小范围
- job144600400246 已完成，旧R612 UART实际24个不同namespace/key，通用vehicle_profile.json覆盖8个，16个未定义。这里的覆盖仅是通用fixture存在同名属性，不能证明值适用于MU1005。job144600399534查询时仍在运行，唯一新增整机观测是原厂Attributes代理连接、请求与回复发送，不再启动同类VM。
- 本轮直接解析既存artifact15459582748/uart.log，把后端超时与随后8行内相同key的IPersistenceA调用者关联；只接受唯一namespace/key候选，未发现无法唯一关联的匹配调用。该关联是日志时序证据，并非传输级身份认证。
- smartphone_integrator: 28180695:1、28442848:100，通用fixture均已有；bluetoothProc: 上述两项和46924065:400均已有。二者原先仍超时，故优先验证Attributes真实应答，不能把16项缺失直接当作根因。
- connectionmanager: 28180695:1、28442848:100已有；明确缺0:3221356586、0:3221356610。必须保持本机真实配置及授权，不套用Porsche分支，不自行填启用位。
- telephoneProc另有10项未覆盖（与connectionmanager共享0:3221356586）；其余涉及media、medialauncher、MMXDiagService、sseProc、EsoPosProviderProcess。不要因24项覆盖表而推断全部是无线CarPlay必需参数。
- 验收顺序: 先取得正在运行专项的真实Attributes请求/回复计数，若已有项仍无请求则排查broker/代理，不补数据；若原厂请求但无回复则定位协议/发送；若有效回复后才有明确缺项错误，则只核验实际相关属性的合法来源。没有新的明确差异，不启动额外重复CI。无线iAP2和真实MFi仍未验证，NO INSTALL。

## 2026-12-04 路线调整 / 停止配置穷举
- 47203263238 job144600399534: Attributes真实代理连接1，method7请求28，回复发送27次method0及1次method6，拒绝0，三个原厂调用者backend timeout统计0；未观察到HCI inquiry/create/ACL/RFCOMM，scan_enable=0；不把发送当原厂消费或认证。冻结此新增收发观测。
- 47207388424 17/17流程成功，16个缺失项分别查1040个缓存文本配置，均NO_TEXTUAL_REFERENCE。停止相同文本搜索；第17路识别原厂MMX2/efs-pers/70/default/efs-persist.img，8388608字节，SHA256 e815ee3de8bb0eb694fc00a4815a75c075d88b7f92c369813183a49f8bdc1306。未提取有效值，不能宣称补齐。若继续该支线，只能复用已经存在的只读EFS解析器查看真实记录或读取合规实车备份，不猜授权/编码，不为补齐全部16项反复启动VM。
- 主线A：原厂路径，利用R106已有实车证据（真实btstack、bluetooth，有线会话中DIO/mm-ipod、/dev/i2c8），原厂合法服务启动及同会话认证。现有ARM库、接收器及恢复机制均保留。只有新运行时证据才进入新的定向接线；不重复R417已失败入口、不索取已有数据、不写车机。
- 备选B：既有Congo/LuKa源级适配，保留其已验收的daemon/接收器/生命周期；必须取得MU1005真实原厂蓝牙owner及合法认证接口。R599–R604确认VW两个donor共享不兼容libbtwcp，不能当独立解法，不刷异固件成品。
- 备选C：如用户只要求最终可用无线主屏，现有有线CarPlay可接支持该车的USB无线转换器，独立实现路径，不改车机软件；不是纯软件目标完成，仪表投屏共存需单独确认。
- 当前没有正在运行的上述17个任务。20路为并发上限；未发现真正独立的新增证据前，不重复启动或凑数。现有软件成果不丢失，真正无线首连尚未证实，NO INSTALL。

## 2026-12-04 原厂持久化定位及反编译并发规则
- 47225144585：原厂MMX efs-persist实际解析7目录、2文件、共50字节；无配置/手机/数据库候选。冻结该镜像重复检查。
- 47225449432、47225907831：RCC系统EFS定位及解析完成，156文件，目标接口直接匹配0；47226789058 RCC root检查193文件，仅framework.json匹配，反汇编函数0。47228048331确认procs[5]逻辑名persistence_mibhigh；47229004638缓存6907文件同名程序匹配0。不得重跑这些已完成的定位。
- 47229252967 job144691663260：实际定位原厂 app70 /eso/bin/apps/persistenceTNG_mibhigh，1155316字节，SHA256 706561a8b005a2896ef7e1c99ccc69643de16f1ad3f119213f325edf604adfb7。11个DT_NEEDED，含libservmngt.so/libcomm.so/libirc_mmx_adapter.so；dlopen/dlsym存在。不是实车服务注册或无线接入证明。
- 47229556887 job144692720130：已启动固定Ghidra 11.4.3对该精确原厂程序的服务生命周期/动态加载调用分析；检查时正在运行，未获得伪代码结果。
- 用户明确要求最多20路云端并发、强化反编译。全项目同时运行和排队的独立任务合计上限20，优先共享缓存和已生成的函数分析；去重依据目标SHA、函数范围、工具版本、分析目的。相同目标不在多个runner重复全量导入。新增反编译必须有未覆盖的具体函数/依赖和验收证据；任务数量不等于结果。优先正常服务注册、生命周期、动态库依赖及跨模块调用；保留原厂合法认证、有线优先和仪表，不修改授权或伪造参数。日志记录实际函数数、成功数、未覆盖范围、run/job及工具错误；0函数不当作反编译通过。真实会话尚未绑定，NO INSTALL。

## 2026-12-04 用户批准的新路线：首连优先、复用优先
- A 原厂功能复用50%；B 现有合法开源实现移植35%；C 独立连接管理及协议适配15%。三路线共享原厂合法认证、原厂有线/仪表保护，非三个独立认证方案。
- 20路为总上限而非实际占用：公开资料5、定向反编译5、移植4、QNX验证4、集成/恢复2；按独立有效任务实际分配。已完成项目冻结；未出现新增证据不得重做全量固件扫描、旧模拟器用例、旧函数反编译。不以任务数或候选数代替实车结果。
- run47229556887：persistenceTNG_mibhigh 2246函数，26生命周期候选，实际20/20；注册调用3个。
- run47230086916：libirc_mmx_adapter.so 827函数、0生命周期候选，0反编译；不重跑相同过滤。run47230307861 app70中两个库实体0，已纠正；run47230911400两路SUCCESS，stage2/eso/lib/libcomm.so SHA256 4b2247438d50e34e34f62054f1fe94ff7d1e72b8194ca94a07dfd074cc7faa3f，2002函数，45候选，20/20；libservmngt.so SHA256 82ad4ab2e0393f208ef9b5bfc3058f06a4e04dfd18f45af7aefbcd56291c33b3，496函数，65候选，20/20。两库静态调用关系明确，但未证实实际运行加载身份或服务接入。共60函数真实反编译，不重复。
- 下阶段首连目标：真实手机与原厂接收器建立合法会话并在主屏出现可操作CarPlay画面及声音。自动重连/优先级/稳定性后置；有线和仪表不得回归。缺原厂运行证据时明确标记未通过，不模拟授权、不伪造设备身份、不猜车辆参数。原厂服务框架发现仅在能解决具体运行阻塞时继续；优先复用已存在的连接管理/恢复代码。没有新的适用代码或合法接口时停该支线，不宣称安装可用。

## 2026-12-04 首连集成预检增量
- run47232254970，两路SUCCESS：job144702120621识别11个直接DT_NEEDED中的7个唯一静态文件；未定位libsocket.so.3、libm.so.2、libecpp-ne.so.4、libc.so.3。不是实际加载失败证明。job144702121106核对1038配置，准确匹配MMX efs-system的etc/eso/production/framework.json第180行及framework_tcpip.json第148行；原厂启动实参及真实服务就绪未证明。
- 28c8af4c91b945daee8cc393b3bd6ef92a27e601 提交5路增量专项：两个已知原厂framework对象结构及字段相等性对比；四个未定位系统库的提取元数据、别名和SONAME核验。仅新范围，不重新匹配7个已知库、不启动重复QNX VM、不输出原厂配置值。此为静态集成预检，不是无线首连测试。
- 已复核stock_iap2_request.c、native_binding.h、cp_step04_stock_mfi.h现有保护边界，仍缺真实运行会话证据；本轮不修改生产接口、不制作安装包。待增量证据明确后才追加有新增差异的验证。

## 2026-12-04 停止系统库穷举及配置解析修复
- run47235582917: 四个未定位QNX系统库的别名/元数据检查均结束，候选均0；不重复同一缓存扫描。framework-compare严格JSON失败；run47235681350 JSON5全文件解析也失败，均非原厂运行故障证据。
- 复核既存R612 artifact15459582748，uart.log 2058行、host.log 61行、devices.log 1377行；四个系统库名称命中0，常见动态加载错误关键词命中0。仅证明这些日志未记录此类错误，不证明运行时所有库均已加载。停止把未提取到的基础系统库当首连根因。
- 20a68f2f3ddda66a82fbad166c310a241bed388b / run47236214443 / job144715937122：限定两个已确认的原厂配置记录做局部只读解析，原文件不改，查询时仍在执行。若局部解析仍未能唯一匹配，则结束该支线，不能无限重复解析。
- 下一次集成仅在具有新原厂服务就绪证据时进行；原厂合法会话、真实手机认证及主屏首连依然未验证。最多20路按独立任务实际使用，不为凑数重复。

## 2026-12-04 三路线并行更新
- run47236214443/job144715937122 成功，两个原厂framework唯一对象各6字段，其中exec/id/name/node/servicemgr相等，transport不同。局部解析问题收口，不再重复。
- A原厂路线：fcb7e2a3ce4bb6eae7affa03d0c63eb699ce50d0 新专项针对原厂启动组件中的framework_tcpip.json文件名引用，线程池上限20，仅确定静态引用，不推断实际加载。无新匹配即停止该支线。
- B公开方案：本轮5个并发关键词查询、Tomasz三个精确文件读取；stable README blob a746dfc63e3470fd8f3ac54905ad1c39efb6f480，PIDIN-COMPATIBILITY blob 0a4b0f019c5b218204178b6f9a5455a2870ef490，PROVENANCE blob da532c560b944e336470dbffdf31c5305408d10a。确认MU1367 stable与作者实车版运行文件一致，仍依赖异代组件，不能直接刷MU1005；复用已有LuKa适配与恢复实现，不重复构建。
- C独立软件接入：复核已存在native_binding.h、stock_iap2_request.c、donor README，现有连接管理/接收器适配仍缺实际原厂owner及同一会话合法认证；不能声称独立接入已完成。不重复已验收协议模拟或制造虚假owner。
- 用户要求三路并行，最多20路，能独立推进的尽量满载；当前实际新增1个云端专项，线程池上限20非20个活跃runner。B/C缺新兼容证据和真实会话；本轮不修改生产代码、不发布安装包。最终验收一次真实手机主屏、音频及原厂有线/仪表保留。

## 独立接入主线：已验证成果及云端调度阻塞
- run47237143014/job144719020061 SUCCESS，95个启动组件，alternate framework文件名引用0，artifact15788078799。结束该静态支线。
- run47238008741 三路SUCCESS。A job144721982557：两个framework各5个服务记录唯一匹配，btstack 0，同transport完整对象相等的服务对0；不代表传输协议不同或运行失败。B job144721983047：Tomasz tag MU1367-v1.6.1 commit fda1104067d1ed653a194c50c222ba3fecde375f，GPL3，v161共62个源码相关文件（12 C/22 H/18 Java/10 Python），stable目录5个Python，build-components.py已定位；无MU1005 ABI证明。C job144721982897：诊断候选主机测试3/3，保持回调短路顺序和blocked状态，artifact15789787445，生产代码未改。
- 用户批准C独立程序主攻、尽量复用现成组件。复用R105195 run46033436233 artifact15215267512 ARM成品，保持原厂认证、原厂有线及仪表，不移植异代二进制。新阶段60ecf747c19a1e74ed0c6e8acea5e9f0f75d5ae9（3任务）和b1b10e6ae27c9cdc09e97ca7dec08ea68ee7478b（1任务）已确认提交存在；本轮按commit查询push run均为空，combined status亦为空。不能认定已进入队列或成功；没有确认错误原因。当前可用连接器无workflow dispatch接口，优先查Actions网页是否注册/启动这些工作流，避免重复触发。没有新增真实无线证据、没有安装包。20路为上限。
