# R460：虚拟手机进入 QNX ARM 环境的准备（NO INSTALL）
R459 两个 Linux job 编译通过、实际交互仍在运行。本轮并行构建独立 LuKa 原版 phone-qemu-probe 和现有 AU57x 控制程序的 QNX ARM 版本。Rust 工具链复用固定上游 port；已有 GCC8.5 Docker 完整镜像直接恢复，不重新编译 GCC。两份构件须通过 ARM ELF/动态解释器检查。后续在同一个一次性 QNX guest 的 loopback 连接，复用已验证的 io-pkt 和 TCP，不依赖 host 可达的虚拟网卡。当前只构建，不宣称 QNX 已运行或接通；生产代码未改，测试认证只限实验，不装车。若 R459 失败，先修协议，再用实际 QNX 测试结果验收。本轮未解决真实 OEM 蓝牙 owner 或认证芯片会话。
