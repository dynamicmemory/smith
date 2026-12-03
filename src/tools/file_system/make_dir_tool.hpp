#pragma once

#include "base_tool.hpp"

class MakeDirTool : public BaseTool {
public:
    MakeDirTool();
    ToolResult execute(ExecutionContext &context, const Json &arguments) override;
};
