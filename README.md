# ZMK-DONGLE-LCD

ZMK 分体键盘的「接收器 + 竖屏 LCD」模块。

- Shield：`dongle-lcd`
- 角色：split central（左右半是 peripheral）
- 屏幕：ST7789 240×280 TFT，原生竖屏
- 面板、背光、引脚都在本模块定义
- 默认 5 个 BLE host profile

模块可以直接单独编译，也可以和任意键盘仓库组合编译。

---

## 1. 架构分工

| 部分 | 归属 |
|---|---|
| split central、mock kscan、split pointer | ZMK-DONGLE-LCD |
| 电池 / 连接状态 RGB | ZMK-DONGLE-LCD |
| ST7789 驱动、面板节点、背光、引脚 | ZMK-DONGLE-LCD |
| LVGL 配置、竖屏 Operator UI、字体 | ZMK-DONGLE-LCD |
| USB / BLE / Studio / 5 个 profile | ZMK-DONGLE-LCD |
| matrix transform | 键盘仓库 |
| physical layout | 键盘仓库 |
| encoder / sensors | 键盘仓库 |
| keymap、层名（`display-name`） | 键盘仓库 |
| 键盘名、分体半身数量 | 键盘仓库 |

键盘仓库 **不要**定义 ST7789、背光、屏幕引脚、mock kscan、split pointer 或电池 RGB。

---

## 2. 和键盘组合使用

### 2.1 `west.yml`

```yaml
manifest:
  remotes:
    - name: a741725193
      url-base: https://github.com/a741725193
  projects:
    - name: ZMK-DONGLE-LCD
      remote: a741725193
      revision: <commit>
```

### 2.2 键盘侧 dongle shield

键盘仓库只需要一个很薄的 dongle shield，提供 transform、physical layout、sensors 和键盘名。模板见 [docs/NEW_KEYBOARD.md](docs/NEW_KEYBOARD.md)。

### 2.3 `build.yaml`

```yaml
- board: eyelash_nano
  shield: mykeyboard_dongle dongle-lcd
  snippet: studio-rpc-usb-uart
  cmake-args: -DCONFIG_ZMK_STUDIO=y -DCONFIG_ZMK_STUDIO_LOCKING=n
```

键盘 shield 在前，`dongle-lcd` 在后。

### 2.4 keymap

ZMK 会按 shield 目录名 / shield 名查找 keymap。常见情况直接使用键盘仓库已有的：

```text
config/mykeyboard.keymap
```

不需要再写一个 dongle 专用 keymap。

---

## 3. 单独编译本模块

```yaml
- board: eyelash_nano
  shield: dongle-lcd
```

这时会使用模块 `config/` 里的默认定义：

```text
config/dongle-lcd.keymap              # 默认 keymap
config/dongle-lcd.overlay             # 默认 transform / layout / sensors
config/dongle-lcd.conf                # 默认键盘名 / 半身数
```

这些文件 **只在模块自己作为 config 仓库时生效**。和键盘组合编译时，ZMK 使用键盘仓库的 `config/`，模块默认值自动被替代，不会产生 DT 冲突。

---

## 4. Kconfig 选项

| 选项 | 默认 | 说明 |
|---|---|---|
| `ZMK_DONGLE_LCD_PROFILE_COUNT` | 5 | BLE host profile 数量 |
| `ZMK_DONGLE_LCD_BRIGHTNESS` | 80 | 背光亮度（1–100） |
| `ZMK_DONGLE_LCD_USER_NAME` | `""` | WPM 右上角名字；空则用 `ZMK_KEYBOARD_NAME` |
| `ZMK_DONGLE_LCD_DISPLAY_IDLE` | y | 空闲熄屏 |
| `ZMK_DONGLE_LCD_IDLE_TIMEOUT_MS` | 300000 | 空闲超时（5 分钟） |
| `ZMK_DONGLE_LCD_LAYER_NAME_UPPERCASE` | y | 层名大写 |
| `ZMK_DONGLE_LCD_SHOW_MODIFIERS` | y | 修饰键指示 |
| `ZMK_DONGLE_LCD_MODIFIER_ORDER` | `GACS` | G/A/C/S 顺序 |
| `ZMK_DONGLE_LCD_MODIFIER_OS_*` | MAC | 修饰键文字风格 |

### 5 个 profile 是怎么来的

ZMK 的 profile 数是：

```text
ZMK_BLE_PROFILE_COUNT = BT_MAX_PAIRED - ZMK_SPLIT_BLE_CENTRAL_PERIPHERALS
```

模块按半身数量设置 `BT_MAX_PAIRED`，保证 profile 数恒为 5：

| 半身数 | `BT_MAX_PAIRED` |
|---|---|
| 1 | 6 |
| 2 | 7 |
| 3 | 8 |
| 4 | 9 |

键盘只需要设置：

```ini
CONFIG_ZMK_SPLIT_BLE_CENTRAL_PERIPHERALS=2
```

不要自己设置 `CONFIG_BT_MAX_PAIRED`。

---

## 5. 显示配置由模块负责

这些设置已经由 `dongle-lcd.conf` 提供，键盘不要覆盖：

```ini
CONFIG_LV_Z_VDB_SIZE=12
CONFIG_LV_Z_DOUBLE_VDB=n
CONFIG_LV_Z_MEM_POOL_SIZE=32768
CONFIG_LV_Z_FLUSH_THREAD=y
CONFIG_ZMK_DISPLAY_DEDICATED_THREAD_STACK_SIZE=8192
```

`8192` 的显示线程栈和 flush thread 是竖屏 UI 稳定运行的必要条件；旧版 Prospector shield 也是这组值。缺少它们时可能出现“首帧显示后卡死”。

---

## 6. 键盘 config 按角色拆分

ZMK 会把 `config/<shield 目录名>.conf` 应用到该目录下的所有 shield。建议键盘仓库这样拆：

```text
config/mykeyboard.conf          # 三个目标都通用
config/mykeyboard_left.conf     # 左半专用：休眠、背光、RGB
config/mykeyboard_right.conf    # 右半专用
config/mykeyboard_dongle.conf   # dongle 专用（可选）
```

否则左/右半的 `CONFIG_ZMK_SLEEP`、`CONFIG_ZMK_BACKLIGHT`、`CONFIG_ZMK_RGB_UNDERGLOW` 可能被带进 dongle 构建。

---

## 7. 硬件与引脚

默认板级覆盖是 `eyelash_nano`：

| 信号 | 引脚 |
|---|---|
| SCK | P0.19 |
| MOSI | P0.07 |
| CS | P0.17 |
| DC | P0.14 |
| RESET | P0.03 |
| BLK | P0.23（PWM1，反相） |
| 电池 RGB | P0.06 |

其他板子需要在 `boards/shields/dongle-lcd/boards/` 下增加对应 overlay。

### 刷机后第一次启动屏幕不亮（ST7789 热复位时序）

UF2 刷机完成后 MCU 复位，但面板不断电，仍处于上一固件留下的 Sleep Out 状态。
ST7789V 在 Sleep Out 状态下被 RESX 复位后需要 **120 ms** 的 reset cancel 时间，
且 120 ms 内不能发 SLPOUT。旧驱动复位后只等 20 ms，SLPOUT 被忽略、面板留在
Sleep In，所以屏幕黑屏；再按一次 reset 时面板已在 Sleep In（reset cancel 只需
5 ms），于是又能显示。

`drivers/display/display_st7789v.c` 现在在 `st7789v_reset_display()` 里复位后固定
等待 120 ms（`ST7789V_RESET_CANCEL_MS`，软件复位同样等待 120 ms），
冷启动和 UF2 刷机后的第一次启动都会直接显示。

---

## 8. 旧主题

`industrial` 和 `portrait-minimal` 的源码与文档仍保留，但不参与竖屏 Operator UI 的构建。它们只作为历史参考。

---

## 9. 致谢

- ST7789 驱动、Operator 竖屏 UI、字体：基于 `tokyo2006/prospector-zmk-module`（MIT）
- ZMK：`cormoran/zmk` `main+dya`
- 板级定义：`a741725193/zmk-board-eyelash`

本项目同样使用 MIT License。
