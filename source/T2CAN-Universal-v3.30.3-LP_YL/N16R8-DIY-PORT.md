# N16R8-M DIY 硬件移植记录

## 基线与参考

- 功能源码基线为提交 `4501ee9`，固件版本 `v3.30.3-douyin-r2`。
- N16R8-M 接法参考 `luckyanymay/t2can-universal-diy` 提交
  `112965fb36108dcfabf83aaa492cffc196af67fe` 的
  `MCP2515-8MHZ` 变体。
- 本次只移植编译期板型标识、GPIO、MCP2515 晶振和 SPI 时钟配置。

## 当前 N16R8-M 引脚

| 通道 | 模块信号 | ESP32-S3 GPIO |
|---|---|---:|
| CAN A | MCP2515 CS | 10 |
| CAN A | MCP2515 SCK | 12 |
| CAN A | MCP2515 MOSI | 11 |
| CAN A | MCP2515 MISO | 13 |
| CAN A | MCP2515 RST | 9 |
| CAN B | TWAI TX | 7 |
| CAN B | TWAI RX | 6 |

MCP2515 使用 8 MHz 晶振，SPI 使用 10 MHz。参考方案的 5 V MCP2515 模块
需要在 MISO 到 ESP32-S3 GPIO13 之间使用 2.2 kΩ/3.3 kΩ 分压。

## 已移除的旧分体板改动

- N16R8-M 的 CAN B GPIO15/GPIO16 映射。
- GPIO9 作为 MCP2515 INT、没有独立 RST 的映射。
- 分体板 MCP2515 的 5 MHz SPI 配置。
- MCP2515 故障时切换 CAN B 单路只听的恢复逻辑。
- 冷启动单路收帧状态机及其发送锁改动。
- 首页 CAN A/CAN B 帧率扩展。
- 分体板硬件安全模式 API、购买入口和相关页面改动。

上述功能改动均未进入当前源码。车型功能、网页功能、CAN 解码、发送逻辑和恢复逻辑
保持 `4501ee9` 基线。

## 烧录助手契约

烧录助手继续使用现有双板型逻辑。

- `T2CAN_BOARD_PROFILE=1` 生成微雪 ESP32-S3-CAN-2CH 镜像。
- `T2CAN_BOARD_PROFILE=2` 生成 N16R8-M DIY 双 CAN 镜像。
- 镜像内分别包含 `waveshare-can2ch` 和 `n16r8-modular` 标识。
- 完整首刷、快速更新、USB 板型识别和更新流程保持现有实现。

## 验证记录

- 源码清单共 89 项，SHA-256 全部匹配。
- 两套板型的主机引脚测试均通过。
- 原有 TLSSC 和 TSL9 主机测试通过。
- N16R8-M profile 2 编译通过，OTA 应用镜像为 1,608,896 字节。
- 微雪 CAN-2CH profile 1 编译通过，OTA 应用镜像为 1,608,736 字节。
- 两套 16 MiB 全量镜像均生成成功，OTA 应用与全量镜像的
  `0x10000` 应用区域完全一致。
