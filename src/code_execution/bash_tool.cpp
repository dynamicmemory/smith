#include "bash_tool.hpp"
#include "sandbox.hpp"

BashTool::BashTool() : BaseTool(
  "bash_tool",
    "Execute a bash command inside the isolated sandbox.",
    {
        {"type", "function"},
        {"function", {
            {"name", "bash_tool"},
            {"description", "Execute a shell command inside the sandbox and return stdout, stderr, errors, and exit code."},
            {"parameters", {
                {"type", "object"},
                {"properties", {
                    {"command", {
                        {"type", "string"},
                        {"description", "The bash command to execute."}
                    }}
                }},
                {"required", {"command"}}
            }}
        }}
    }
) {}


ToolResult BashTool::execute(ExecutionContext &context, const Json &arguments) {
    if (!context.code_env)
        return { "", "bash_tool", ToolStatus::error, { Json("No sandbox is available") }
        };

    try {
        SandboxResult result = context.code_env->run_command(arguments.at("command").get<std::string>());
        return { "", "bash_tool", result.success ? ToolStatus::success : ToolStatus::error, 
               { Json{{"stdout", result.stdout_output},
                      {"stderr", result.stderr_output},
                      {"error", result.error},
                      {"exit_code", result.exit_code}} }
        };
    }
    catch (const std::exception &e) {
        return { "", "bash_tool", ToolStatus::error, { Json(e.what()) }
        };
    }
}
