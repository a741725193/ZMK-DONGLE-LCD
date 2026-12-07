# ZMK-DONGLE-LCD

把「带 LCD 屏幕的 ZMK 接收器（dongle / central）」抽成一个独立、可被 `west.yml`
引用的 ZMK 模块。

- 仓库：<https://github.com/a741725193/ZMK-DONGLE-LCD>
- Shield 名称：`dongle-lcd`
- 屏幕：**Prospector ST7789 240×280 TFT LCD**（由 `prospector_adapter` shield 提供）
- 角色：Split **central**（不再需要某一半键盘充当 central）
- 无实体按键：使用 `zmk,kscan-mock`

> 屏幕驱动、LVGL 状态界面（operator / classic / radii / field 主题）来自
> `tokyo2006/prospector-zmk-module`。本模块负责的是 dongle 的键盘定义、引脚映射、
> LVGL 内存/刷新参数和屏幕相关 Kconfig。

---

## 目录结构

```
ZMK-DONGLE-LCD/
├── boards/shields/dongle-lcd/
│   ├── dongle-lcd.overlay              # mock kscan、电池灯、split pointer
│   ├── dongle-lcd.conf                 # central / USB / BLE / Studio / LCD 配置
│   ├── dongle-lcd.zmk.yml
│   ├── dongle_lcd.dtsi                 # 矩阵 transform + sensors
│   ├── dongle_lcd_physical_layout.dtsi # 64 键物理布局（与左右半一致）
│   ├── Kconfig.shield
│   ├── Kconfig.defconfig
│   └── boards/
│       └── eyelash_nano.overlay        # ST7789 / 背光引脚（P0.19/P0.07/P0.17/P0.14/P0.03/P0.23）
├── zephyr/module.yml
├── CMakeLists.txt
├── Kconfig
├── build.yaml                          # 仅用于本模块 CI 编译验证
├── config/                             # 仅用于本模块 CI 编译验证
│   ├── west.yml
│   ├── sofle_trackball.conf
│   └── sofle_trackball.keymap
└── README.md
```

## 依赖

### ZMK / 硬件

- `cormoran/zmk` 的 `main+dya` 分支（ZMK 4.1 + DYA 功能）
- `a741725193/zmk-board-eyelash`（`eyelash_nano` 板级定义）
- `tokyo2006/prospector-zmk-module`（ST7789 驱动 + LVGL 状态界面）

### 功能模块（`dongle-lcd.conf` 中引用到的配置项）

- `zmk-module-runtime-input-processor`（`&mouse_runtime_input_processor`，必需）
- `zmk-battery-rgb`（电池指示灯，可选，去掉对应 `CONFIG_ZMK_BATTERY_RGB` 即可）
- `tps43-input-module`（TPS43 trackpad 的 Studio RPC relay，可选）
- 其余 Studio / Fast Keymap / Runtime Macro / Watchdog 等模块为可选，
  不需要时删除 `dongle-lcd.conf` 中对应段落即可。

> `&mouse_runtime_input_processor` 在 devicetree 里是无条件引用的，
> 因此 `zmk-module-runtime-input-processor` 是硬依赖。

---

## 在 zmk-config 中引用

### 1. `config/west.yml` 添加模块

```yml
manifest:
  remotes:
    - name: cormoran
      url-base: https://github.com/cormoran
    - name: tokyo2006
      url-base: https://github.com/tokyo2006
    - name: a741725193
      url-base: https://github.com/a741725193

  projects:
    # ... 你的 zmk / zephyr / 其它模块 ...
    - name: ZMK-DONGLE-LCD
      remote: a741725193
      revision: main

    # LCD 驱动 + 状态界面（必需）
    - name: prospector-zmk-module
      remote: tokyo2006
      revision: 7d366f3aa86d61603f3f7cd0c1d02b290d5c5ec2

    # mock kscan / split pointer 用到的 runtime input processor（必需）
    - name: zmk-module-runtime-input-processor
      remote: cormoran
      revision: main

  self:
    path: config
```

### 2. `build.yaml` 添加 dongle 目标

`prospector_adapter` 必须写在 `dongle-lcd` **前面**，这样 dongle 自己的
`boards/eyelash_nano.overlay` 才能覆盖 adapter 的默认 ST7789 引脚：

```yml
include:
  # eyelash_nano 版接收器
  - board: eyelash_nano
    shield: prospector_adapter dongle-lcd
    snippet: studio-rpc-usb-uart
    cmake-args: -DCONFIG_ZMK_STUDIO=y -DCONFIG_ZMK_STUDIO_LOCKING=n
    artifact-name: dongle-lcd-eyelash_nano

  # xiao_ble 版接收器（使用 adapter 自带的 xiao 引脚）
  - board: xiao_ble//zmk
    shield: prospector_adapter dongle-lcd
    snippet: studio-rpc-usb-uart
    cmake-args: -DCONFIG_ZMK_STUDIO=y -DCONFIG_ZMK_STUDIO_LOCKING=n
    artifact-name: dongle-lcd-xiao_ble
```

左右半键盘继续使用原来的 peripheral 配置，`dongle-lcd` 只负责 central。

### 3. keymap 文件名（重要）

ZMK 只会按 **shield 名 / 板名** 查找 keymap，例如 `dongle-lcd.keymap`、
`eyelash_nano.keymap`。原来的 `sofle_trackball.keymap` 能匹配
`sofle_trackball_left/right/dongle`，但匹配不到改名后的 `dongle-lcd`。

在 `config/` 里加一个同名 keymap 即可复用原来的键位表：

```c
// config/dongle-lcd.keymap
#include "sofle_trackball.keymap"
```

或者在使用该模块的 build 目标里显式指定：

```yml
cmake-args: -DKEYMAP_FILE=/absolute/path/to/config/sofle_trackball.keymap
```

### 4. 原来的 joystick relay（可选）

原 Sofle 配置里的 `joystick-psp-dongle-central` snippet 不在本模块内。如果仍需
PSP 摇杆中继，在 build 目标里加上这个 snippet（或把它也抽成独立 snippet）：

```yml
snippet: studio-rpc-usb-uart joystick-psp-dongle-central
```

---

## 屏幕相关配置

`dongle-lcd.conf` 中的核心项：

```conf
CONFIG_LV_Z_VDB_SIZE=25
CONFIG_LV_Z_DOUBLE_VDB=n
CONFIG_LV_Z_MEM_POOL_SIZE=40960
CONFIG_PROSPECTOR_BACKLIGHT_OFF_ON_IDLE=n
CONFIG_PROSPECTOR_MIN_IDLE_TIMEOUT_MS=600000
CONFIG_ZMK_DISPLAY_BLANK_ON_IDLE=n
CONFIG_PROSPECTOR_STATUS_SCREEN_OPERATOR=y
```

- `CONFIG_ZMK_DISPLAY_BLANK_ON_IDLE=n`：dongle 本身没有按键活动，不能按空闲熄屏。
- `PROSPECTOR_STATUS_SCREEN_*` 可改成 `CLASSIC` / `RADII` / `FIELD`，对应
  `prospector-zmk-module` 内置的其它状态界面主题。
- 若屏幕刷新异常或内存不足，可上调 `CONFIG_LV_Z_MEM_POOL_SIZE`（会占用 RAM）。

### eyelash_nano 的 ST7789 引脚

| 信号 | 引脚 |
| --- | --- |
| SCK | P0.19 |
| MOSI | P0.07 |
| CS | P0.17 |
| DC | P0.14 |
| RES | P0.03 |
| BLK | P0.23（PWM1，反相） |

若你的 dongle PCB 不同，只改 `boards/eyelash_nano.overlay` 即可。

---

## 与原来的 `sofle_trackball_dongle` 的差异

- shield 名从 `sofle_trackball_dongle` 改为 `dongle-lcd`
- `dongle-central` snippet 里的两行配置（关闭 underglow / backlight）已合并进
  `dongle-lcd.conf`
- 移除了原 `sofle_trackball.dtsi` 里的 RGB 灯带、背光、真实 kscan 等键盘硬件，
  只保留 transform / 物理布局 / sensors
- 保留 `boards/eyelash_nano.overlay` 的屏幕引脚与 APDS9960/i2c0 冲突修复
- PSP 摇杆中继不包含在模块内（见上文，可选）

## CI

`.github/workflows/build.yml` 使用 `cormoran/zmk` 的
`build-user-config.yml@main+dya`，按 `build.yaml` 编译
`eyelash_nano` + `xiao_ble` 两个目标。仓库内的 `config/` 只是编译测试用的
最小配置，不是某把键盘的正式固件配置。

## 命名说明

ZMK 官方硬件元数据 schema 的 `id` 只允许小写字母、数字、下划线和 `/`。
本模块为了在 `build.yaml` 中保持直观，shield 名称使用 `dongle-lcd`（Zephyr
的 shield 发现是按文件名/路径的，CI 已验证可用）。如果以后要把它收录进
ZMK 官方硬件元数据集合，需要把目录、文件名和 `.zmk.yml` 的 `id` 改成
`dongle_lcd`。

## License

MIT
