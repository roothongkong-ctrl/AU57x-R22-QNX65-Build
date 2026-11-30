# R497 首连集中状态 / NO INSTALL
- R495 11/11 已通过，R496 3/3 已通过（46496993020、46496993317）。日志已编进实际 ARM 控制库；端口和启动字段在主机 fixture 验证。真实原厂蓝牙调用者、MFi/接收器运行会话仍未绑定。
- R497 不重新编译或运行已通过的模拟：新增连接日志分析器，按 epoch/generation 分组，区分请求排队、ACK、认证阶段；不跨进程猜测同一手机，不宣称手机实际无线接入。命令：python3 tools/mu1005_first_connect_log.py first_connect.log
- 最新 ARM 库 R496 和 R493 研发整合包一起归档；无自动安装入口。不是 SD 安装包，不要求用户重复上车采集。
- 复核上游 Roland8810 2f4bbb13、maxim-smirnov 58fb9582、joeyQuery 3db007ae、tomasz fda11040，未发现明确 MU1005 支持。Congo 的 QC 成品不直接复制到 Tegra。不能把测试 provider 冒充原厂实际接口。
- 以后取得真实原厂调用者或兼容实现，直接接现有已编译的启动/认证/接收器控制，启用日志后整合 SD 试运行和恢复。用户停车负责实际首次连接验收。
