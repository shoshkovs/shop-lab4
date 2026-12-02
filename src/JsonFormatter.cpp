#include "JsonFormatter.h"

#include <cstdio>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

namespace {
// строка JSON по RFC 8259: кавычки, обратная косая и управляющие символы экранируются
// байты UTF-8 выше 0x7F передаются как есть
std::string escapeJson(const std::string& text) {
    std::string result;
    result.reserve(text.size() + 2);
    for (char symbol : text) {
        const unsigned char code = static_cast<unsigned char>(symbol);
        switch (symbol) {
            case '"':
                result += "\\\"";
                break;
            case '\\':
                result += "\\\\";
                break;
            case '\b':
                result += "\\b";
                break;
            case '\f':
                result += "\\f";
                break;
            case '\n':
                result += "\\n";
                break;
            case '\r':
                result += "\\r";
                break;
            case '\t':
                result += "\\t";
                break;
            default:
                if (code < 0x20) {
                    char buffer[8];
                    std::snprintf(buffer, sizeof(buffer), "\\u%04x", code);
                    result += buffer;
                } else {
                    result += symbol;
                }
        }
    }
    return result;
}

// маленький сериализатор плоского объекта из строковых полей
class JsonObjectWriter {
public:
    JsonObjectWriter& add(const std::string& key, const std::string& value) {
        fields_.emplace_back(key, value);
        return *this;
    }

    std::string str() const {
        std::ostringstream output;
        output << '{';
        for (std::size_t index = 0; index < fields_.size(); ++index) {
            output << (index == 0 ? "" : ",") << '"' << escapeJson(fields_[index].first)
                   << "\":\"" << escapeJson(fields_[index].second) << '"';
        }
        output << '}';
        return output.str();
    }

private:
    std::vector<std::pair<std::string, std::string>> fields_;
};
}

std::string JsonFormatter::format(const LogEvent& event) const {
    return JsonObjectWriter()
        .add("timestamp", event.timestamp)
        .add("level", toString(event.level))
        .add("source", event.source)
        .add("message", event.message)
        .str();
}

std::string JsonFormatter::getName() const {
    return "json";
}
