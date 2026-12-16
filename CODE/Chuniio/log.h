#pragma once

#include <string>
#include <format>

#include <Windows.h>

class chu_log;

#define LOG static auto log = logger.scoped(__FUNCTION__, __FUNCTIONW__)

class log_scope {
    public:
    log_scope(std::string_view scope, std::wstring_view wname, chu_log& logger);

    // Nested scopes
    log_scope scoped(std::string_view name, std::wstring_view wname);

    void print(std::string_view msg);
    void print(std::wstring_view msg);

    template <typename... Args>
    void print(std::format_string<Args...> fmt, Args&&... args) {
        return print(std::format(fmt, std::forward<Args>(args)...));
    }

    template <typename... Args>
    void print(std::wformat_string<Args...> fmt, Args&&... args) {
        return print(std::format(fmt, std::forward<Args>(args)...));
    }

    void println(std::string_view msg);
    void println(std::wstring_view msg);

    template <typename... Args>
    void println(std::format_string<Args...> fmt, Args&&... args) {
        return println(std::format(fmt, std::forward<Args>(args)...));
    }

    template <typename... Args>
    void println(std::wformat_string<Args...> fmt, Args&&... args) {
        return println(std::format(fmt, std::forward<Args>(args)...));
    }

    private:
    std::string _scope;
    std::wstring _wscope;

    chu_log& _logger;
};

class chu_log {
    public:
    ~chu_log();

    chu_log();

    log_scope scoped(std::string_view name, std::wstring_view wname);

    protected:
    void print(std::string_view msg) const;
    void print(std::wstring_view msg) const;

    friend class log_scope;

    private:
    HANDLE _stdout;
};
