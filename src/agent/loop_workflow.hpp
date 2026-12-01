#pragma once

#include "agent_runner.hpp"

#include <functional>
#include <string>
#include <vector>

using StopCondition = std::function<bool(const AgentResult &, int)>;

class LoopWorkflow : public AgentRunner {
public:
    LoopWorkflow(
            std::vector<AgentRunner*> agents,
            StopCondition stop_condition = nullptr,
            int max_iterations = 10,
            std::string name = "loop_workflow"
    );

    AgentResult run(
            const std::string &user_inpur, 
            const std::optional<std::string> &session_id = std::nullopt,
            ExecutionContext *context = nullptr,
            const std::vector<ToolConfirmation> &tool_confirmations = {}) override;

    const std::string &get_name() const override;

private:
    std::vector<AgentRunner*> agents;
    StopCondition stop_condition;
    int max_iterations;
    std::string name;
};
