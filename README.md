## 关于本项目

本项目由非程序员借助 AI 完成，作者不具备完整的嵌入式开发背景。
代码能跑通，但作者无法解释每一行的原理。

因此：

- 不承诺解答技术问题
- 不承诺修复 bug
- 欢迎 fork 后自行修改

如果你也在用 AI 做类似的东西，这个仓库可以作为参考，
但请不要把它当作"教程"。

# ESP32-C3 BPC 时间信号发射器

基于 ESP32-C3 的 BPC（BPC201）低频时码发射器，通过 68.5kHz 载波广播中国标准时间（CST, UTC+8）。

定位是**近场补强器**：白天商丘台信号弱时，给电波表做补充对时，不是通用授时设备。

## 硬件

- 开发板：泽杰 ESP32-C3-MINI-1（背面丝印 V1058）
- 模组：ESP32-C3-MINI-1-N4（4MB Flash）
- USB 转串口：CH340C，走 UART0（不是 USB CDC）
- 载波输出：GPIO3（LEDC PWM，APB 时钟 80MHz）
- 状态灯：板载 WS2812 RGB，GPIO8，颜色顺序 GRB
- 天线：AR10×80 MnZn 磁棒 + 70 匝线圈（330µH）
- 限流电阻：220Ω

## 功能

- WiFi 自动连接（断线重连，指数退避）
- NTP 双次同步校准，消除单次采样误差
- 帧边界对齐：启动时等待 :00/:20/:40，保证帧序号与真实秒数一致
- 每 20 秒发射一帧 BPC 时间编码（20 个四进制码元）
- 每 30 分钟 NTP 重新同步
- LED 状态指示（颜色 + 节奏双重编码）

## LED 状态

| 模式 | 颜色 | 含义 |
|---|---|---|
| 常亮 | 绿 | 正常运行 |
| 慢闪（1s 亮 1s 灭） | 蓝 | WiFi 连接中 |
| 快闪（150ms） | 青 | NTP 对时中 |
| 双闪 | 橙 | WiFi 掉线 |
| 三闪 | 红 | NTP 重同步失败 |
| 灭 | — | 关闭 |

注：WS2812 在低亮度（BRIGHTNESS=64）下青色会视觉偏蓝，是蓝光芯片效率高于绿光所致，非故障。

## 编译

使用 PlatformIO，目标板 esp32-c3-devkitm-1：

    pio run

依赖（platformio.ini 中声明）：

    lib_deps =
        adafruit/Adafruit NeoPixel@^1.12.0

## WiFi 配置

首次使用需创建 include/credentials.h：

    #pragma once
    #define WIFI_SSID     "your-ssid"
    #define WIFI_PASSWORD "your-password"

参考 include/credentials.h.example。

## 项目结构

    src/main.cpp                   主程序
    include/config.h               全局配置（引脚、频率、NTP、LED 参数）
    include/credentials.h          WiFi 凭据（不提交）
    include/credentials.h.example  凭据模板
    include/bpc_tx.h               载波发射控制
    include/bpc_encoder.h          BPC 时间编码
    include/ntp_sync.h             WiFi 连接与 NTP 对时
    include/led_status.h           LED 状态指示（WS2812 实现）

## 已验证

- 2026-12-04：大三针电波表 + 电波方块均对时成功，秒数与 Time.is 一致（人类反应误差内）
- 2026-12-24：中午 12–13 点接开发板对时成功，时间无错乱；凌晨 0–1 点也已验证，AM/PM 编码正常
- 载波实测 68493 Hz（LEDC 分频极限，比 68500 低 7Hz，硬件决定，无需修）
- 冷启动上电时序正常，GPIO8 作为 strapping 引脚未被 WS2812 的 DIN 干扰

## 已知问题

- 已核对公开资料（维基百科 BPC 时间码表）：小时字段为 00–11，另配 AM/PM 位。`hour12 = hour % 12` 让 00:xx 和 12:xx 都编码为 0 是正确的，由 AM/PM 位区分上午/下午，不是 bug。2026-12 实测凌晨 0–1 点和中午 12–1 点接开发板对时均正常；不接开发板时手表单独收背景波可能因信号弱失败，属场强问题，不是编码错误。
- 天线未做并联谐振（Q 值放大），场强仅够近场使用。对"给手表补充对时"的场景已足够。

## 开发记录

- 基线来自 qiwenmin/esp32c3-bpc-tx。该版本已含 waitForBoundary 帧对齐代码，是正确的。
- 早期一版曾删除 waitForBoundary，导致帧起始秒随机，对时结果偏移数秒。教训：帧边界对齐是 BPC 协议要求，不是"多余的等待"。
- LED 从 digitalWrite + 定时器翻转改为 WS2812 驱动。原因：板载信号灯实测为 WS2812（单线时序控制），静态电平无效。
- 定时器 ISR 方案改为独立 FreeRTOS 任务。原因：WS2812 的 show() 会关中断，不能放 ISR；而主循环阻塞 20 秒，轮询会停闪。

## 致谢

- MiniProjectDIY/ESP32_BPC_Transmitter — Python 原版，含完整 BPC 规范注释
- qiwenmin/esp32c3-bpc-tx — C++ 版，本项目的基线

## 许可证

MIT
