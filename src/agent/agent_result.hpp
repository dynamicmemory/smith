#pragma once 

#include "execution_context.hpp"

#include <optional>
#include <variant>
#include <vector>
#include <string> 

using AgentOutput = std::variant<std::string, Json>;

enum class AgentStatus{ complete, pending_confirmation, error };

struct AgentResult { 
    std::optional<AgentOutput> output;
    ExecutionContext context;
    AgentStatus status = AgentStatus::complete;
    std::vector<PendingToolCall> pending_tool_calls;
};
