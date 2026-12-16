#include "hid.h"

#include "log.h"

#include <string>
#include <cstring>
#include <format>
#include <vector>
#include <optional>
#include <string_view>

#include <hidsdi.h>
#include <devguid.h>
#include <setupapi.h>

static constexpr uint16_t VID = 0x2E8A;
static constexpr uint16_t PID = 0x000F;

extern void message(const std::wstring& msg);

extern chu_log logger;

std::optional<std::wstring> get_chuni_device_path() {
    LOG;

	GUID hidclass_guid = GUID_DEVCLASS_HIDCLASS;
    const GUID* guid = &hidclass_guid;
    HidD_GetHidGuid(&hidclass_guid);

    HDEVINFO dev_info = SetupDiGetClassDevs(guid, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (dev_info == INVALID_HANDLE_VALUE) {
        log.println("SetupDiGetClassDevs failed: {}", GetLastError());
        return std::nullopt;
    }

    std::wstring search_string = std::format(L"vid_{:04x}&", VID);

    log.println(L"Searching for {}", search_string);

    SP_DEVICE_INTERFACE_DATA interface_data {
        .cbSize = sizeof(SP_DEVICE_INTERFACE_DATA)
    };

    std::vector<std::byte> buf;

    for (DWORD i = 0; SetupDiEnumDeviceInterfaces(dev_info, nullptr, guid, i, &interface_data); ++i) {
        DWORD size = 0;

        /* This errors even if it works so just ignore it */
        SetupDiGetDeviceInterfaceDetail(dev_info, &interface_data, nullptr, 0, &size, nullptr);

        if (size > buf.size()) {
            buf.resize(size);
        }

        std::fill_n(buf.begin(), size, std::byte{});

        auto detail_data = reinterpret_cast<PSP_DEVICE_INTERFACE_DETAIL_DATA>(buf.data());
        detail_data->cbSize = sizeof(SP_INTERFACE_DEVICE_DETAIL_DATA);

        if (!SetupDiGetDeviceInterfaceDetail(dev_info, &interface_data, detail_data, size, &size, nullptr)) {
            continue;
        }

        if (std::wstring_view(detail_data->DevicePath).contains(search_string)) {
            SetupDiDestroyDeviceInfoList(dev_info);

            log.println(L"Found device at: {}", detail_data->DevicePath);
            return detail_data->DevicePath;
        }
    }

    SetupDiDestroyDeviceInfoList(dev_info);

    log.println("Failed to find suitable device");
    return std::nullopt;
}

chu_hid::~chu_hid() {
    _stop_thread = true;
    _usb_thread.join();

	CloseHandle(_file);
}

bool chu_hid::init() {
    LOG;

    if (_initialized) {
        log.println("Already initialized");
        return true;
    }

    if (!_try_connect()) {
        return false;
    }

    _usb_thread = std::thread([this] {
        #pragma warning(push)
        #pragma warning(disable: 4456)
        LOG;
        #pragma warning(pop)

        log.println("Started USB read thread");

        report_data report;
        while (!_stop_thread) {
            //log.println("Reading USB report");

            //auto begin = std::chrono::steady_clock::now();
            if (!read_report(report)) {
                log.println("Failed to read report");
                break;
            }

            //auto end = std::chrono::steady_clock::now();
            //log.println("  Done in {:.3f} ms", (end - begin).count() / 1e6);

            if (report.type != report_type::input) {
                log.println("Invalid input type: {}", static_cast<uint8_t>(report.type));
                break;
            }

            _report = report;
        }

        log.println("Stopping USB thread");
    });

    _initialized = true;

    log.println("Initialized HID");

    return true;
}

bool chu_hid::_try_connect() {
    std::unique_lock lock { _conn_mutex };

    LOG;

    if (_initialized && !_reconnect) {
        log.println("Already connected");
        return true;
    }

    if (_file != INVALID_HANDLE_VALUE) {
        CloseHandle(_file);
        _file = INVALID_HANDLE_VALUE;
    }

    if (_path.empty()) {
        auto path = get_chuni_device_path();
        if (!path) {
            return false;
        }

        _path = path.value();
    }
    
	_file = CreateFile(
        _path.c_str(),
        GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OVERLAPPED,
        nullptr
    );

    if (_file == INVALID_HANDLE_VALUE) {
        if (!_reconnect) {
            log.println("Failed to open device: {}", GetLastError());
        }

        return false;
    }

    log.println("Connected to controller");

    if (_reconnect) {
        _reconnect = false;
    }

    return true;
}

bool chu_hid::read_report(report_data& res) {
    LOG;

    if (_reconnect && !_try_connect()) {
        // log.println("Failed to reconnect, retrying");
        res.air = 0;
        res.buttons = 0;
        res.slider = 0;
        res.type = report_type::input;
        return true; // Fakeout again
    }

    DWORD read = 0;

    OVERLAPPED ov{};

    if (!ReadFile(_file, &res, sizeof(report_data), nullptr, &ov)) {
        DWORD err = GetLastError();
        if (err != ERROR_IO_PENDING) {
            if (err == 1167) {
                log.println("Disconnected, waiting for reconnect...");
                _reconnect = true;
                res.air = 0;
                res.buttons = 0;
                res.slider = 0;
                res.type = report_type::input;
                return true; // Fakeout
            }

            log.println("ReadFile error: {}", GetLastError());

            return false;
        }
    }

    for (;;) {
        if (!GetOverlappedResult(_file, &ov, &read, true)) {
            log.println("GetOverlappedResult error: {}", GetLastError());
            return false;
        }

        if (ov.Internal != STATUS_PENDING) {
            break;
        }
    }

    if (read != sizeof(report_data) && read != 0) {
        log.println("Read size mismatch, expected {} but got {} (error: {}, internal: {:x})", sizeof(report_data), read, GetLastError(), ov.Internal);
        return false;
    }

    return true;
}

bool chu_hid::send_leds(const slider_led_lo& lo) {
    LOG;

    if (_reconnect && !_try_connect()) {
        // Pretend we sent it
        return true;
    }

    DWORD written = 0;

    OVERLAPPED ov{};

    if (!WriteFile(_file, &lo, sizeof(slider_led_lo), nullptr, &ov)) {
        DWORD err = GetLastError();

        if (err != ERROR_IO_PENDING) {
            if (err == 1167) {
                log.println("Disconnected, waiting for reconnect...");
                _reconnect = true;
                return true;
            }

            log.println("Failed to send: {}", GetLastError());
            return false;
        }
    }

    for (;;) {
        if (!GetOverlappedResult(_file, &ov, &written, true)) {
            log.println("GetOverlappedResult error: {}", GetLastError());
            return false;
        }

        if (ov.Internal != STATUS_PENDING) {
            break;
        }
    }

    if (written != sizeof(slider_led_lo)) {
        log.println("Write size mismatch, expected {} but got {} (error: {}, internal: {:x})", sizeof(slider_led_lo), written, GetLastError(), ov.Internal);
        return false;
    }

    return true;
}

bool chu_hid::send_leds(const slider_led_hi& hi) {
    LOG;

    if (_reconnect && !_try_connect()) {
        return true;
    }

    DWORD written = 0;

    char buf[49]{};
    memcpy(buf, &hi, sizeof(slider_led_hi));

    OVERLAPPED ov{};

    if (!WriteFile(_file, buf, sizeof(buf), nullptr, &ov)) {
        DWORD err = GetLastError();

        if (err != ERROR_IO_PENDING) {
            if (err == 1167) {
                log.println("Disconnected, waiting for reconnect...");
                _reconnect = true;
                return true;
            }

            log.println("Failed to send: {}", GetLastError());
            return false;
        }
    }

    for (;;) {
        if (!GetOverlappedResult(_file, &ov, &written, true)) {
            log.println("GetOverlappedResult error: {}", GetLastError());
            return false;
        }

        if (ov.Internal != STATUS_PENDING) {
            break;
        }
    }

    if (written != sizeof(buf)) {
        log.println("Write size mismatch, expected {} but got {} (error: {}, internal: {:x})", sizeof(slider_led_lo), written, GetLastError(), ov.Internal);
        return false;
    }

    return true;
}

uint32_t chu_hid::slider() const {
    return _report.load().slider;
}

uint8_t chu_hid::air() const {
    return _report.load().air;
}

bool chu_hid::test() const {
    return _report.load().buttons & 0b001;
}

bool chu_hid::service() const {
    return _report.load().buttons & 0b010;
}

bool chu_hid::coin() const {
    return _report.load().buttons & 0b100;
}
