#include "agent_tool.hpp"

#include <stdexcept>
#include <string>
#include <variant>

AgentTool::AgentTool(Agent &agent) : BaseTool(
        agent.get_name(), 
        "Delegate a task to the specialised agent",
        {
            {"type", "function"},
            {"function", {
                {"name", agent.get_name()},
                {"description", "Delegate a task to the specialised agent"},
                {"parameters", {
                    {"type", "object"},
                    {"properties", {
                        {"request", {
                            {"type", "string"},
                            {"description", "The task or question to delegate"}
                        }}
                    }},
                    {"required", {"request"}}
                }}
            }}
        }
    ),
    agent(agent)
{}

ToolResult AgentTool::execute(ExecutionContext &context, const Json &arguments) {
    try { 
        const std::string request = arguments.at("request").get<std::string>();

        // Run the child agent without passing the parents context 
        AgentResult result = agent.run(request);

        if (result.status == AgentStatus::pending_confirmation)
            throw std::runtime_error("Child agent requires tool confirmation.");

        if (result.status == AgentStatus::error)
            throw std::runtime_error("Child agent failed.");

        if (!result.output.has_value())
            throw std::runtime_error("Child agent returned no output");

        Json output = std::visit(
                [](const auto &value) -> Json { return value; }, *result.output
        );

        return { "", get_name(), ToolStatus::success, {Json(output)} };
    }
    catch (const std::exception &e) {
        return { "", get_name(), ToolStatus::error, {Json(e.what())} };
    }
}
