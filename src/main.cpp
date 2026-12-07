#include "types.hpp"
#include "agent.hpp"
#include "llm_client.hpp"

#include "web_search_tool.hpp"
#include "list_files_tool.hpp"
#include "read_file_tool.hpp"
#include "create_file_tool.hpp"
#include "delete_file_tool.hpp"
#include "create_tasks_tool.hpp"
#include "reflection_tool.hpp"
#include "agent_tool.hpp"
#include "make_dir_tool.hpp"

#include "bash_tool.hpp"
#include "upload_file_tool.hpp"
#include "download_file_tool.hpp"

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
    DownloadFileTool download_file_sandbox;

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

    Agent python_agent(
            client,
            {&list_files, &read_files, &create_file, &make_dir, &create_task, &reflection},
             // &bash, &upload_file_sandbox, &download_file_sandbox},
            // "You are a senior Python engineer. You write beautiful, perfect, type annontated "
            // "python. You have many skills at your disposal, use them in your pursuits",
            "You are a useful assistant",
            100,
            "python_professional",
            std::nullopt,
            {},
            {},
            {memory_callback, optimizer_callback},
            {memory_extraction_callback},
            "bubblewrap",//std::nullopt,
            std::filesystem::path("skills"),
            {},
            "Python software engineer",
            false
        );

    AgentResult result = python_agent.run(
            "Go through every code file in the current project "
            "and count all the lines of code, tell me how many there are in the project "
            "and how many files are in the project too. You will find every file in "
            "the src dir, separated into their different pieces, the project is written in C++. "
            "Used the list_files_tool and the read_files_tool to accomplish this "
        );
    // AgentResult result = python_agent.run(
    //         "Build me a csv parser in python inside of your sandboxed environment. "
    //         "Test that the parser works on some fake data you make up. "
    //         "Then download the parser from the sandbox to the host machines projects "
    //         "directory, DO NOT STOP WORKING UNTIL WE HAVE A WORKING PARSER OUTSIDE "
    //         "OF THE SANDBOX."
    //     );

    if (result.output.has_value()) {
        if (const auto *output = std::get_if<Json>(&*result.output))
            std::cout << output->dump(4) << '\n';
        else 
            std::cout << std::get<std::string>(*result.output) << '\n';
    }

    curl_global_cleanup();
    return 0;
}
