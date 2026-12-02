#include "FileLogger.h"

#include "LogErrors.h"

std::atomic<int> FileLogger::openFiles_{0};

FileLogger::FileLogger(const std::string& path, FileMode mode,
                       std::unique_ptr<ILogFormatter> formatter)
    : FormattedLogger(std::move(formatter)), path_(path) {
    if (path.empty()) {
        throw LogFileError("Log file name is empty");
    }
    file_.open(path, mode == FileMode::Append ? std::ios::out | std::ios::app
                                              : std::ios::out | std::ios::trunc);
    if (!file_.is_open()) {
        // конструктор не завершен, деструктор не вызовется, счетчик не трогаем
        throw LogFileError("Cannot open log file: " + path);
    }
    ++openFiles_;
}

FileLogger::~FileLogger() {
    // сам файл закроет деструктор члена file_ сразу после этого тела
    --openFiles_;
}

void FileLogger::write(const std::string& line) {
    file_ << line << '\n';
    // сброс после каждой записи: строка не теряется при аварийном завершении
    file_.flush();
    if (!file_) {
        throw LogWriteError("Cannot write to log file: " + path_);
    }
}

std::string FileLogger::getName() const {
    return "file " + path_;
}

const std::string& FileLogger::getPath() const {
    return path_;
}

int FileLogger::getOpenFileCount() {
    return openFiles_.load();
}
