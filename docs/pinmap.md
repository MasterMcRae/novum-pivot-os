# V1 引脚表（与 board.json 一一对应）

| 功能 | GPIO | 说明 |
|---|---|---|
| LCD D0–D7 | 4 5 6 7 15 16 17 18 | 8 位数据，同组排布 |
| LCD WR / CS / DC | 21 / 47 / 48 | i80 写选通 / 片选 / 命令数据 |
| 屏 + 触摸 RST | 14 | 共用复位，复位后须重新初始化触摸 |
| 背光 | 38 | LEDC PWM，20 kHz |
| I²C SDA / SCL | 39 / 40 | GT911、AXP2101、Dock、外设共用 |
| 触摸 INT | 41 | GT911 中断（当前轮询 0x814E） |
| I²S BCLK / WS / DOUT / DIN | 1 / 2 / 42 / 9 | ES8311 + 双 MEMS 麦 |
| SD CLK / CMD / D0 | 10 / 11 / 12 | SDIO 1 bit |
| BOOT / 用户键 / RGB | 0 / 8 / 13 | 0 为 strapping |
| UART0 TX / RX | 43 / 44 | 调试串口 |

占用说明：GPIO 33–37 被 Octal PSRAM 占用；0 / 3 / 45 / 46 为 strapping 脚，上电电平不要被外设拉动。
