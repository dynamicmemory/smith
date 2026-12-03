#pragma once 

#include "types.hpp"
#include "agent_runner.hpp"
#include "llm_client.hpp"
#include "in_memory_session_manager.hpp"
#include "skill_info.hpp"

#include <string>
#include <optional>
#include <vector>
#include <unordered_map>
#include <memory>
#include <variant>
#include <functional>
#include <filesystem>

using BeforeToolCallback = std::function<std::optional<ToolResult>(
        ExecutionContext &, const ToolCall &)>;

using AfterToolCallback = std::function<std::optional<ToolResult>(
        ExecutionContext &, const ToolResult &)>;

using BeforeLlmCallback = std::function<std::optional<LlmResponse>(
        ExecutionContext &, LlmRequest &)>;

using OptimizationFunction = std::function<void(
        ExecutionContext &, 
        LlmRequest &)>;

using AfterRunCallback = std::function<void(ExecutionContext &)>;

struct Agent : public AgentRunner {
    Agent(LlmClient &model, 
          std::vector<BaseTool*> tools, 
          std::string instructions = "",
          int max_steps = 100, 
          std::string name = "agent",
          std::optional<Json> output_type = std::nullopt,
          std::vector<BeforeToolCallback> before_tool_callbacks = {},
          std::vector<AfterToolCallback> after_tool_callbacks = {},
          std::vector<BeforeLlmCallback> before_llm_callbacks = {},
          std::vector<AfterRunCallback> after_run_callbacks = {},
          std::optional<std::string> code_execution = std::nullopt,
          std::optional<std::filesystem::path> skills_path = std::nullopt,
          std::vector<Agent*> sub_agents = {},
          std::string description = "",
          bool disallow_transfer_to_peers = false,
          BaseSessionManager *session_manager = nullptr
   );

    AgentResult run(
            const std::string &user_input, 
            const std::optional<std::string> &session_id = std::nullopt,
            ExecutionContext *context = nullptr,
            const std::vector<ToolConfirmation> &tool_confirmations = {}) override;

    const std::string &get_name() const override;
    const std::string &get_description() const override;

    std::vector<Agent*> get_transfer_targets() const;
    Agent *find_agent(const std::string &name);

private:
    LlmClient &model;
    std::vector<BaseTool*> tools;
    std::unordered_map<std::string, BaseTool*> tools_by_name;
    std::string instructions;
    int max_steps;
    std::string name;
    std::optional<Json> output_type;
    std::optional<std::string> output_tool_name;
    std::unique_ptr<BaseTool> output_tool;
    std::unique_ptr<BaseTool> execute_python_tool;
    std::vector<BeforeToolCallback> before_tool_callbacks;
    std::vector<AfterToolCallback> after_tool_callbacks;
    std::vector<BeforeLlmCallback> before_llm_callbacks;
    std::vector<AfterRunCallback> after_run_callbacks;
    std::vector<SkillInfo> skills;
    std::optional<std::string> code_execution;
    std::optional<std::filesystem::path> skills_path;
    std::vector<Agent*> sub_agents;
    std::string description;
    Agent* parent = nullptr;
    bool disallow_transfer_to_peers = false;

    void setup_tools();
    void step(ExecutionContext &context);
    bool is_final_response(const Event &event);
    std::optional<AgentOutput> extract_final_result(const Event &event);
    LlmRequest prepare_llm_request(ExecutionContext &context);
    std::vector<ToolResult> process_confirmations(ExecutionContext &context);
    LlmResponse think(const LlmRequest &request);
    std::vector<ToolResult> act(ExecutionContext &context, 
                                const std::vector<ToolCall> & tool_calls);
    void validate_and_set_sub_agents();
    Agent *find_in_subtree(const std::string &name);
    std::unique_ptr<InMemorySessionManager> default_session_manager;
    BaseSessionManager *session_manager;
};
