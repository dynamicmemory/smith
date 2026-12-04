#include "download_file_tool.hpp"

#include <filesystem>
#include <fstream>
#include <string>

DownloadFileTool::DownloadFileTool() : BaseTool(
    "download_file_tool",
    "Download a file from the isolated sandbox to the host workspace.",
    {
        {"type", "function"},
        {"function", {
            {"name", "download_file_tool"},
            {"description", "Download a file from the sandbox to the host filesystem. Specify its sandbox source path and host destination path."},
            {"parameters", {
                {"type", "object"},
                {"properties", {
                    {"sandbox_path", {
                        {"type", "string"},
                        {"description", "Path of the file inside the sandbox."}
                    }},
                    {"local_path", {
                        {"type", "string"},
                        {"description", "Destination path on the host."}
                    }}
                }},
                {"required", {"sandbox_path", "local_path"}}
            }}
        }}
    }

) {}

ToolResult DownloadFileTool::execute(ExecutionContext &context, const Json &arguments) {
    if (!context.code_env)
        return {"", "download_file_tool", ToolStatus::error, {Json("No sandbox is available.")}};

    try {
        const std::string sandbox_path = arguments.at("sandbox_path").get<std::string>();
        const std::string local_path = arguments.at("local_path").get<std::string>();

        SandboxResult result = context.code_env->download_file(sandbox_path, local_path);

        return {"", "download_file_tool", ToolStatus::success, 
               { Json{{"stdout", result.stdout_output},
                      {"stderr", result.stderr_output},
                      {"error", result.error},
                      {"exit_code", result.exit_code}} }
        };
    }
    catch (const std::exception &e) {
        return {"", "download_file_tool", ToolStatus::error, {Json(e.what())}};
    }

}
