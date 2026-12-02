#pragma once

#include "base_tool.hpp"
#include "agent.hpp"

class AgentTool : public BaseTool {
public:
    explicit AgentTool(Agent &agent);

    ToolResult execute(ExecutionContext &context, const Json &arguments) override;
private:
    Agent &agent;
};
