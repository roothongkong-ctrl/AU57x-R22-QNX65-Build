# R485 并行15项
R484 ARM编译成功，保留串口明确 guest r482-vdev exit7（spawn 失败），未记录 errno。R485 自测把客户端和 raw 服务 ELF 放在不同路径，记录 spawn/设备命令返回。另发现 cp_session_handoff.c 的 !owner_evidence 会将 -1 等错误及非1值误判为授权；改为必须等于1。7个阶段分别验证错误授权、旧会话、有线抢占、关闭后新会话、仅2.4G fallback；14个独立 host jobs，不下载固件，不启动QNX。共计划15个任务可运行，实际并发受 GitHub runner 调度。测试证据非原厂真实蓝牙/MFi；安装和恢复还未交付。
