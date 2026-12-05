# Git 与微雪上游维护规则

## 仓库职责

- `origin`：`jxchangliu/t2can-douyin`，唯一发布源，维护中文 UI、车型功能、N16R8 分体板和微雪 CAN-2CH 双板型。
- `upstream`：`zhangjunhou/t2can-waveshare-s3-can-2ch`，只读参考源，当前基线 `f8d00c23e30de7dea0c83d3447ce113ce53ca1b6`。

本地把 `upstream` 的 push URL 设置为 `DISABLED`，避免误把抖音版代码推回上游。

## 更新规则

1. 只执行 `git fetch upstream main` 获取参考更新。
2. 先查看提交和文件差异，不直接 `merge`、`rebase` 或覆盖 `origin/main`。
3. 把需要的上游改动按文件/提交人工移植到共同功能层。
4. 板级差异只放在 `board_profile.h`，禁止在车型和功能逻辑里复制两套实现。
5. 每次发布必须分别编译：
   - `T2CAN_BOARD_PROFILE=1`：微雪 ESP32-S3-CAN-2CH；
   - `T2CAN_BOARD_PROFILE=2`：N16R8 分体 MCP2515/SN65HVD230。
6. 两套镜像都要通过主机测试、ESP32-S3 编译、image-info、16 MiB merged/OTA 偏移一致性检查。
7. 真实板烧录、板上 Wi-Fi/CAN 状态和车辆验收分别记录；编译通过不等于实车通过。

## 发布文件

同一 Git 提交输出四个互不混用的文件：

- `T2CAN_N16R8_网页OTA.bin`
- `T2CAN_N16R8_电脑USB全量_16MB.bin`
- `T2CAN_微雪CAN2CH_网页OTA.bin`
- `T2CAN_微雪CAN2CH_电脑USB全量_16MB.bin`

烧录助手用 USB 拓扑识别硬件并选择对应镜像；识别不明确或批次混合时必须阻止烧录，不能猜测。
