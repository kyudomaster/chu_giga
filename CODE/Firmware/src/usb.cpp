#include "usb.h"

#include "defs.h"

#include "air.h"
#include "slider.h"
#include "leds.h"

#include <Wire.h>

uint16_t get_report_callback(uint8_t report_id, hid_report_type_t report_type, uint8_t* buffer, uint16_t reqlen);

void set_report_callback(uint8_t report_id, hid_report_type_t report_type, uint8_t const* buffer, uint16_t bufsize);

extern chu_leds leds;
extern chu_usb usb_hid;

chu_usb::chu_usb(chu_air& air, chu_slider& slider, chu_leds& leds)
    : _air { air }
    , _slider { slider }
    , _leds { leds } {
}

void chu_usb::setup() {
#if USE_SERIAL
    Serial.println("[chu_usb] Setup");
#endif

    _hid.enableOutEndpoint(true);
    _hid.setPollInterval(1);
    _hid.setReportDescriptor(desc_hid_report, sizeof(desc_hid_report));
    _hid.setStringDescriptor("chu_gamepad");
    _hid.setReportCallback(get_report_callback, set_report_callback);

    if (!_hid.begin()) {
#if USE_SERIAL
        Serial.println("[chu_usb] Failed to start HID device");
    } else {
        Serial.println("[chu_usb] Started HID device");
#endif
    }

    _air.setup();
    _slider.setup();
    _leds.setup();

    pinMode(D13, INPUT_PULLUP);
    pinMode(D14, INPUT_PULLUP);
    pinMode(D15, INPUT_PULLUP);
}

bool chu_usb::ready() {
    return _hid.ready();
}

slider_led_lo lo{};
slider_led_hi hi{};

uint64_t last = 0;

uint64_t count = 0;

uint64_t button_time = 0;
uint64_t air_time = 0;
uint64_t slider_time = 0;

#define AVG_SIZE 500

bool chu_usb::tick() {
    //uint64_t cur = time_us_64();

    _update_buttons();

    //uint64_t button = time_us_64();
    
    //button_time += (button - cur);
    
    _report.air = _air.tick();
    //uint64_t air = time_us_64();
    //air_time += (air - button);

    _report.slider = _slider.tick();
    
    /*
    uint64_t slider = time_us_64();
    slider_time += (slider - air);

    count += 1;

    if (count == AVG_SIZE) {
#if USE_SERIAL
        Serial.print("Button: ");
        Serial.print(button_time / AVG_SIZE);
        Serial.print(" us/tick (total: ");
        Serial.print(button_time);
        Serial.print(" us), ");
        Serial.print("air: ");
        Serial.print(air_time / AVG_SIZE);
        Serial.print(" us/tick (total: ");
        Serial.print(air_time);
        Serial.print(" us), ");
        Serial.print("slider: ");
        Serial.print(slider_time / AVG_SIZE);
        Serial.print(" us/tick (total: ");
        Serial.print(slider_time);
        Serial.print(" us)\n");
#endif
        count = 0;
        button_time = 0;
        air_time = 0;
        slider_time = 0;
    }*/

    //set_report_callback(0, HID_REPORT_TYPE_OUTPUT, (uint8_t const*)&lo, sizeof(lo));
    //set_report_callback(0, HID_REPORT_TYPE_OUTPUT, (uint8_t const*)&hi, sizeof(hi));

    /*
    leds.set_data(lo);
    leds.set_data(hi);

    if ((++tick_n % 100) == 0) {
        uint64_t cur = time_us_64();
        uint64_t elapsed = cur - last_tick;
        #if USE_SERIAL
        Serial.printf("Avg over last 100 ticks: %lu\n", elapsed / 100);
        #endif

        last_tick = cur;
    }

    if ((cur - last) > 10'000) {
        
        last = cur;
        for (pixel& p : lo.pixels) {
            p.r++;
            p.g++;
            p.b++;
        }

        for (pixel& p : hi.pixels) {
            p.r++;
            p.g++;
            p.b++;
        }
    }*/

    return _send_report();
}

void chu_usb::_update_buttons() {
    _report.buttons = 
          (digitalRead(D15) == LOW)
        | (digitalRead(D14) == LOW) << 1
        | (digitalRead(D13) == LOW) << 2;
}

bool chu_usb::_send_report() {
    return _hid.sendReport(report_type::input, &_report, sizeof(_report));
} 

uint16_t get_report_callback(uint8_t report_id, hid_report_type_t report_type, uint8_t* buffer, uint16_t reqlen) {
    return 0;
}

void set_report_callback(uint8_t report_id, hid_report_type_t type, uint8_t const* buffer, uint16_t bufsize) {
    if (type == HID_REPORT_TYPE_OUTPUT) {
        switch (buffer[0]) {
            case report_type::led_slider_lo16: 
                leds.set_data(*reinterpret_cast<const slider_led_lo*>(buffer));
                break;

            case report_type::led_slider_hi15:
                leds.set_data(*reinterpret_cast<const slider_led_hi*>(buffer));
                break;
        }
    }
}
