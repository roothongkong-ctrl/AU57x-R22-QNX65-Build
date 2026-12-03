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