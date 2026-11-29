#pragma once 

#include "base_tool.hpp"

struct UploadFileTool : BaseTool {
    UploadFileTool();

    ToolResult execute(ExecutionContext &context, const Json &arguments) override;

};
