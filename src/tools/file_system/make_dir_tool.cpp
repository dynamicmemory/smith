#include "make_dir_tool.hpp"

#include <filesystem>
#include <string>

MakeDirTool::MakeDirTool() : BaseTool (
    "make_dir_tool",
    "Create a directory, including missing parent directories.",
    {
        {"type", "function"},
        {"function", {
            {"name", "make_dir_tool"},
            {"description", "Create a directory and any missing parent directories."},
            {"parameters", {
                {"type", "object"},
                {"properties", {
                    {"path", {
                        {"type", "string"},
                        {"description", "Directory path to create."}
                    }}
                }},
                {"required", {"path"}}
            }}
        }}
    }
) {}

ToolResult MakeDirTool::execute(ExecutionContext &, const Json &arguments) {
    namespace fs = std::filesystem;

    const std::string path = arguments.at("path").get<std::string>();

    try {
        if (path.empty())
            throw std::runtime_error("Directory path cannot be empty");

        if (fs::exists(path))
            throw std::runtime_error("Path already exists: " + path);

        if (!fs::create_directories(path))
            throw std::runtime_error("Failed to create directory: " + path);

        return {"", "make_dir_tool", ToolStatus::success,
                {Json("Created directory: " + path)}};

    } catch (const std::exception &e) {
        return {"", "make_dir_tool", ToolStatus::error, {Json(e.what())}};
    }
}
