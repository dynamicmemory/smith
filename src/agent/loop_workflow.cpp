#include "loop_workflow.hpp"

#include <stdexcept>
#include <utility>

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
        throw std::invalid_argument("LoopWorkflow received a null agant");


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

            result = agent->run(
                    first_agent ? user_input : "",
                    first_agent ? session_id : std::nullopt,
                    active_context, 
                    first_agent ? tool_confirmations : std::vector<ToolConfirmation> {} 
            );

        first_agent = false;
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
