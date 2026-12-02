#include "loop_workflow.hpp"

#include <stdexcept>
#include <utility>
#include <iostream>

LoopWorkflow::LoopWorkflow(
        std::vector<AgentRunner*> agents,
        StopCondition stop_condition,
        int max_iterations,
        std::string name
        ) :
        agents(std::move(agents)),
        stop_condition(std::move(stop_condition)),
        max_iterations(max_iterations),
        name(std::move(name)) {

    if (this->agents.empty())
        throw std::invalid_argument("LoopWorkflow requires at least one agent");

    if (this->max_iterations <= 0)
        throw std::invalid_argument("LoopWorkflow requires max_iterations greater than zero");

    for (AgentRunner *agent : this->agents) {
        if (agent == nullptr)
            throw std::invalid_argument("LoopWorkflow received a null agent");
    }
}

const std::string &LoopWorkflow::get_name() const { return name; }

AgentResult LoopWorkflow::run(
        const std::string &user_input,
        const std::optional<std::string> &session_id,
        ExecutionContext *context,
        const std::vector<ToolConfirmation> &tool_confirmations) {

    AgentResult result;
    ExecutionContext current_context;

    bool first_agent = true;

    for (int iteration=1; iteration<=max_iterations; ++iteration) {
        // Run every agent sequentially 
        for (AgentRunner *agent : agents) {
            ExecutionContext *active_context = first_agent ? context : &current_context;

            if (active_context != nullptr) {
                active_context->current_step = 0;
                active_context->final_result.reset();
            }

            std::cout << "\n[LOOP] Iteration " << iteration
                << " | Running: " << agent->get_name() << '\n';

            if (first_agent) {
                result = agent->run(user_input, session_id, active_context, tool_confirmations);
                first_agent = false;
            }
            else {
                result = agent->run("", std::nullopt, active_context, std::vector<ToolConfirmation>{});
            }

            std::cout << "[LOOP] " << agent->get_name()
                << " | Output: "
                << (result.output.has_value() ? "present" : "EMPTY")
                << '\n';

            current_context = result.context;

            if (result.status != AgentStatus::complete)
                return result;

        }
        //Eval the result after every complete iteration 
        if (stop_condition && stop_condition(result, iteration))
            break;
    }
    return result;
}
