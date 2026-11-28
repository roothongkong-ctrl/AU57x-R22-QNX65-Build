# R105.333 原厂 UnicodeString8 对象生命周期
R105.332 run 46167672057 两项 SUCCESS（job 141048719098 / 141048719350），实际原版客户端 AF_UNIX 主机联调及 ARM 链接已验收，不重复。R105.331 已证 MU1005 原厂三个 UnicodeString8 构造/析构调用及登记三参数；本轮直接按本车 160 字节 info、三处 40 字节字符串、独立 key 的现有布局接入 R105.330 prepare/release ABI。原厂构造/析构函数指针由真实 SI image/owner 提供；成功及失败均按反序析构，避免 C++ 内存浅复制，不套用异固件 metadata。真实对象填充规则及原厂回调绑定仍缺，测试只是生命周期 fixture。
并行原厂定向取证：沿上一轮真实调用点检查寄存器/栈、metadata、setString 编码、publish 及 deferred activation 分支；只提取一次固定归档，不重建 QNX 或重扫历史问题。新增 host 生命周期测试、ARM 对象模块链接及实际固件参数分析三路。暂不制造原厂函数已调用的假证据，不绕过 MFi，NO INSTALL。下一步按原厂参数报告填充真实无线 metadata 并接实际启动回调。
