#pragma once

#include <cstdint>
#include <array>

#include <Adafruit_NeoPixel.h>

#include "defs.h"

static constexpr uint16_t LED_COUNT = 33;

class chu_leds {
    public:
    chu_leds(int16_t pin, neoPixelType type);

    void setup();

    void tick();

    void set_data(const slider_led_lo& lo);
    void set_data(const slider_led_hi& hi);

    void debug_display(uint16_t v, uint8_t bits) {
        for (int i = 0; i < 33; ++i) {
            _pixels[i].r = 0xFF;
            _pixels[i].g = 0;
            _pixels[i].b = 0;
        }

        for (int i = 1; i < bits; ++i) {
            _pixels[i].r = 0;
            _pixels[i].g = (v & (1 << (i - 1))) ? 0xFF : 0;
        }
    }

    private:
    Adafruit_NeoPixel _leds;

    uint64_t _last_update = 0;

    std::array<pixel, LED_COUNT> _pixels{};
};
