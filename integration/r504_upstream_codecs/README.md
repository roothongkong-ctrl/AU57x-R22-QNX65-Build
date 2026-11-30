# R504 直接复用上游源码（NO INSTALL）
- LuKa GPL-3.0：R43 C移植及R103原版Rust链路已存在，不重复编写或替换。原厂BlueSDK/DIO地址仍不通用。
- AllPlay GPL-3.0：锁定9086b0d52c22e3cde3ff8e80872d9fba4590fb71，仅编译原版wire.cpp/wire.h，新增可选C ABI适配器，原厂会话供给真实配置；现有C encoder仍为默认，未开启新后端。限制4096字节，避免上游长度截断。主机逐字节对比，QNX ARM独立编译。
- Based on LIVI by Lasse Heitgres (https://github.com/f-io/LIVI). GPL-3.0-or-later + NOTICE。锁定4619cca86a13ddc1a17d4b5e9d52b13442d286e5，只取无依赖iap2-csm源码，进行跨项目真实编码比较。LIVI 4301 security enum只定义3/4，IP list定义与原C重复TLV不同；不可覆盖本车WPA2或多地址逻辑。LIVI BlueZ/Tokio连接管理不直接适用QNX原厂已配对蓝牙，不移植强制断开功能。
三路独立任务，不增加重复任务。没有替换任何原厂文件、认证芯片调用、仪表或原厂有线功能。没有真实owner绑定或iPhone连接证明；不生成安装包。上游源码链接及许可证随实验产物保留。
