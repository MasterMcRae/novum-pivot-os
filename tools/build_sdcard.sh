#!/usr/bin/env bash
# 打包「内存卡应用包」：把 sdcard/pva/ 下的全部 .pva 包 + 一份中文说明打成 zip。
# 用法： ./tools/build_sdcard.sh [输出目录，默认 dist]
set -e
cd "$(dirname "$0")/.."
OUT=${1:-dist}
mkdir -p "$OUT"

STAGE=$(mktemp -d)
trap 'rm -rf "$STAGE"' EXIT

cp -r sdcard/pva "$STAGE/pva"
find "$STAGE/pva" -name '*.bmp' -o -name '.DS_Store' | xargs -r rm -f

COUNT=$(find "$STAGE/pva" -name manifest.json | wc -l | tr -d ' ')

cat > "$STAGE/说明.txt" <<'TXT'
Novum Pivot OS —— 内存卡应用包
================================

这个包里是 23 个可以直接装到 TF 卡上的应用（.pva 包），
全部用 Lua 写成，不需要编译固件，也不用联网。

一、怎么装到卡上
1. 把 TF 卡插到电脑，确认能看到卡根目录（里面通常有 DCIM、MUSIC 之类）。
2. 把压缩包里的整个 pva 文件夹复制到卡根目录，最终路径必须是：
      卡根目录 / pva / <应用名> / manifest.json + main.lua
   例：/pva/tictactoe/manifest.json
   不要多套一层目录（比如 /pva/pva/... 是错的）。
3. 卡插回设备，进「商店」，列表滑到底部「第三方应用 / .pva」，
   点某个应用 →「获取」，它就装进 /data/apps/<id>/，桌面第 2 页可见，点开即用。
4. 不想要了就进商店点「卸载」，删掉的是 /data/apps 里的副本，卡上的包还在。

二、包里有什么
game  井字棋 猜数字 抛硬币 随机点名
focus 倒计时 节拍器 记忆卡 习惯打卡 口算练习
tool  世界时钟 随机密码 文本统计 进制转换 清单 记账本
      分账 健康指数 汇率换算 纪念日 喝水打卡
教学  骰子 呼吸 迷你待办（写包的最低配示例）

三、自己写一个
一个包就是两个文件：
  manifest.json  {"id":"myapp","name":"My App","version":"1.0.0",
                  "desc":"...","entry":"main.lua","icon":"ai","category":"tool"}
  main.lua       return { view = function() return np.ui.frame{ children = {
                     np.ui.h1{ text = "Hello" },
                     np.ui.btn{ text = "按我", action = "go" } } } end,
                     on_action = function(a) ... end }
放进 /pva/myapp/ 就出现在商店里。完整 API 见文档 docs/scripting.md。

四、注意
- 单包界面最多 72 个节点、单行文本 80 字节；定时器 np.every 最多 6 个、最小 100ms。
- 汉字要显示得出来，得在固件字库里；用新字请重跑 tools/gen_fonts.sh 再烧固件。
- 卡建议 FAT32 / exFAT；包名别用空格和中文。
TXT

ZIP="$OUT/novum-pivot-sdcard.zip"
rm -f "$ZIP"
( cd "$STAGE" && zip -qr "$OLDPWD/$ZIP" pva 说明.txt )
echo "built $ZIP  ($COUNT packages)"
