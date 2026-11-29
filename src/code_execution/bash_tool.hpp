#pragma once 

#include "base_tool.hpp"

struct BashTool: BaseTool {
    BashTool();

    ToolResult execute(ExecutionContext &context, const Json &arguments) override;
};
