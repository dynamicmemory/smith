#pragma once 

#include "base_tool.hpp"

struct DownloadFileTool : BaseTool {
    DownloadFileTool();

    ToolResult execute(ExecutionContext &context, const Json &arguments) override;
};
