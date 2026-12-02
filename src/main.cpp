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

    Agent researcher(client, 
                {&list_files, &read_files, &create_file, &search, &create_task, &reflection, &bash, &upload_file_sandbox}, 
                "You are a research specialist"
                " conduct research, and plan out tasks. Use your facilities when you "
                "feel it is needed instead of your base knowledge and reasoning",
                100,
                "researcher",
                std::nullopt,
                {},
                {search_compressor_callback},
                {memory_callback, optimizer_callback},
                {memory_extraction_callback},
                "bubblewrap",
                std::filesystem::path("skills")
            );

    Agent coder(client,
                {&list_files, &read_files, &create_file, &delete_file, &create_task, &reflection, &bash, &upload_file_sandbox}, 
                "You are a python expert, write clean, working code, "
                "execute code to verify your results.",
                100,
                "coder",
                std::nullopt,
                {},
                {search_compressor_callback},
                {memory_callback, optimizer_callback},
                {memory_extraction_callback},
                "bubblewrap",
                std::filesystem::path("skills")
            );

    AgentTool research_tool(researcher);
    AgentTool coder_tool(coder);

    Agent coordinator(client, 
                {&create_task, &reflection, &research_tool, &coder_tool}, 
                "You are the project coordinator, you have the ability to use tools"
                " conduct research, and plan out tasks, delegate tasks to others. "
                "Use your facilities when you "
                "feel it is needed instead of your base knowledge and reasoning",
                100,
                "coordinator",
                std::nullopt,
                {},
                {search_compressor_callback},
                {memory_callback, optimizer_callback},
                {memory_extraction_callback},
                "bubblewrap",
                std::filesystem::path("skills")
            );

    AgentResult result = coordinator.run(
            "Research the current state of humanoid robotics and use Python to "
            "create a comparison of three leading humanoid robots"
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
