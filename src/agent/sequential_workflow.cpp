#include "sequential_workflow.hpp"

#include <stdexcept>
#include <utility>

SequentialWorkflow::SequentialWorkflow(
    std::vector<AgentRunner*> agents,
    std::string name
    ) :
    agents(std::move(agents)),
    name(std::move(name)) {
    
    if (this->agents.empty())
        throw std::invalid_argument("SequentialWorkflow requires at least one agent");

    for (AgentRunner *agent : this->agents)
        if (agent == nullptr)
            throw std::invalid_argument("SequentialWorkflow received a null agent");
    }

const std::string &SequentialWorkflow::get_name() const { return name; }

AgentResult SequentialWorkflow::run(
    const std::string &user_input,
    const std::optional<std::string> &session_id,
    ExecutionContext *context,
    const std::vector<ToolConfirmation> &tool_confirmations) {

    AgentResult result;

    for (std::size_t i=0; i<agents.size(); ++i) {
        if (i > 0) {
            context->current_step = 0;
            context->final_result.reset();
        }

        result = agents[i]->run(
                i == 0 ? user_input : "",
                i == 0 ? session_id : std::nullopt,
                context, 
                i == 0 ? tool_confirmations : std::vector<ToolConfirmation> {}
        );

        context = &result.context;

        if (result.status != AgentStatus::complete)
            return result;
    }
    return result;
}
