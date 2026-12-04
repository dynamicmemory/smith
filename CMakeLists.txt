cmake_minimum_required(VERSION 3.20)
project(smith VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(CTest)

find_package(CURL REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)

add_executable(smith
    src/main.cpp

    src/llm/llm_client.cpp
    src/llm/ollama.cpp

    src/agent/agent.cpp
    src/agent/sequential_workflow.cpp
    src/agent/parallel_workflow.cpp
    src/agent/loop_workflow.cpp
    src/agent/agents.cpp

    src/rag/rag.cpp

    src/tools/web_search/web_search_tool.cpp
    src/tools/file_system/list_files_tool.cpp
    src/tools/file_system/read_file_tool.cpp
    src/tools/file_system/create_file_tool.cpp
    src/tools/file_system/delete_file_tool.cpp
    src/tools/file_system/make_dir_tool.cpp
    src/tools/agent_tool.cpp
    src/tools/transfer_to_agent_tool.cpp

    src/callbacks/approval_callback.cpp
    src/callbacks/search_compressor_callback.cpp
    src/callbacks/optimizer_callback.cpp

    src/memory/context_optimizer.cpp
    src/memory/session_manager.cpp 
    src/memory/in_memory_session_manager.cpp
    src/memory/memory_manager.cpp
    src/memory/json_memory_store.cpp
    src/memory/recall_memory_tool.cpp
    src/memory/memory_injection_callback.cpp

    src/planning/create_tasks_tool.cpp
    src/planning/reflection_tool.cpp

    src/code_execution/sandbox.cpp
    src/code_execution/execute_python_tool.cpp
    src/code_execution/bash_tool.cpp
    src/code_execution/upload_file_tool.cpp
    src/code_execution/download_file_tool.cpp

    src/skills/skill_loader.cpp
)


target_include_directories(smith PRIVATE 
    src
    src/core
    src/agent
    src/tools
    src/tools/file_system
    src/tools/web_search
    src/rag
    src/llm
    src/callbacks
    src/memory
    src/planning
    src/code_execution
    src/skills
)

target_link_libraries(smith PRIVATE CURL::libcurl nlohmann_json::nlohmann_json)
target_compile_options(smith PRIVATE -Wall -Wextra -Wpedantic)
