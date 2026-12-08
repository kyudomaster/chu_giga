#include "usb.h"

#include "defs.h"

#include "air.h"
#include "slider.h"

chu_usb::chu_usb(chu_air& air, chu_slider& slider)
    : _air { air }
    , _slider { slider } {
    _hid.setPollInterval(1);
    _hid.setReportDescriptor(desc_hid_report, sizeof(desc_hid_report));
    _hid.setStringDescriptor("chu_gamepad");
}

void chu_usb::setup() {
#if USE_SERIAL
    Serial.println("[chu_usb] setup");
#endif

    if (!_hid.begin()) {
#if USE_SERIAL
        Serial.println("[chu_usb] Failed to start HID device");
    } else {
        Serial.println("[chu_usb] Started HID device");
#endif
    }

    _air.setup();
    _slider.setup();

    pinMode(D13, INPUT_PULLUP);
    pinMode(D14, INPUT_PULLUP);
    pinMode(D15, INPUT_PULLUP);
}

bool chu_usb::ready() {
    return _hid.ready();
}

bool chu_usb::tick() {
    _update_buttons();
    _report.air = _air.tick();
    _report.slider = _slider.tick();

    return _send_report();
}

void chu_usb::_update_buttons() {
    // _report.buttons += 1;
    _report.buttons = 
          (digitalRead(D15) == LOW)
        | (digitalRead(D14) == LOW) << 1
        | (digitalRead(D13) == LOW) << 2;
}

bool chu_usb::_send_report() {
    return _hid.sendReport(0, &_report, sizeof(_report));
}
