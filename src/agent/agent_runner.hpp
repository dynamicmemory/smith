#pragma once 

#include "agent_result.hpp"

#include <optional>
#include <string>
#include <vector>

class AgentRunner {
public:
    virtual ~AgentRunner() = default;

    virtual AgentResult run(
            const std::string &user_input, 
            const std::optional<std::string> &session_id = std::nullopt, 
            ExecutionContext *context = nullptr,
            const std::vector<ToolConfirmation> &tool_confirmations = {}) = 0;

    virtual const std::string &get_name() const = 0;
    virtual const std::string &get_description() const = 0;
};
