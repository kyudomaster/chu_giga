#pragma once

#include <cstdint>

#define USE_SERIAL 0

enum report_type : uint8_t {
    invalid,
    input,

    // First 16 and last 15 slider keys
    led_slider_lo16,
    led_slider_hi15,
};

#define ATTRIBUTE_PACKED  __attribute__((packed, aligned(1)))

struct report_data {
    uint8_t air;
    uint32_t slider;
    uint8_t buttons;
} ATTRIBUTE_PACKED;

struct pixel {
    uint8_t r;
    uint8_t g;
    uint8_t b;
} ATTRIBUTE_PACKED;

static_assert(sizeof(pixel) == 3);

struct slider_led_lo {
    report_type type;
    pixel pixels[16];
} ATTRIBUTE_PACKED;

struct slider_led_hi {
    report_type type;
    pixel pixels[15];
} ATTRIBUTE_PACKED;