cmake_minimum_required(VERSION 3.16)

project(shop_lab4 LANGUAGES CXX)

option(ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

function(enable_project_warnings target_name)
    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

function(enable_project_sanitizers target_name)
    if(ENABLE_SANITIZERS AND CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
        target_compile_options(${target_name} PRIVATE
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
        )
        target_link_options(${target_name} PRIVATE
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
        )
    endif()
endfunction()

enable_testing()

add_library(shop_core
    src/Bread.cpp
    src/CashbackDiscount.cpp
    src/Clothing.cpp
    src/CommandHandler.cpp
    src/Console.cpp
    src/ConsoleLogger.cpp
    src/ConstWarehouseIterator.cpp
    src/CourierDelivery.cpp
    src/CsvFormatter.cpp
    src/DeliveryProxy.cpp
    src/Electronics.cpp
    src/ErrorHandler.cpp
    src/FileLogger.cpp
    src/Food.cpp
    src/FormattedLogger.cpp
    src/FormatterFactory.cpp
    src/FreeDeliveryDiscount.cpp
    src/GiftDiscount.cpp
    src/ILogger.cpp
    src/IObservable.cpp
    src/InfoCommands.cpp
    src/InputParser.cpp
    src/Jacket.cpp
    src/JsonFormatter.cpp
    src/Laptop.cpp
    src/LogEvent.cpp
    src/LogLevel.cpp
    src/LoggingCommands.cpp
    src/LoggingProxy.cpp
    src/Milk.cpp
    src/NullLogger.cpp
    src/Operators.cpp
    src/Order.cpp
    src/OrderCommands.cpp
    src/OrderEvent.cpp
    src/OrderItem.cpp
    src/OrderManager.cpp
    src/OrderMediator.cpp
    src/OrderStatus.cpp
    src/PercentDiscount.cpp
    src/PickupDelivery.cpp
    src/PostDelivery.cpp
    src/Price.cpp
    src/PriceManager.cpp
    src/Product.cpp
    src/ProductCommands.cpp
    src/ProductFactory.cpp
    src/ProductType.cpp
    src/Quantity.cpp
    src/ShopFacade.cpp
    src/Smartphone.cpp
    src/TShirt.cpp
    src/TextFormatter.cpp
    src/TraceLog.cpp
    src/Warehouse.cpp
    src/WarehouseIterator.cpp
    src/Weight.cpp
)
target_include_directories(shop_core PUBLIC include)
enable_project_warnings(shop_core)
enable_project_sanitizers(shop_core)

add_executable(shop_tests tests/test_main.cpp)
target_include_directories(shop_tests PRIVATE tests)
target_link_libraries(shop_tests PRIVATE shop_core)
enable_project_warnings(shop_tests)
enable_project_sanitizers(shop_tests)

add_test(NAME shop_tests COMMAND shop_tests)

add_executable(shop_demo src/main.cpp)
target_link_libraries(shop_demo PRIVATE shop_core)
enable_project_warnings(shop_demo)
enable_project_sanitizers(shop_demo)

add_test(NAME shop_demo_smoke COMMAND shop_demo --demo)
set_tests_properties(
    shop_demo_smoke
    PROPERTIES PASS_REGULAR_EXPRESSION
               "Lab 1 scenario 5.*Lab 2 scenario 5.*Scenario 1.*Scenario 5.*Lab 4 scenario 1.*Lab 4 scenario 2.*Lab 4 scenario 3.*Lab 4 scenario 4"
)
