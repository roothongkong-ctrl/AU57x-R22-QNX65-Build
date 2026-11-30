# R505 QNX 编译兼容修复
R504 run46507201458: AllPlay host 40组逐字节对比成功（job142160539222）；LIVI 两种报文对比成功（142160539395）；QNX ARM job142160538674 失败，实际日志仅出现 QNX SDK uint8_t/uint16_t 模板参数的 ignored-attributes 被 -Werror 提升为错误。R505仅在该独立QNX C++构建中降级此特定警告，保留其余-Werror、--no-undefined、ARM检查、两个C ABI导出检查，并记录动态库依赖和哈希。原版AllPlay和适配源码不变，不重跑主机或LIVI。编译成功不证明车机C++运行库兼容或实际蓝牙/MFi/接收器接通；默认C实现保持不变。NO INSTALL。
