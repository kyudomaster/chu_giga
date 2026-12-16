#include "chuniio.h"

#include "hid.h"
#include "log.h"

#include <string>
#include <format>
#include <thread>
#include <array>
#include <span>
#include <chrono>

uint16_t chuni_io_get_api_version() {
    return 0x0102;
}

chu_hid hid;
chu_log logger;

HRESULT chuni_io_jvs_init() {
    LOG;

    log.println("Initializing JVS");

    if (!hid.init()) {
        return S_FALSE;
    }

    log.println("Initialized HID");

    return S_OK;
}

void chuni_io_jvs_poll(uint8_t* opbtn, uint8_t* beams) {
    if (hid.test() || GetAsyncKeyState(VK_F1) < 0) {
        *opbtn |= 0b01; /* Test */
    }

    if (hid.service() || GetAsyncKeyState(VK_F2) < 0) {
        *opbtn |= 0b10; /* Service */
    }

    *beams = hid.air();
}

static bool pressed = false;
static uint16_t coins = 0;

void chuni_io_jvs_read_coin_counter(uint16_t* out) {
    if (hid.coin() || GetAsyncKeyState(VK_F3) < 0) {
        if (!pressed) {
            pressed = true;
            coins += 1;
        }
    } else {
        /* Released */
        pressed = false;
    }

    *out = coins;
}

HRESULT chuni_io_slider_init() {
    LOG;

    log.println("Initialized slider");

    return S_OK;
}

static std::atomic_bool should_stop = false;
static std::thread poll_thread;

void chuni_io_slider_start(chuni_io_slider_callback_t callback) {
    LOG;

    log.println("Starting slider");

    should_stop = false;
    poll_thread = std::thread([callback] {
        std::array<uint8_t, 32> data{};

        while (!should_stop) {
            uint32_t slider = hid.slider();

            for (size_t i = 0; i < data.size(); ++i) {
                if (slider & (uint32_t{ 1 } << i)) {
                    data[i] = 128;
                } else {
                    data[i] = 0;
                }
            }

            callback(data.data());
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
    });
}

void chuni_io_slider_stop() {
    LOG;
    log.println("Stopping slider");

    should_stop = true;
    poll_thread.join();
}

void set_slider_leds(const uint8_t* rgb);

void chuni_io_slider_set_leds(const uint8_t* rgb) {
    set_slider_leds(rgb);
}

HRESULT chuni_io_led_init() {
    LOG;

    log.println("LEDs initialized");

    return S_OK;
}

void chuni_io_led_set_colors(uint8_t board, uint8_t* rgb) {
    if (board == 2) {
        set_slider_leds(rgb);
    }
}

auto last_print = std::chrono::steady_clock::now();
int count_since_last = 0;
void set_slider_leds(const uint8_t* rgb) {
    LOG;
    const pixel* data = reinterpret_cast<const pixel*>(rgb);

    auto begin = std::chrono::steady_clock::now();

    slider_led_lo lo;
    lo.type = report_type::led_slider_lo16;
    for (int i = 0; i < 16; ++i) {
        lo.pixels[i].r = data[30 - i].g;
        lo.pixels[i].g = data[30 - i].b;
        lo.pixels[i].b = data[30 - i].r;
    }

    if (!hid.send_leds(lo)) {
        log.println("LED error (lo16) error {}", GetLastError());
        return;
    }

    auto lo_done = std::chrono::steady_clock::now();

    slider_led_hi hi;
    hi.type = report_type::led_slider_hi15;
    
    for (int i = 16; i < 31; ++i) {
        hi.pixels[i - 16].r = data[30 - i].g;
        hi.pixels[i - 16].g = data[30 - i].b;
        hi.pixels[i - 16].b = data[30 - i].r;
    }

    if (!hid.send_leds(hi)) {
        log.print("LED error died (hi15) error {}", GetLastError());
        return;
    }

    auto hi_done = std::chrono::steady_clock::now();

    auto lo_elapsed = lo_done - begin;
    auto hi_elapsed = hi_done - lo_done;

    if (hi_done - last_print > std::chrono::milliseconds(250)) {
        log.println("Sending data took {:.3f} ms for lo, {:.3f} ms for hi, {} times since last report", lo_elapsed.count() / 1e6, hi_elapsed.count() / 1e6, count_since_last);
        last_print = hi_done;
        count_since_last = 0;
    } else {
        count_since_last += 1;
    }
}