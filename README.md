> [!WARNING]
> 本项目会直接读写车辆 CAN 报文，仅供代码审查、台架和经授权的封闭场地研究。不要在公共道路测试。接线、车辆兼容性、当地法规和全部风险由使用者自行确认。

# T2CAN R15 Wi-Fi 双板固件

这是面向两种 ESP32-S3 双 CAN 硬件的中文固件源码。R15 在原有车辆功能、网页仪表板和双板型支持上，增加多手机热点授权与热点密码管理。

## 支持的硬件

| 编译值 | 板型 | CAN A | CAN B |
|---|---|---|---|
| `T2CAN_BOARD_PROFILE=1` | 微雪 ESP32-S3-CAN-2CH | XL2515，16 MHz | TWAI TX15 / RX16 |
| `T2CAN_BOARD_PROFILE=2` | N16R8-M 分体板 | MCP2515，8 MHz，GPIO9–13 | TWAI TX7 / RX6 |

两种镜像不能混刷。随交付包提供的烧录助手会按 USB 设备拓扑识别板型；自行编译时必须显式指定 `T2CAN_BOARD_PROFILE`。

## 五分钟上手

1. 确认板型、供电和 CAN H/L，暂时不要启用实验功能。
2. 使用匹配板型的固件快速更新；空白板或救砖才使用 16 MiB 全量镜像。
3. 手机连接 `T2CAN-****`，默认密码 `12345678`。
4. 浏览器打开 [http://192.168.4.1](http://192.168.4.1)，选择车型、总线连接方式和转向灯类型。
5. 保存并重启，确认首页 CAN A、CAN B 均收到真实报文，再逐项启用需要的功能。
6. 更改默认热点密码，并保存一份当前可用固件和设置记录。

## 文档

- [完整中文使用教程](USER-GUIDE.zh-CN.md)
- [R15 多手机认证与热点密码](R15-WIFI-ENROLLMENT.md)
- [N16R8 R3-diy1 硬件基线](R3-DIY1-HARDWARE-BASELINE.md)
- [固件内部说明与双板编译](source/T2CAN-Universal-v3.30.3-LP_YL/README.md)
- [第三方来源和许可证说明](THIRD-PARTY-SOURCES.md)

## 编译

两种板型使用同一个 FQBN，仅改变编译宏：

```text
esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,USBMode=hwcdc,CDCOnBoot=cdc,PSRAM=opi,DebugLevel=none,EraseFlash=none,EventsCore=1,LoopCore=1,JTAGAdapter=default,UploadMode=default
```

示例：

```sh
# 微雪一体板
arduino-cli compile \
  --fqbn 'esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,USBMode=hwcdc,CDCOnBoot=cdc,PSRAM=opi,DebugLevel=none,EraseFlash=none,EventsCore=1,LoopCore=1,JTAGAdapter=default,UploadMode=default' \
  --build-property 'compiler.cpp.extra_flags=-DT2CAN_BOARD_PROFILE=1' \
  --export-binaries source/T2CAN-Universal-v3.30.3-LP_YL

# N16R8-M 分体板
arduino-cli compile \
  --fqbn 'esp32:esp32:esp32s3:FlashSize=16M,PartitionScheme=app3M_fat9M_16MB,USBMode=hwcdc,CDCOnBoot=cdc,PSRAM=opi,DebugLevel=none,EraseFlash=none,EventsCore=1,LoopCore=1,JTAGAdapter=default,UploadMode=default' \
  --build-property 'compiler.cpp.extra_flags=-DT2CAN_BOARD_PROFILE=2' \
  --export-binaries source/T2CAN-Universal-v3.30.3-LP_YL
```

OTA 只能使用应用 `.ino.bin`；串口全量恢复才使用 16 MiB `.merged.bin`。

## 已完成验证

- 两种板型均通过 Arduino-ESP32 3.3.13 编译。
- 固件版本为 `v3.30.3-douyin-r15-wifi`，两种镜像包含互斥板型标识。
- 两块 N16R8 实板完成应用区摘要校验。
- CAN A、CAN B 四个方向在双板台架上均为 8/8，无串线、掉帧或额外帧。
- 多手机协议向量和热点配置失败回滚测试通过。

这些结果不等同于全部车型、车辆软件版本和道路场景的实车验收。
