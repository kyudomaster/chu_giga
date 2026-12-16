#include "log.h"

#include <string>
#include <format>

void message(const std::wstring& msg) {
    MessageBox(
        NULL,
        msg.c_str(),
        L"OK",
        MB_ICONEXCLAMATION | MB_OK
    );
}

static void _do_write(HANDLE handle, std::string_view msg) {
    WriteConsoleA(handle, msg.data(), msg.size(), nullptr, nullptr);
}

static void _do_write(HANDLE handle, std::wstring_view msg) {
    WriteConsoleW(handle, msg.data(), msg.size(), nullptr, nullptr);
}

log_scope::log_scope(std::string_view scope, std::wstring_view wname, chu_log& logger)
    : _scope { scope }, _wscope { wname }, _logger { logger } {
    
}

log_scope log_scope::scoped(std::string_view name, std::wstring_view wname) {
    return log_scope {
        std::format("{}::{}", _scope, name),
        std::format(L"{}::{}", _wscope, wname),
         _logger
    };
}

void log_scope::print(std::string_view msg) {
    _logger.print(std::format("[{}] {}", _scope, msg));
}

void log_scope::print(std::wstring_view msg) {
    _logger.print(std::format(L"[{}] {}", _wscope, msg));
}

void log_scope::println(std::string_view msg) {
    _logger.print(std::format("[{}] {}\n", _scope, msg));
}

void log_scope::println(std::wstring_view msg) {
    _logger.print(std::format(L"[{}] {}\n", _wscope, msg));
}

chu_log::chu_log() {
    if (!AllocConsole()) {
        message(std::format(L"AllocConsole failed: {}", GetLastError()));
        std::exit(EXIT_FAILURE); 
    }

    _stdout = GetStdHandle(STD_OUTPUT_HANDLE);

    if (_stdout == INVALID_HANDLE_VALUE) {
        message(std::format(L"GetStdHandle failed: {}", GetLastError()));
        std::exit(EXIT_FAILURE);
    }

    print("Console attached\n");
}

chu_log::~chu_log() {

}

log_scope chu_log::scoped(std::string_view name, std::wstring_view wname) {
    return log_scope { name, wname, *this };
}

void chu_log::print(std::string_view msg) const {
    _do_write(_stdout, msg);
}

void chu_log::print(std::wstring_view msg) const {
    _do_write(_stdout, msg);
}
