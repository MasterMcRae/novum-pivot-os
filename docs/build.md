# 构建

## 模拟器（Linux / macOS，30 秒）

```bash
git clone --depth 1 --branch v9.2.2 https://github.com/lvgl/lvgl.git third_party/lvgl
./sim/build.sh
./sim/out/np_sim --test        # 59 项自检；末行 ALL GREEN 才算过
./sim/out/np_sim shots         # 导出 19 张 320×480 截图
python3 tools/contact_sheet.py shots/contact_sheet.png
```

`--test` 里有一段真实交互：自建 pointer indev，按住 → 松开走 LVGL 正常点击路径，
所以能验证「按钮真的有回调」，而不只是「界面能建出来」。注意 `tap_obj()` 必须用
`lv_timer_ready(lv_indev_get_read_timer(...))` 强制读一次输入状态：模拟器的 tick 走真实时钟，
不强制的话 press 与 release 会落在同一个 indev 周期里，点击不触发（这是调试时踩过的坑）。

`sim/build.sh` 默认带 `-Wall -Wextra`，`ui/core/*.c` 也一起编进去。

`sim/lv_conf.h` 是 LVGL 官方模板改三处：`LV_COLOR_DEPTH 32`、字体 12/14/16/20/24/28 全开、堆 96 KB。
模拟器把 RGB 帧直接写成 BMP，不依赖 SDL/GTK。

## 固件

```bash
. $IDF_PATH/export.sh
cd firmware
idf.py set-target esp32s3
idf.py build
idf.py -p /dev/ttyACM0 flash monitor
```

要求：ESP-IDF ≥ 5.1，`lvgl/lvgl ^9.2.2` 由 `main/idf_component.yml` 自动拉取。

## 分区

`firmware/partitions.csv`：16 MB flash → 双 OTA 各 4 MB + 6 MB littlefs（主题/笔记）+ 1.75 MB FAT（应用包）。
