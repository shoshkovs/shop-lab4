#pragma once

#include "ILogger.h"

#include <cstddef>
#include <memory>
#include <string>

// прокси журнала: тот же интерфейс, что у логгеров
// выбирает получателя и формат, форматирует событие один раз и передает строку дальше
// предметных операций не выполняет, ошибки записи не пробрасывает в магазин
class LoggingProxy : public ILogger {
public:
    // по умолчанию консоль и текстовый формат
    LoggingProxy();
    LoggingProxy(std::unique_ptr<ILogger> logger, std::unique_ptr<ILogFormatter> formatter);

    void log(const LogEvent& event) override;
    void setFormatter(std::unique_ptr<ILogFormatter> formatter) override;
    void write(const std::string& line) override;
    bool isEnabled() const override;
    std::string getName() const override;

    // старый логгер уничтожается здесь, файловый при этом закрывается
    void setLogger(std::unique_ptr<ILogger> logger);
    // console, null или file <имя>; при ошибке остается прежний логгер
    void setLoggerFromString(const std::string& type, const std::string& argument = "");
    void setFormatterFromString(const std::string& type);

    std::string getLoggerName() const;
    std::string getFormatterName() const;
    std::size_t getFailedWrites() const;
    const std::string& getLastError() const;

private:
    void recordFailure(const std::string& reason) noexcept;

    std::unique_ptr<ILogger> currentLogger_;
    std::unique_ptr<ILogFormatter> formatter_;
    std::size_t failedWrites_;
    std::string lastError_;
};
