#pragma once

#include "FormattedLogger.h"

#include <atomic>
#include <fstream>
#include <memory>
#include <string>

enum class FileMode { Append, Truncate };

// RAII: файл открывается в конструкторе и закрывается деструктором std::ofstream
// при обычном выходе из области видимости, при исключении и при замене в прокси
class FileLogger : public FormattedLogger {
public:
    explicit FileLogger(const std::string& path, FileMode mode = FileMode::Append,
                        std::unique_ptr<ILogFormatter> formatter = nullptr);
    // владелец открытого файла один: копия закрыла бы файл дважды или писала вперемешку
    FileLogger(const FileLogger& other) = delete;
    FileLogger& operator=(const FileLogger& other) = delete;
    ~FileLogger() override;

    void write(const std::string& line) override;
    std::string getName() const override;
    const std::string& getPath() const;

    // сколько файлов журнала сейчас открыто, для проверки закрытия
    static int getOpenFileCount();

private:
    std::string path_;
    std::ofstream file_;
    static std::atomic<int> openFiles_;
};
