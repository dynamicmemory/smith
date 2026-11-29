#include "upload_file_tool.hpp"

UploadFileTool::UploadFileTool() : BaseTool(
    "upload_file_tool",
    "Upload a local file into the isolated sandbox.",
    {
        {"type", "function"},
        {"function", {
            {"name", "upload_file_tool"},
            {"description", "Upload a local file into the sandbox. Optionally specify its destination path inside /tmp."},
            {"parameters", {
                {"type", "object"},
                {"properties", {
                    {"local_path", {
                        {"type", "string"},
                        {"description", "Path to the file on the host system."}
                    }},
                    {"sandbox_path", {
                        {"type", "string"},
                        {"description", "Destination path inside /tmp. Optional."}
                    }}
                }},
                {"required", {"local_path"}}
            }}
        }}
    }
) {}

ToolResult UploadFileTool::execute(ExecutionContext &context, const Json &arguments) {
      if (!context.code_env)
        return {"", "upload_file_tool", ToolStatus::error,
                {Json("No sandbox is available.")}};

      try { 
          std::string local_path = arguments.at("local_path").get<std::string>();
          std::string sandbox_path = arguments.value("sandbox_path", "");

          if (sandbox_path.empty()) 
              sandbox_path = "/tmp/" + std::filesystem::path(local_path).filename().string();

          SandboxResult result = context.code_env->upload_file(local_path, sandbox_path);

          return { "", "upload_file_tool", result.success ? ToolStatus::success : ToolStatus::error, 
              { Json{{"stdout", result.stdout_output},
                      {"stderr", result.stderr_output},
                      {"error", result.error},
                      {"exit_code", result.exit_code}} }
        };

      }
      catch (const std::exception &e) {
        return {"", "upload_file_tool", ToolStatus::error,
                {Json(e.what())}};
      }
}
