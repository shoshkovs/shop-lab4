#pragma once

#include <string>

class ShopFacade;

// команда хранит параметры, получатель это фасад, результат текст для вывода
class Command {
public:
    virtual ~Command() = default;

    virtual std::string execute(ShopFacade& shop) const = 0;
    virtual std::string getName() const = 0;
    // true у set_logger и set_format: они меняют журнал и сами в него не пишутся
    virtual bool isLoggingControl() const { return false; }
};
