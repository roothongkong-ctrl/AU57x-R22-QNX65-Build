# R508 真实连接代码修复（不是采集包）
用户明确不再采集。已有 R106/001 实车分析报告（2026-11-23）确认原厂蓝牙运行、2.4GHz AP加入、原厂USB CarPlay画面及音频正常。保留这些结果，不要求重新采集。LuKa固定提交20c94f51c0f0ae88b154c12e4f604643ba23022c docs/wireless-carplay/IAP2_DAEMON.md 记载 iOS 26.6.2 native测试中将1D00/01/02/03列入能力会被拒绝。实际修改现有C encoder剔除此四类能力声明并去重，保留识别处理器；同时修复身份先绑定时SSID一致性未检查及空指针风险。两项并行测试，host完整会话fixture与QNX ARM编译，不需要车上采集。真实蓝牙owner、MFi及DIO实际接通仍未完成，不能当成可安装软件。
