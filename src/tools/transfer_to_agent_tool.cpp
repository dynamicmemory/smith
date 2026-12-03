#include "transfer_to_agent_tool.hpp"

#include <stdexcept> 

TransferToAgentTool::TransferToAgentTool(Agent &agent) : BaseTool( 
    "transfer_to_agent",
    "Transfer control to another agent",
    [&agent]() {
            Json agents = Json::array();
            Json descriptions = Json::object();

            for (Agent *target : agent.get_transfer_targets()) {
                agents.push_back(target->get_name());
                descriptions[target->get_name()] = target->get_description();
            }

            return Json{
                {"type", "function"},
                {"function", {
                    {"name", "transfer_to_agent"},
                    {"description", "Transfer control to another agent. Available agents: " + descriptions.dump()},
                    {"parameters", {
                        {"type", "object"},
                        {"properties", {
                            {"agent_name", {
                                {"type", "string"},
                                {"enum", agents},
                                {"description", "The agent to transfer control to"}
                            }}
                        }},
                        {"required", {"agent_name"}}
                    }}
                }}
            };
        }()
    ),
    agent(agent)
{}

ToolResult TransferToAgentTool::execute(ExecutionContext &context, const Json &arguments) {
    try {
        const std::string target = arguments.at("agent_name").get<std::string>();
        Agent *next_agent = agent.find_agent(target);

        if (next_agent == nullptr)
            throw std::runtime_error("Unknown agent: " + target);

        const auto targets = agent.get_transfer_targets();

        bool allowed = false;
        for (Agent *candidate : targets) 
            if (candidate == next_agent) {
                allowed = true;
                break;
            }

        if (!allowed)
            throw std::runtime_error("Agent is not an allowed transfer target: " + target);

        context.transfer_to = target;

        return { "", get_name(), ToolStatus::success,
                 {Json("Transferring control to " + target)}
        };
    } catch (const std::exception &e) {
        return { "", get_name(), ToolStatus::error, {Json(e.what())} };
    }
}
