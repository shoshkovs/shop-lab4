#include "TraceLog.h"

std::atomic<bool> TraceLog::enabled_{false};

void TraceLog::log(const std::string& source,
                   const std::string& operation,
                   const std::string& result,
                   std::ostream& output) noexcept {
    if (!enabled_.load()) {
        return;
    }
    try {
        output << '[' << source << "] " << operation << ": " << result << '\n';
    } catch (...) {
    }
}

void TraceLog::setEnabled(bool enabled) noexcept {
    enabled_.store(enabled);
}

bool TraceLog::isEnabled() noexcept {
    return enabled_.load();
}
