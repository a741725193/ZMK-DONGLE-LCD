# 新键盘接入模板

目标：键盘仓库只提供自己的 transform、physical layout、encoder/sensors、keymap、名字和半身数量；接收器、屏幕、UI 全部来自 `dongle-lcd`。

## 1. 目录

```text
boards/shields/mykeyboard/
├── mykeyboard_transform.dtsi        # matrix transform
├── mykeyboard_physical_layout.dtsi  # physical layout
├── mykeyboard_sensors.dtsi          # encoder / sensors
├── mykeyboard_dongle.overlay        # 只 include 以上内容 + chosen
├── mykeyboard_dongle.conf           # 名字 / 半身数 / UI 名字
└── Kconfig.defconfig                # 名字 / 半身数
```

## 2. dongle overlay

```dts
#include <dt-bindings/zmk/matrix_transform.h>
#include <physical_layouts.dtsi>

#include "mykeyboard_transform.dtsi"
#include "mykeyboard_sensors.dtsi"
#include "mykeyboard_physical_layout.dtsi"

/ {
    chosen {
        zmk,physical-layout = &mykeyboard_layout;
    };
};
```

不要在这里定义：

- `zmk,kscan`
- `battery_rgb`
- `split_inputs` / `pointer_listener`
- ST7789 / 背光 / 屏幕引脚

这些由 `dongle-lcd` 提供。

## 3. dongle conf

```ini
CONFIG_ZMK_KEYBOARD_NAME="MYKEYBOARD"
CONFIG_ZMK_SPLIT_BLE_CENTRAL_PERIPHERALS=2
CONFIG_ZMK_DONGLE_LCD_USER_NAME="MYKEYBOARD"
```

`ZMK_DONGLE_LCD_USER_NAME` 可省略，此时使用 `ZMK_KEYBOARD_NAME`。

不要设置：

```ini
CONFIG_BT_MAX_PAIRED
CONFIG_ZMK_SPLIT_ROLE_CENTRAL
```

模块会根据 `ZMK_SPLIT_BLE_CENTRAL_PERIPHERALS` 自动保证 5 个 profile。

## 4. Kconfig.defconfig

```kconfig
if SHIELD_MYKEYBOARD_DONGLE

config ZMK_KEYBOARD_NAME
    default "MYKEYBOARD"

config ZMK_SPLIT_BLE_CENTRAL_PERIPHERALS
    default 2

endif
```

## 5. build.yaml

```yaml
- board: eyelash_nano
  shield: mykeyboard_dongle dongle-lcd
  snippet: studio-rpc-usb-uart
  cmake-args: -DCONFIG_ZMK_STUDIO=y -DCONFIG_ZMK_STUDIO_LOCKING=n
```

键盘 shield 在前，`dongle-lcd` 在后。

## 6. keymap

放在键盘仓库：

```text
config/mykeyboard.keymap
```

ZMK 会通过 shield 目录名 / shield 名找到它。  
如果 shield 目录名和主 keymap 名字不一致，增加一个同名文件：

```text
config/mykeyboard_dongle.keymap
```

内容：

```c
#include "mykeyboard.keymap"
```

## 7. config 拆分

```text
config/mykeyboard.conf          # 通用
config/mykeyboard_left.conf     # 左半专用
config/mykeyboard_right.conf    # 右半专用
config/mykeyboard_dongle.conf   # dongle 专用（可选）
```

把 `CONFIG_ZMK_SLEEP`、`CONFIG_ZMK_BACKLIGHT`、`CONFIG_ZMK_RGB_UNDERGLOW` 等只放在左右半的 conf 里。

## 8. 屏幕固定配置

不要在键盘里覆盖：

```ini
CONFIG_ZMK_DISPLAY_DEDICATED_THREAD_STACK_SIZE
CONFIG_LV_Z_FLUSH_THREAD
CONFIG_LV_Z_VDB_SIZE
CONFIG_LV_Z_DOUBLE_VDB
CONFIG_LV_Z_MEM_POOL_SIZE
```

这些由模块统一维护。缺少 8192 栈或 flush thread 会导致首帧后卡死。
