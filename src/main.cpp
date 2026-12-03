#include "types.hpp"
#include "agent.hpp"
#include "llm_client.hpp"

#include "web_search_tool.hpp"
#include "list_files_tool.hpp"
#include "read_file_tool.hpp"
#include "create_file_tool.hpp"
#include "delete_file_tool.hpp"
#include "bash_tool.hpp"
#include "upload_file_tool.hpp"
#include "create_tasks_tool.hpp"
#include "reflection_tool.hpp"
#include "agent_tool.hpp"
#include "make_dir_tool.hpp"

#include "json_memory_store.hpp"
#include "memory_manager.hpp"

#include "memory_injection_callback.hpp"
#include "search_compressor_callback.hpp"

#include "context_optimizer.hpp"

#include "skill_loader.hpp"

#include "sequential_workflow.hpp"
#include "parallel_workflow.hpp"
#include "loop_workflow.hpp"

#include <curl/curl.h>
#include <iostream>
#include <regex>

const std::string model = "qwen3.5:9b";
const std::string embed_model = "nomic-embed-text";


int main() {
    curl_global_init(CURL_GLOBAL_DEFAULT);

    LlmClient client(model);
    ListFilesTool list_files;
    ReadFileTool read_files;
    CreateFileTool create_file;
    DeleteFileTool delete_file;
    MakeDirTool make_dir;
    WebSearchTool search;

    CreateTasksTool create_task;
    ReflectionTool reflection;
    BashTool bash;
    UploadFileTool upload_file_sandbox;

    ContextOptimizer optimizer(client);
    JsonMemoryStore memory_store("memories.json");
    MemoryManager memory_manager(memory_store, client);

    BeforeLlmCallback memory_callback = make_memory_injection_callback(memory_manager);
    AfterRunCallback memory_extraction_callback = [&memory_manager](ExecutionContext &context) {
        memory_manager.extract_memories(context.events());
    };

    BeforeLlmCallback optimizer_callback = 
        [&optimizer](ExecutionContext &context, LlmRequest &request) {
            return optimizer(context, request);
        };

    Agent python_rewriter(
            client,
            {
            &list_files,
            &read_files,
            &create_file,
            &make_dir,
            &create_task,
            &reflection,
            &bash
            },
            "You are a senior Python engineer. Your task is to analyse the existing "
            "C++ AI agent project and recreate it in Python. Preserve its functionality "
            "and architectural responsibilities, but use idiomatic Python. Work "
            "incrementally, test your implementation, and report missing functionality."
            " Create a new directory called python and build the project inside of it.",
            100,
            "python_rewriter",
            std::nullopt,
            {},
            {},
            {memory_callback, optimizer_callback},
            {memory_extraction_callback},
            "bubblewrap",
            std::filesystem::path("skills"),
            {},
            "Python software engineer responsible for rebuilding the Smith project",
            false
        );

    AgentResult result = python_rewriter.run(
            "Analyse the entire Smith C++ project located at ../smith.\n\n"
            "Rebuild the project as a Python implementation in ../smith_python.\n\n"
            "First inspect the complete project and understand its architecture. "
            "Create an implementation plan before writing code. "
            "Then implement the project incrementally, testing each major component.\n\n"
            "Do not modify, delete, or overwrite anything in the original C++ project. "
            "Do not mechanically translate C++ syntax into Python. "
            "Preserve functionality while using idiomatic Python.\n\n"
            "Maintain a report of implemented features, outstanding work, "
            "and differences from the original implementation."
        );

    if (result.output.has_value()) {
        if (const auto *output = std::get_if<Json>(&*result.output))
            std::cout << output->dump(4) << '\n';
        else 
            std::cout << std::get<std::string>(*result.output) << '\n';
    }

    curl_global_cleanup();
    return 0;
}

// int main(void) {
//     curl_global_init(CURL_GLOBAL_DEFAULT);
//
//     auto skills = discover_skills("skills");
//
//     for (const auto &skill : skills) {
//         std::cout << "Name: " << skill.name << '\n';
//         std::cout << "Description: " << skill.description << '\n';
//         std::cout << "Path: " << skill.path << '\n';
//     }
//
//     LlmClient client(model);
//     ListFilesTool ls;
//     ReadFileTool rd;
//     CreateFileTool cf;
//     DeleteFileTool df;
//     WebSearchTool search;
//
//     CreateTasksTool tt;
//     ReflectionTool rf;
//     BashTool bt;
//     UploadFileTool ft;
//
//     ContextOptimizer optimizer(client);
//     JsonMemoryStore memory_store("memories.json");
//     MemoryManager memory_manager(memory_store, client);
//
//     BeforeLlmCallback memory_callback = make_memory_injection_callback(memory_manager);
//     AfterRunCallback memory_extraction_callback = [&memory_manager](ExecutionContext &context) {
//         memory_manager.extract_memories(context.events());
//     };
//
//     BeforeLlmCallback optimizer_callback = 
//         [&optimizer](ExecutionContext &context, LlmRequest &request) {
//             return optimizer(context, request);
//         };
//
//     Agent agent(client, 
//                 {&ls, &rd, &cf, &df, &search, &tt, &rf, &bt, &ft}, 
//                 "You are a useful assistant/agent, you have the ability to use tools"
//                 " conduct research, and plan out tasks. Use your facilities when you "
//                 "feel it is needed instead of your base knowledge and reasoning",
//                 100,
//                 "agent",
//                 std::nullopt,
//                 {},
//                 {search_compressor_callback},
//                 {memory_callback, optimizer_callback},
//                 {memory_extraction_callback},
//                 "bubblewrap",
//                 std::filesystem::path("skills")
//             );
//
//     AgentResult result = agent.run(
//     "I need to merge multiple PDF files into one document. "
//     "Use your pdf-merge skill. Read its SKILL.md and explain "
//     "the steps and Python code required."
//             );
//
//     if (result.output.has_value()) {
//         if (const auto *output = std::get_if<Json>(&*result.output))
//             std::cout << output->dump(4) << '\n';
//         else 
//             std::cout << std::get<std::string>(*result.output) << '\n';
//     }
//
//     curl_global_cleanup();
//     return 0;
// }
