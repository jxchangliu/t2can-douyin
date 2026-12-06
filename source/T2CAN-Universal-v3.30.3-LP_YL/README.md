# T2CAN 双板型中文抖音开源版 · DIY 硬件移植 r3

基于小米 REDMI Book Pro 16 2025 上 2026-12-01 04:04 的 DeepSeek 候选源码。
上游基准：zhangjunhou/t2can-waveshare-s3-can-2ch，提交 f8d00c23e30de7dea0c83d3447ce113ce53ca1b6。

同一套功能源码通过 `T2CAN_BOARD_PROFILE` 生成两套镜像。板型 1 保留微雪
ESP32-S3-CAN-2CH 一体板接线。板型 2 使用
`luckyanymay/t2can-universal-diy` 的 N16R8-M 8 MHz 接法。移植范围和旧改动
清单见 [N16R8-DIY-PORT.md](N16R8-DIY-PORT.md)。

本修复已删除用户维修模式的页面、教程、接口、模块及加载代码。CAN 核心和既有 OTA 停发屏障保持取回时的版本。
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

## 验证边界

这是修复候选，不是实车全部功能验收结果。主机回归、手机网页预览、ESP32-S3 编译和实车功能分别记录。
OTA 只能使用应用 .ino.bin；16MB merged.bin 是串口全量镜像，不能上传到网页 OTA。
