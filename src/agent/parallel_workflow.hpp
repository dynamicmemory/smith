#pragma once

#include "agent_runner.hpp"

#include <string>
#include <vector>

class ParallelWorkflow : public AgentRunner {
public:
    ParallelWorkflow(
            std::vector<AgentRunner*> agents, 
            std::string name = "parallel_workflow"
    );

    AgentResult run(
            const std::string &user_input, 
            const std::optional<std::string> &session_id = std::nullopt,
            ExecutionContext *context = nullptr,
            const std::vector<ToolConfirmation> &tool_confirmations = {}) override;

    const std::string &get_name() const override;

private:
    std::vector<AgentRunner*> agents;
    std::string name;
};
