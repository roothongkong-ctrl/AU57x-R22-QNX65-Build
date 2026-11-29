# R105.332：SIW2 实际 Unix 通信链路
R105.331 bridge 两路已经 SUCCESS（run 46167490255、job 141048153163 / 141048153347），原厂 SI 取证 run 46167490366 尚在运行时提交本轮。复用现有 MU1005 CPRX 非阻塞/安全发送模式及 LuKa SIW2/SIA3 编解码和事务控制器，新增实际 AF_UNIX 接收器：接管调用者已创建的受保护 listener，在原厂 owner tick 内收固定帧、交既有 dispatch、发送真实 SIR2 回复，绝不在另一个线程执行 OEM。保留 QNX 回包后等待对端关闭模式；单帧、分段、超时、额外字节、身份回调不通过时拒绝。无真实 listener 创建者或原厂 tick，不自动打开路径。Host 测试直接编译并执行 LuKa 原版 si_control_client.c 与新接收器实际通信，不再复测旧桥的单元测试。另一路 QNX ARM 组合构建仅用于新 socket 入口。已通过的独立模块不重跑。当前仍缺原厂 SI 真实构造/析构、publish、activate/remove/cancel、owner 调度接线及真实手机会话；NO INSTALL。

## R105.346
R105.345 run46207729924 host/ARM SUCCESS (141174179342/141174179563)，inbound-only 路径已过。直接在现有 SIW2 socket 增加真实私有 si.sock 创建入口、QNX getpeereid/host SO_PEERCRED、原厂独立 peer proof、0700 目录和 0600 socket、原厂 restore 后同 inode 释放。真实 LuKa QNX 客户端已有 MHI2Q_CP_SI_SOCKET/UID/GID 配置及 mu1005_local_connect，新增实际客户端握手测试，不创建孤立层。未选实车目录；需原厂 owner 调用、独立 daemon/child 授权、实际 SI provider 与原厂恢复证明，NO INSTALL。结构新增字段，后续整合需用新头文件和重链接，不与旧 ABI 混用。
