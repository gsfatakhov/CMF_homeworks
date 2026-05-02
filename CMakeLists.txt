cmake_minimum_required(VERSION 3.20)

project(CMFHomeworks LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(FetchContent)

FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_MakeAvailable(nlohmann_json)

add_executable(task1_simple
    task1_standart.cpp
    MarketDataEvent.cpp
)

target_link_libraries(task1_simple PRIVATE nlohmann_json::nlohmann_json)

add_executable(task1_hard
    task1_hard.cpp
    MarketDataEvent.cpp
)

target_link_libraries(task1_hard PRIVATE nlohmann_json::nlohmann_json)
