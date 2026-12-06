# T2CAN 双板型中文抖音开源版 · 修复候选 r8

基于小米 REDMI Book Pro 16 2025 上 2026-12-01 04:04 的 DeepSeek 候选源码。
上游基准：zhangjunhou/t2can-waveshare-s3-can-2ch，提交 f8d00c23e30de7dea0c83d3447ce113ce53ca1b6。

N16R8 分体板的两个控制器启动成功后，各自等待和统计收到的报文。冷启动时，即使只有一路有流量，两个接收任务也持续运行。首次同时观察到两路有效流量前，应用发送保持锁定。

微雪一体板示例通过 `CAN2_Init()` 启动外置 XL2515，通过 `CAN_Init()` 启动内置 TWAI。分体板使用下表中 MCP2515 的 8 MHz 晶振和对应的 SPI 管脚。[微雪官方双 CAN 启动源码](https://github.com/waveshareteam/ESP32-S3-CAN-2CH/blob/a405baa25a2459a37790b6602a3f13507856d363/examples/Arduino-v3.2.1/01_WIFI_AP/01_WIFI_AP.ino#L18-L19)

## 硬件板型

同一套功能源码通过 `T2CAN_BOARD_PROFILE` 生成两套不能混刷的硬件镜像：

| 编译值 | 板型 | CAN A | CAN B |
|---|---|---|---|
| `1` | 微雪 ESP32-S3-CAN-2CH 一体板 | XL2515，16 MHz，CS17/INT18，SPI 21/41/42 | TWAI TX15/RX16 |
| `2` | 微雪 N16R8 分体双 CAN | MCP2515，8 MHz，CS10/INT9，SPI SCK12/MOSI11/MISO13 | TWAI TX15/RX16 + SN65HVD230 |

发布构建必须显式传入板型。Arduino IDE 未传参数时仅为兼容旧工程而默认板型 1；烧录助手不得依赖该默认值。N16R8 的原生 USB 与 CH343 双串口只用于板型识别，实际烧录选择原生 ESP32-S3 USB 端口。

正式运行时先启动 Wi-Fi/Web/OTA，再初始化 CAN。MCP2515/XL2515 或 TWAI 初始化失败时保持 TX 全局锁定，并通过 `/api/hardware/status` 报告故障；不再因为硬件配置错误而让热点消失。

N16R8 分体板在上电或运行中重新初始化时，如果外置 MCP2515 启动失败，原生 TWAI 可继续以 500 kbps 硬件只听模式接收 CAN B。单路模式保持应用发送锁定，仅记录原始帧。USB 日志可用 `LOGGER HARDWARE` 查看控制器状态及 MCP 失败阶段，并用 `LOGGER START PASSIVE` 开始采集。分体板的 GPIO9–13 仅供外置 CAN 控制器使用。

首页 CAN A / CAN B 状态同时显示实际接收帧率。帧率由累计接收计数在相邻页面快照之间计算；1.5 秒内没有新帧时仍按现有在线规则显示暂无数据。

设备网页的「设置 → 关于」提供项目自有购买入口 `https://install.url002.cn/buy/`。该页面用于查看两种板型、购买前确认事项、公开源码和购买咨询方式；固件功能与开源许可不因硬件购买入口改变。

本修复已删除用户维修模式的页面、教程、接口、模块及加载代码。此版本沿用既有的 OTA 停发屏障。
修复新增功能页的弹窗作用域、恢复出厂重复 ID、选择框车型门控、LAB 门控、保存失败回读和定时刷新。
首页「开启 EAP」同时管理 TLSSC Restore 与免重启，不再保留独立免重启开关。免重启已改用 P4can-universal-noreboot-plus v3.35.3.10 的补发时序：车辆唤醒后开启 60 秒窗口，前 5 秒每 50 ms、之后每 100 ms 补发缓存的 0x331，单窗口最多 600 帧；原车 0x331 的修改回显成功后立即让位，CAN B 发送只要求 VH 新鲜，锁忙或门控关闭不消耗帧预算。网页以行内状态显示缓存准备情况，不弹出独立确认框。
AP 免打扰的 TSL9 测试路径已停用左侧音量输入，旧配置自动归一为右侧速度。AP 有效且 120 ms 内的新鲜模板可用时，每 5–10 秒随机触发一组「上拨成功→下一次 CAN 服务循环立即下拨」，不再设置人为等待；只修改 0x3C2 byte3 低六位并保留 byte6 bit4/QF，方向盘提醒新出现时立即触发，同一警告不以 2–3 秒频率连续轰炸，人工滚轮输入优先并使自动序列重新计时，下拨发送失败每 100 ms 重试、最多三次。
远光脉冲只报告源码实际实现的老款 Model 3/Y 拨杆分支；不声称支持无拨杆车型。
动态刹车灯修正 DBC 制动枚举、请求帧滚动计数器与校验，以及共享状态读取；深踩信号尚未核实，模式 2 不允许启用。
GPIO 保存失败不改变输出，并拒绝越界、取模后的引脚和非法布尔参数。GPIO 保留 API 入口，当前没有单独图形控制区。
重置设置及保留 BLE 重置覆盖新增模块的 NVS 命名空间。

Model Y L 已停止支持。设备网页仅提供 Model 3 和 Model Y 的老款及焕新款。升级时如检测到旧的 Model Y L 配置，设备会保留原有设置并停在车型配置页面，等待重新确认车型。

CAN 接线检测功能已移除。ESP32-S3-CAN-2CH 板卡没有 CANH/CANL 电压、极性或终端电阻测量电路，少量报文 ID 也不足以跨车型可靠判断 Body/Chassis 通道位置。首页仍显示 CAN A / CAN B 的真实接收在线状态；高级诊断仍保留 BUS_OFF、溢出/漏帧与 TEC/REC 等控制器原始计数。

## 网页构建

正式输入为 dashboard_source.html、tools/features.js 与 tools/extension-controls.js。
安装 tools/requirements-dashboard.txt，运行 python tools/build_dashboard.py，再用 Arduino CLI 编译。
勿使用旧 tmp-build 的脚本覆盖正式输入。

## 双板型编译

两次编译使用相同 FQBN、分区与功能源码，只改变 `compiler.cpp.extra_flags`：

```text
微雪一体板：-DT2CAN_BOARD_PROFILE=1
N16R8 分体板：-DT2CAN_BOARD_PROFILE=2
```

发布包分别保留 OTA 应用镜像和 16 MiB merged 全量镜像。两种板型的分区表相同，但应用镜像不同，不能仅按文件大小选择。

## 验证边界

这是修复候选，不是实车全部功能验收结果。主机回归、手机网页预览、ESP32-S3 编译和实车功能分别记录。
OTA 只能使用应用 .ino.bin；16MB merged.bin 是串口全量镜像，不能上传到网页 OTA。
