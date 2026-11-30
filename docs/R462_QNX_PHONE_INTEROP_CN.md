# R462 QNX 实际双进程虚拟手机交互
R461 46463575930 两个 job 已成功：独立模拟手机真实收到4301，控制端收到实际 ACK，双方正常退出。R460 46463391194 两个 ARM 构件实际成功，下载固定 artifacts 并校验日志中 SHA256。R462 不重复构建两份程序，仅编译 guest supervisor、启动真实 QNX 6.5 io-pkt，两个原有 ARM 进程通过同 guest loopback 连接；并行两种顺序。必须两个子进程退出0，双方协议证据及 QNX supervisor 退出0才可算通过。模拟认证与 owner/AP/receiver 仍为隔离 fixture，不代表原厂 BT、MFi 芯片、媒体或真实 iPhone 成功；未变更生产运行代码或制作车机安装包。
