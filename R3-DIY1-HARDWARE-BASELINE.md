# R3-diy1 分开板硬件基线

`v3.30.3-douyin-r13` 的最新功能延续 r12，但 N16R8-M 分开板硬件配置只允许继承已实车可用的 `v3.30.3-douyin-r3-diy1`。

| 通道 | 信号 | GPIO / 配置 |
|---|---|---|
| CAN2 / CAN B | TWAI TX | GPIO7 |
| CAN2 / CAN B | TWAI RX | GPIO6 |
| CAN1 / CAN A | MCP2515 CS | GPIO10 |
| CAN1 / CAN A | MCP2515 SCK | GPIO12 |
| CAN1 / CAN A | MCP2515 MOSI | GPIO11 |
| CAN1 / CAN A | MCP2515 MISO | GPIO13 |
| CAN1 / CAN A | MCP2515 RST | GPIO9 |
| CAN1 / CAN A | MCP2515 INT | 不使用（轮询） |
| CAN1 / CAN A | MCP2515 晶振 | 8 MHz |
| CAN1 / CAN A | SPI | 10 MHz |

禁止事项：

- 不得把微雪一体板的 TWAI GPIO15/16 用于分开板；
- 不得把错误 r9/r11 分支的 GPIO15/16、INT9、无 RST、5 MHz SPI 配置带回分开板；
- 发布 N16R8 镜像前必须同时通过源码静态契约、双板型编译、镜像板型/版本字符串检查和实板 CAN2 收帧验收。

r13 允许在确认接线确实反向后使用 TX6/RX7，但这不是第二套默认硬件基线：首次无记录仍从 TX7/RX6 开始；探测阶段两脚均为输入，只有硬件 TWAI 有效帧验证完成后才启用 TX，并把确认结果写入 NVS。

软件构建通过只证明镜像结构和编译契约；CAN2 是否真实收到车辆报文仍需刷入分开板后在车上验证。
