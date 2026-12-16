#include <Wire.h>

#include "defs.h"
#include "usb.h"
#include "air.h"
#include "slider.h"
#include "leds.h"

static constexpr size_t REPORT_RATE = 1000;
static constexpr size_t REPORT_RATE_US = 1'000'000 / REPORT_RATE;

chu_air air;
chu_slider slider;
chu_leds leds { 2, NEO_GRB | NEO_KHZ800 };
chu_usb usb_hid { air, slider, leds };

void rgb_loop();

void setup() {
#if USE_SERIAL
    Serial.begin(115200);
    while (!Serial) { }

    delay(500); // Buffering can be weird
#endif

    Wire.setClock(400'000);
    Wire.setSDA(16);
    Wire.setSCL(17);
    Wire.begin();

#if USE_SERIAL
    Serial.println("[setup] Setting up HID");
#endif
    usb_hid.setup();
#if USE_SERIAL
    Serial.println("[setup] Done setting up HID");
#endif

    // Emulate same device RedBoard expects
    // USBDevice.setID(0x0f0d, 0x0092);

    while (!USBDevice.mounted() && !usb_hid.ready()) {
        delay(1);
    }

#if USE_SERIAL
    Serial.println("[setup] USB connected");
#endif

    multicore_launch_core1(rgb_loop);
#if USE_SERIAL
    Serial.println("[setup] RGB loop launched");
#endif
}


void loop() {
    static uint64_t next_tick = time_us_64() + REPORT_RATE_US;

    uint64_t start = time_us_64();
    tud_task();
    uint64_t usb = time_us_64();

    usb_hid.tick();
    uint64_t hid = time_us_64();

    #if USE_SERIAL
    //Serial.printf("USB: %lu, HID: %lu\n", usb - start, hid - usb);
    #endif

    delay(1);
    //sleep_until(next_tick);
    //next_tick += REPORT_RATE_US;
}


void rgb_loop() {
    static uint64_t next_tick = time_us_64() + REPORT_RATE_US;

    for (;;) {
        leds.tick();

        sleep_until(next_tick);
        next_tick += REPORT_RATE_US;
    }
}
