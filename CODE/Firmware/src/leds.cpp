#include "leds.h"

#include <algorithm>

chu_leds::chu_leds(int16_t pin, neoPixelType type)
    : _leds { LED_COUNT, pin, type } {
}

void chu_leds::setup() {
#if USE_SERIAL
    Serial.println("[chu_leds] Setting up");
#endif
    _leds.begin();
    _leds.setBrightness(16);
    _leds.clear();
    _leds.show();
}

void chu_leds::tick() {
    uint64_t cur = time_us_64();
    if (cur - _last_update >= 10'000) {
        for (uint16_t i = 0; i < LED_COUNT; ++i) {
            _leds.setPixelColor(i, _pixels[i].r, _pixels[i].g, _pixels[i].b);
        }

        _leds.show();
        _last_update = cur;
    }
}

void chu_leds::set_data(const slider_led_lo& data) {
    std::copy_n(data.pixels, 16, _pixels.begin() + 1);
    _pixels[0] = _pixels[1];
}

void chu_leds::set_data(const slider_led_hi& data) {
    std::copy_n(data.pixels, 15, _pixels.begin() + 17);
    _pixels[LED_COUNT - 1] = _pixels[LED_COUNT - 2];
}
