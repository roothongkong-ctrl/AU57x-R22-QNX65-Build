# R473 三路并行：原厂参数与认证借用撤销
R471 原厂 ACP 唯一真实模块已准备，缺库分类消失，原厂 init 未执行，不能断言认证成功。没有新原因不继续重复启动 QEMU。R472 修正传输 ARM 编译成功，运行待验收。R473 两条原厂静态专项只总结现有精确 ELF 的能力/链路参数回调及蓝牙识别回调的操作数、调用关系，不输出完整 OEM 反汇编，不能从 USB 值猜 Bluetooth 枚举。第三条修复实际 cp_stock_mfi_cert/sign 在调用前发现 owner 或 wired lease 失效时未清除绑定的问题：立即 invalidate，恢复 predicate 也不能复活旧 binding；保留真正 owner 的显式重新 bind，host 桩仅测试。三项任务独立，不重复模拟手机、不上传原厂固件、不装车。
