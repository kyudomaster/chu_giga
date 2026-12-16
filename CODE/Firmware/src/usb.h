#pragma once

#include "defs.h"

#include <Adafruit_TinyUSB.h>

constexpr uint8_t desc_hid_report[] {
    HID_USAGE_PAGE_N ( HID_USAGE_PAGE_VENDOR, 2   ),
    HID_USAGE        ( 0x01                       ),
    HID_COLLECTION   ( HID_COLLECTION_APPLICATION ),
      /* Input data */
      HID_REPORT_ID  ( report_type::input )
      
      /* Height */ 
      HID_USAGE       ( 0x02 ),
      HID_LOGICAL_MIN ( 0x00 ),
      HID_LOGICAL_MAX ( 0xff ),
      HID_REPORT_SIZE ( 8    ),
      HID_REPORT_COUNT( 1    ),
      HID_INPUT       ( HID_DATA | HID_VARIABLE | HID_ABSOLUTE ),

      /* Slider map */
      HID_USAGE       ( 0x03 ),
      HID_LOGICAL_MIN ( 0x00 ),
      HID_LOGICAL_MAX ( 0x01 ),
      HID_REPORT_SIZE ( 1    ),
      HID_REPORT_COUNT( 32   ),
      HID_INPUT       ( HID_DATA | HID_ARRAY | HID_ABSOLUTE ),

      /* Control buttons */
      HID_USAGE       ( 0x04 ),
      HID_LOGICAL_MIN ( 0x00 ),
      HID_LOGICAL_MAX ( 0x01 ),
      HID_REPORT_SIZE ( 1    ),
      HID_REPORT_COUNT( 8   ),
      HID_INPUT       ( HID_DATA | HID_ARRAY | HID_ABSOLUTE ),

      /* Lower 16 LEDs */
      HID_REPORT_ID    ( report_type::led_slider_lo16 )
      HID_USAGE        ( 0x05 ),
      HID_LOGICAL_MIN  ( 0    ),
      HID_LOGICAL_MAX_N( 0xffffff, 3 ),
      HID_REPORT_SIZE  ( 24   ),
      HID_REPORT_COUNT ( 16   ),
      HID_OUTPUT       ( HID_DATA | HID_ARRAY | HID_ABSOLUTE ),

      /* Upper 15 LEDs */
      HID_REPORT_ID    ( report_type::led_slider_hi15 )
      HID_USAGE        ( 0x06 ),
      HID_LOGICAL_MIN  ( 0    ),
      HID_LOGICAL_MAX_N( 0xffffff, 3 ),
      HID_REPORT_SIZE  ( 24   ),
      HID_REPORT_COUNT ( 15   ),
      HID_OUTPUT       ( HID_DATA | HID_ARRAY | HID_ABSOLUTE ),
    HID_COLLECTION_END 
};

class chu_air;
class chu_slider;
class chu_leds;

class chu_usb {
    public:
    chu_usb(chu_air& air, chu_slider& slider, chu_leds& leds);

    void setup();

    bool ready();

    bool tick();

    private:
    chu_air& _air;
    chu_slider& _slider;
    chu_leds& _leds;
    
    report_data _report;
    Adafruit_USBD_HID _hid;

    void _update_buttons();
    bool _send_report();
};
