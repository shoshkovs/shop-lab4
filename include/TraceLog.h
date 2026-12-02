#pragma once

#include <atomic>
#include <iostream>
#include <string>

// отладочная трассировка из работ 2 и 3 (раньше называлась LoggingProxy)
// это не журнал магазина: журнал событий ведет LoggingProxy работы 4
// по умолчанию выключена, чтобы одно событие не попадало в вывод дважды
class TraceLog {
public:
    static void log(const std::string& source,
                    const std::string& operation,
                    const std::string& result,
                    std::ostream& output = std::cout) noexcept;
    static void setEnabled(bool enabled) noexcept;
    static bool isEnabled() noexcept;

private:
    static std::atomic<bool> enabled_;
};
