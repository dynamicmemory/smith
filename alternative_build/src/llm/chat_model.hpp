#pragma once

#include "chat_types.hpp"

struct ChatModel {
    virtual ~ChatModel() = default;

    virtual ChatResponse generate(const ChatRequest &request) = 0;
};
