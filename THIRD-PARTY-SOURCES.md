# 第三方来源

本项目是 T2CAN / P4CAN GPL 固件的衍生工程，完整固件源码按 `LICENSE.txt` 的 GPL-3.0 条款提供。

免重启方案的设计对照过以下公开版本：

- Kaiser-DMr/p4can-firmware-ban-reboot-fix，提交 `24ca98123bf86a172df48bedc4ea56f5e3070ec7`，GPL-3.0；
- hypery11/flipper-tesla-fsd，提交 `a0aa1ec347a9057d04d8f740923ea4d0b49b2556`，GPL-3.0；
- baicyber/P4can-No-Reboot，提交 `32b2351236fee98baa2a424e3fe82b07c27e9797`，新增部分标为 MIT，底层固件版权与条款以其 NOTICE 和 source/LICENSE 为准；
- lipanlp/Tesla-P4CAN-Ultra，提交 `6759bf4c63f202bf077a1924a868faedd0e3a24e`，README 声明 GPL-3.0。

R10 没有原样复制公开项目的完整模块：方案2/3/5均改写为复用 R9 的车型绑定缓存、发送屏障、epoch、帧预算、错误停止和诊断体系。具体行为见 `NOREBOOT-SCHEMES.md`。

R13 延续 R11 的隐藏「无限距离召唤」，参考 AmenYang/P4-CAN-Universal-v3.35.3
`v3.35.3-amen.13`（提交 `da3c3b4e8e8657759aa756f9f4e3d97e84657ed9`，
GPL-3.0）公开的 `0x309 -> 0x3DB` 位域转换、107 ms 错峰、单次发送和
BUS_OFF 退避思路；本项目按 ESP32-S3 双 CAN 屏障重新实现，默认关闭。
