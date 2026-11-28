# R105.340 原厂路线执行整合
R105.339 run46171515834 两项 SUCCESS（141060765536/141060765755）。复用真实已实现 adapter，不再分别重跑：MuAutoProvider stock route 执行原厂对象登记→发现通知→原厂激活→独立 receiver 状态观察；stop 进入 R105.339 原厂取消，独立资源清理完成后才归还路线选择器。保留注册不确定时的恢复责任，禁止同 epoch 再启动。该 provider 只接一个已认证 phone，不能与另一个 SI starter 同时控制；真实 SI owner、metadata/list publisher、DIO 事件以及删除/清理 provider 仍未接线，备用实际 DIO provider 也未绑定。原厂独立立即取消未知时仍等待，不重复分析。新增 host 串联测试（原厂 native callbacks 为 fixture）与 QNX ARM 全模块链接两路，NO INSTALL。

## R105.341 编译修复
R105.340 run46172145964 两项 FAILURE：host job141062728990 fixture rename 与 stdio rename 重名；QNX job141062729364 由于 auto_routes.h 先引入 stdint.h，后续 size_t 未定义。仅修复测试符号与公开入口头文件顺序，不改原厂 ABI 或路线逻辑；原有两项重新验收。尚未通过真实 OEM provider 或实车测试。
