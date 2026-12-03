#pragma once 

#include "base_tool.hpp"
#include "agent.hpp"

class TransferToAgentTool : public BaseTool {
public: 
    explicit TransferToAgentTool(Agent &agent);

    ToolResult execute(ExecutionContext &context, const Json &arguments) override;

private:
    Agent &agent;
};
