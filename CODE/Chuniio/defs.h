#pragma once

#include <cstdint>

#define CHUNIIO_EXPORT extern "C" __declspec(dllexport)

enum class report_type : uint8_t {
    invalid,
    input,

    // First 16 and last 15 slider keys
    led_slider_lo16,
    led_slider_hi15,
};

#pragma pack(push, 1)
struct report_data {
    report_type type;
    uint8_t air;
    uint32_t slider;
    uint8_t buttons;
};
#pragma pack(pop)

#pragma pack(push, 1)
struct pixel {
    uint8_t r;
    uint8_t g;
    uint8_t b;
};
#pragma pack(pop)

static_assert(sizeof(pixel) == 3);

#pragma pack(push, 1)
struct slider_led_lo {
    report_type type;
    pixel pixels[16];
};
#pragma pack(pop)

#pragma pack(push, 1)
struct slider_led_hi {
    report_type type;
    pixel pixels[15];
};
#pragma pack(pop)
