cmake_minimum_required(VERSION 3.20)
project(smith VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(CTest)

# Replace both? of these with personal build
find_package(CURL REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

add_executable(smith
    src/main.cpp

    src/llm/ollama_chat_model.cpp

    src/agent/agent.cpp
)

target_include_directories(smith PRIVATE 
    src
    src/utils
    src/llm
    src/agent
)

# Replace this with own json parser
target_link_libraries(smith PRIVATE CURL::libcurl nlohmann_json::nlohmann_json)

target_compile_options(smith PRIVATE -Wall -Wextra -Wpedantic)
