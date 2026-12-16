#pragma once

#include <Windows.h>

#include <cstdint>
#include <atomic>
#include <thread>
#include <string>
#include <mutex>

#include "defs.h"

class chu_hid {
    public:
    ~chu_hid();

    bool init();

    bool read_report(report_data& res);
    bool send_leds(const slider_led_lo& lo);
    bool send_leds(const slider_led_hi& hi);

    uint32_t slider() const;
    uint8_t air() const;

    bool test() const;
    bool service() const;
    bool coin() const;

    private:
    bool _try_connect();

    std::mutex _conn_mutex;
    std::atomic_bool _initialized = false;
    std::atomic_bool _reconnect = false;
    HANDLE _file = INVALID_HANDLE_VALUE;
    std::wstring _path;

    std::atomic_bool _stop_thread = false;
    std::thread _usb_thread;

    std::atomic<report_data> _report;
};
