#pragma once

// ── WiFi (credentials in credentials.h) ──
#include "credentials.h"
#define WIFI_TIMEOUT_S  20          // WiFi 连接超时(秒)
#define WIFI_RETRY_MS   10000       // WiFi 重试间隔(ms)

// ── NTP ──
#define NTP_HOST        "pool.ntp.org"
#define CST_OFFSET      (8 * 3600)  // UTC+8
#define NTP_RESYNC_FRAMES 90        // NTP 重同步间隔(帧数), ~30 分钟

// ── BPC 引脚与载波 ──
#define BPC_PIN         3           // BPC 载波输出 GPIO
#define CARRIER_FREQ    68500       // 68.5kHz
#define PWM_RESOLUTION  10          // 10-bit (0-1023)
#define PWM_DUTY        512         // 50%

// ── LED (板载 WS2812, 单线时序控制) ──
// 2026-11-29 实测确认: WS2812 @ GPIO8, 颜色顺序 GRB
// 注意: 不是 PWM 三引脚, digitalWrite 无效
#define LED_PIN         8
#define LED_COUNT       1
#define LED_BRIGHTNESS  64          // 0-255, 64 约 1/4 亮度

// ── 串口 ──
#define SERIAL_BAUD     115200