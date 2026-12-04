#pragma once

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include "config.h"

// ── 状态模式 ──
enum class LedPattern : uint8_t {
    OFF = 0,
    ON,
    SLOW_BLINK,
    FAST_BLINK,
    DOUBLE_BLINK,
    TRIPLE_BLINK
};

// ── 板载 WS2812 状态灯 ──
// 实现方式: 独立 FreeRTOS 任务, 每 10ms 检查一次
// 原因: main loop 里 transmitFrame() 阻塞 20 秒,
//       轮询会停闪; 而 _px.show() 会关中断, 不能放 ISR
class LedStatus {
public:
    void begin() {
        _px.begin();
        _px.setBrightness(LED_BRIGHTNESS);
        _px.clear();
        _px.show();

        xTaskCreate(
            taskEntry,        // 入口函数
            "led",            // 任务名
            4096,             // 栈大小(字节)
            this,             // 参数
            1,                // 优先级(低)
            nullptr           // 句柄不需要
        );
    }

    void set(LedPattern p) {
        _pattern = p;
    }

private:
    static void taskEntry(void* arg) {
        static_cast<LedStatus*>(arg)->run();
    }

    void run() {
        uint32_t t0 = millis();
        for (;;) {
            step(millis() - t0);
            vTaskDelay(pdMS_TO_TICKS(10));
        }
    }

    void step(uint32_t t) {
        bool    on = false;
        uint8_t r = 0, g = 0, b = 0;

        switch (_pattern) {
        case LedPattern::OFF:
            on = false;
            break;

        case LedPattern::ON:
            // 常亮绿: 一切正常
            on = true; r = 0; g = 40; b = 0;
            break;

        case LedPattern::SLOW_BLINK:
            // 蓝, 1 秒亮 1 秒灭: WiFi 连接中
            on = ((t % 2000) < 1000);
            r = 0; g = 0; b = 40;
            break;

        case LedPattern::FAST_BLINK:
            // 青, 150ms 快闪: NTP 对时中
            on = ((t % 300) < 150);
            r = 0; g = 30; b = 30;
            break;

        case LedPattern::DOUBLE_BLINK:
            // 橙, 双闪: WiFi 掉线
            {
                uint32_t ph = t % 1000;
                on = (ph < 100) || (ph >= 200 && ph < 300);
                r = 40; g = 20; b = 0;
            }
            break;

        case LedPattern::TRIPLE_BLINK:
            // 红, 三闪: NTP 重同步失败
            {
                uint32_t ph = t % 1200;
                on = (ph < 100) || (ph >= 200 && ph < 300) || (ph >= 400 && ph < 500);
                r = 40; g = 0; b = 0;
            }
            break;
        }

        // 只在状态变化时才 show(), 避免每 10ms 都发一次 RMT
        if (on != _lit || r != _r || g != _g || b != _b) {
            _lit = on; _r = r; _g = g; _b = b;
            if (on) {
                _px.setPixelColor(0, _px.Color(r, g, b));
            } else {
                _px.clear();
            }
            _px.show();
        }
    }

    Adafruit_NeoPixel   _px{LED_COUNT, LED_PIN, NEO_GRB + NEO_KHZ800};
    volatile LedPattern _pattern = LedPattern::OFF;
    bool    _lit = false;
    uint8_t _r = 0, _g = 0, _b = 0;
};

extern LedStatus led;