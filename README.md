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
├── src/battery_rgb.c                   # 内置 RGB 电池/连接指示灯驱动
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
- `tps43-input-module`（TPS43 trackpad 的 Studio RPC relay，可选）
- 其余 Studio / Fast Keymap / Runtime Macro / Watchdog 等模块为可选，
  不需要时删除 `dongle-lcd.conf` 中对应段落即可。

> RGB 电池/连接指示灯驱动已经内置在 `src/battery_rgb.c`，**不要再添加
> `tokyo2006/zmk-battery-rgb`**，否则会和本模块重复定义
> `CONFIG_ZMK_BATTERY_RGB`。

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
```

目前只支持 / 只编译 `eyelash_nano` 版本。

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

> 接收器端不包含摇杆中继。这个 dongle 没有摇杆硬件；PSP 摇杆只保留在右半键盘的
> `joystick-psp*` 构建里。

---

## 屏幕相关配置

`dongle-lcd.conf` 中的核心项：

```conf
# ST7789 是 RGB565 彩色屏，必须强制 16 位；否则 ZMK 的单色屏默认值
# (LV_COLOR_DEPTH_1) 会让 LVGL 发送 1bpp 缓冲，屏幕保持黑屏。
CONFIG_LV_COLOR_DEPTH_16=y
CONFIG_LV_Z_BITS_PER_PIXEL=16
CONFIG_LV_COLOR_16_SWAP=y
CONFIG_LV_Z_VDB_SIZE=12
CONFIG_LV_Z_DOUBLE_VDB=n
CONFIG_LV_Z_MEM_POOL_SIZE=32768

CONFIG_MAIN_STACK_SIZE=8192
CONFIG_ZMK_WATCHDOG=n
CONFIG_ZMK_WATCHDOG_STUDIO_RPC=n
CONFIG_ZMK_SLEEP=n

CONFIG_PROSPECTOR_BACKLIGHT_OFF_ON_IDLE=n
CONFIG_PROSPECTOR_MIN_IDLE_TIMEOUT_MS=600000
CONFIG_ZMK_DISPLAY_BLANK_ON_IDLE=n
CONFIG_PROSPECTOR_STATUS_SCREEN_OPERATOR=y
```

- `LV_COLOR_DEPTH_16` / `LV_Z_BITS_PER_PIXEL=16`：点亮 LCD 的关键。`VDB_SIZE=12`
  是按 16bpp 调过的行数，`MEM_POOL_SIZE=32768` 为 16bpp 让出 RAM。
- `CONFIG_MAIN_STACK_SIZE=8192`：ST7789、LVGL 状态屏等初始化在 USB 之前跑在
  main stack 上，4 KB 在多模块 dongle 上不够，8 KB 更稳。
- `CONFIG_ZMK_WATCHDOG=n` / `CONFIG_ZMK_SLEEP=n`：dongle 先保持最干净的启动路径。
  需要 watchdog 诊断时可以再打开，但要确认启动/连接窗口能正常喂狗。
- `CONFIG_ZMK_DISPLAY_BLANK_ON_IDLE=n`：dongle 本身没有按键活动，不能按空闲熄屏。
- `PROSPECTOR_STATUS_SCREEN_*` 可改成 `CLASSIC` / `RADII` / `FIELD`，对应
  `prospector-zmk-module` 内置的其它状态界面主题。
- 这个 dongle 没有光线传感器和触摸屏：`PROSPECTOR_USE_AMBIENT_LIGHT_SENSOR`、
  `APDS9960`、`INPUT_CST816S`、`PROSPECTOR_TOUCH_UI` 都显式关闭；LVGL 的
  `button` / `switch` / `slider`（只被触摸 UI 使用）和 `I2C` 也关闭。
  `CONFIG_SENSOR=y` 仅用于 ZMK keymap 的编码器/传感器事件，不是光线传感器。
- 若屏幕刷新异常或内存不足，可上调 `CONFIG_LV_Z_MEM_POOL_SIZE`（会占用 RAM）。

### 为什么之前会黑屏 / 起不来

- **黑屏**：`new_trackpad` 最终配置解析成了 `LV_COLOR_DEPTH_1` +
  `LV_Z_BITS_PER_PIXEL=1`，但面板是 `ST7789V_RGB565`。LVGL 把 1 位缓冲发给
  ST7789，屏幕就一直是黑的。仓库里 `737c8503` 曾经修过，后来 `24a2fa72`
  把 16 位配置删掉了，本模块把它恢复并做了 RAM 预算。
- **启动不稳定**：main stack 只有 4096，而 dongle 上多了 display、watchdog、
  TPS43 等 `POST_KERNEL` 初始化；初始化在 USB 之前，溢出时没有任何日志。
  提到 8192 并先关闭 watchdog/sleep 后稳定。
- 接收器端不包含摇杆中继；摇杆只存在于右半键盘的构建里。dongle 的 RAM 主要留给
  display、TPS43 RPC、Studio 和 BLE。

## 竖屏 UI（240×280）

接收器可以改为面板原生的 **240×280 竖屏**（逆时针 90°）。下面 6 套 UI 通过
**编译期选择**，同一份固件只链接其中一套，避免把 6 套都塞进 Flash/RAM。

| A · Industrial | B · Solar | C · Mint Gauge |
| :---: | :---: | :---: |
| <img src="docs/portrait-ui/01-industrial.png" width="210"> | <img src="docs/portrait-ui/02-solar.png" width="210"> | <img src="docs/portrait-ui/03-mint.png" width="210"> |
| **D · Coral Tiles** | **E · Sky Strips** | **F · Lime Signal** |
| <img src="docs/portrait-ui/04-coral.png" width="210"> | <img src="docs/portrait-ui/05-sky.png" width="210"> | <img src="docs/portrait-ui/06-lime.png" width="210"> |

### 如何选择（A 方案：编译期固定）

在 `boards/shields/dongle-lcd/dongle-lcd.conf`（或你自己的 config）里加：

```conf
CONFIG_ZMK_DONGLE_LCD_PORTRAIT_THEME=y
CONFIG_ZMK_DONGLE_LCD_PORTRAIT_STYLE=0   # 0=A 1=B 2=C 3=D 4=E 5=F
```

也可以只在 `build.yaml` 的 `cmake-args` 里覆盖：

```yml
cmake-args: ... -DCONFIG_ZMK_DONGLE_LCD_PORTRAIT_THEME=y -DCONFIG_ZMK_DONGLE_LCD_PORTRAIT_STYLE=0
```

本仓库的 `build.yaml` 已经包含 6 个目标，一次 CI 会产出：

```
dongle-lcd-portrait-a.uf2   A Industrial
dongle-lcd-portrait-b.uf2   B Solar
dongle-lcd-portrait-c.uf2   C Mint Gauge
dongle-lcd-portrait-d.uf2   D Coral Tiles
dongle-lcd-portrait-e.uf2   E Sky Strips
dongle-lcd-portrait-f.uf2   F Lime Signal
```

每个 UF2 只包含对应的那套 UI；刷哪个就是哪套。

### 方向 / 品牌 / Caps

- **竖屏方向**：默认把 ST7789 设回原生 240×280（270°→0°）。如果实物画面上下
  颠倒，构建时加 `CONFIG_ZMK_DONGLE_LCD_PORTRAIT_180=y`。
- **品牌优先级**：
  1. `CONFIG_ZMK_DONGLE_LCD_BRAND`（自定义短名，默认空）
  2. `CONFIG_ZMK_KEYBOARD_NAME`（键盘名 / BLE 名）
  3. 两者都为空 → **不显示品牌文字**
- **Caps**：需要 `CONFIG_ZMK_HID_INDICATORS=y`。`CAPS` 键帽跟随主机回传的
  Caps Lock LED 状态，和 `CTRL` 一样反色高亮。
- **底部键帽**：`WIN / ALT / CTRL / SHIFT / CAPS`，对应 Windows 的 Win / Alt /
  Ctrl / Shift / Caps Lock。
- 竖屏渲染只使用已验证字体（`DINishExpanded_Light_36`、`FR_Medium_32`、
  `FG_Medium_26`、`FG_Medium_20`）加 LVGL 自带的 `Montserrat 12`，避免之前
  工业字体导致的启动崩溃。

## RGB 电池 / 连接指示灯

驱动内置在 `src/battery_rgb.c`，从 `zmk-battery-rgb` 迁入并改为：

- **没有任何从设备连接**（或尚未收到电量）→ **紫色**
- 当前硬件是 3 颗 WS2812 并联，`chain-length = <1>` → 紫色**呼吸**
- 有从设备上报电量后，取**已连接设备中较低的电量**显示：
  - `< 20%`：红色，500 ms 闪烁
  - `20% ~ 49%`：橙色
  - `>= 50%`：绿色
- 亮度：`CONFIG_ZMK_BATTERY_RGB_BRIGHTNESS=64`（0–255）
- 连接状态通过 ZMK split transport 的 `get_available_source_ids()` 获取，
  不只是依赖“有没有收到电量事件”；BLE 连接/断开回调会触发重新渲染，所以
  左右手都断开后会立即回到紫色。

如果以后把 LED 改成串联：

- `chain-length = <2>`：pixel 0 = 左手电量（`LEFT_SOURCE`），
  pixel 1 = 右手电量（`RIGHT_SOURCE`）
- `chain-length = <3>`：pixel 2 额外显示输出状态
  （USB 绿色 / BLE 已连接蓝色 / 其它红色）
- `LEFT_SOURCE` / `RIGHT_SOURCE` 是**连接顺序索引**，不是物理左右；如果左右
  反了，把 0/1 对调。

> 紫色呼吸 vs 紫色常亮的对比构建：两者都是 Flash **549,076 B** / RAM
> **214,124 B**，差异为 0（被链接对齐吸收），所以保留紫色呼吸效果。加入
> BLE 连接/断开回调后，最终固件为 Flash **549,140 B** / RAM **214,124 B**，
> 回调只增加 64 B Flash、0 B RAM。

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
- 接收器不包含 PSP 摇杆中继（dongle 无摇杆硬件；摇杆只保留在右半键盘构建）

## CI

`.github/workflows/build.yml` 使用 `cormoran/zmk` 的
`build-user-config.yml@main+dya`，按 `build.yaml` 只编译 `eyelash_nano`
一个目标（不再编译 `xiao_ble` 版本）。仓库内的 `config/` 只是编译测试用的
最小配置，不是某把键盘的正式固件配置。

## 命名说明

ZMK 官方硬件元数据 schema 的 `id` 只允许小写字母、数字、下划线和 `/`。
本模块为了在 `build.yaml` 中保持直观，shield 名称使用 `dongle-lcd`（Zephyr
的 shield 发现是按文件名/路径的，CI 已验证可用）。如果以后要把它收录进
ZMK 官方硬件元数据集合，需要把目录、文件名和 `.zmk.yml` 的 `id` 改成
`dongle_lcd`。

## PC HUD（CPU / GPU / 内存 / Token）

在原有 6 套竖屏 UI 之外新增 **style 6 · PC Monitor**，并增加第二个 USB CDC
串口专门接收电脑端数据。ZMK Studio 的 CDC 继续保留，两路互不干扰。

### 构建目标

`build.yaml` 已包含：

```yaml
- board: eyelash_nano
  shield: prospector_adapter dongle-lcd
  snippet: studio-rpc-usb-uart
  cmake-args: ... -DCONFIG_ZMK_DONGLE_LCD_PORTRAIT_THEME=y -DCONFIG_ZMK_DONGLE_LCD_PORTRAIT_STYLE=6 -DCONFIG_ZMK_HUD_LINK=y -DCONFIG_ZMK_WPM=y
  artifact-name: dongle-lcd-pc-hud
```

产物：`dongle-lcd-pc-hud.uf2`。

### 两个 CDC 口

刷入后 Windows 设备管理器会出现两个串口：

```text
COMx  ZMK Studio
COMy  ZMK HUD
```

电脑端程序不会写未知串口，而是扫描每个 COM 口，等待 `HELLO` 帧：

```text
接收器 → PC：A5 01 02 00 04 00 01 01 00 00 CRC_L CRC_H
```

只有 HUD 口会发 HELLO，所以不会破坏 Studio 的 RPC 流。COM 号变化、换 USB
口、换电脑都能自动识别。

### 数据流

```text
PC → 接收器  TYPE 0x01，37 字节状态帧，1-2 Hz
接收器 → PC  TYPE 0x02，HELLO 心跳，每 2 秒
```

帧格式：

```text
A5 | VER=1 | TYPE | SEQ | LEN_L | LEN_H | PAYLOAD ... | CRC_L | CRC_H
```

CRC 为 CRC16-CCITT-FALSE，覆盖 `VER` 到 payload 结束。

字段与 C# 上位机的 `Protocol/HudProtocol.cs` 一一对应，详见
`keyboard-hud-host/README.md`。

### 屏幕内容

```text
SOFLE                 [LIVE]
BASE            L82 R79
────────────────────────────
CPU                 56 C
42%  ████████░░░░░░░░
GPU                 33 C
32%  ██████░░░░░░░░░░
RAM  20.0/30.9 GB
65%  ██████████░░░░░░
TOKENS 1.54M      ~$1.20
CACHE 186M
WPM 64   S C A G CAPS
```

- `LIVE`：5 秒内收到有效状态帧；
- `WAIT`：串口已打开但还没有数据 / 超过 5 秒无数据；
- CPU 温度无效时显示 `--`（非管理员运行上位机时）；
- 费用模式：`$` 实际、`~$` 估算、`$*` 部分来源、`SUB` 订阅、`--` 未知。

### 配置

| 选项 | 默认 | 说明 |
|---|---|---|
| `CONFIG_ZMK_HUD_LINK` | n | 打开第二个 CDC HUD 链路 |
| `CONFIG_ZMK_HUD_LINK_HELLO_INTERVAL_MS` | 2000 | HELLO 间隔 |
| `CONFIG_ZMK_HUD_LINK_TIMEOUT_MS` | 5000 | 无数据超时 |
| `CONFIG_ZMK_DONGLE_LCD_PORTRAIT_STYLE` | 0 | 设为 6 使用 PC Monitor |

### 注意

`hud_uart` 节点已从 `dongle-lcd.overlay` 移除：非 HUD 构建只枚举 Studio 那一个 CDC 口，Chrome 里不会再选错。要用 PC Monitor 时，在你自己的 HUD overlay/snippet 里加回该节点，并把 `zmk,hud-uart` 写进 `chosen`，同时打开 `CONFIG_ZMK_HUD_LINK=y`（否则 `hud_link.c` 会编译报错提示缺少 chosen）。

### 资源

- 解析在 UART ISR 内完成，不新增线程；
- 新增约 72 字节帧缓冲 + 40 字节状态；
- style 6 约 30 个 LVGL 对象，沿用现有 24/12 字体；
- 如果 LVGL 内存池不足，优先上调 `CONFIG_LV_Z_MEM_POOL_SIZE`。

## License

MIT
