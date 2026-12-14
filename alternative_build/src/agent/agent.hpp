#pragma once 

#include "types.hpp"
#include "chat_types.hpp"
#include "chat_model.hpp"

#include <vector>

class Agent {
public:
    explicit Agent(ChatModel &model) : model(model) {}

private:
    ChatModel &model;
    std::vector<ChatMessage> history;
};
