#pragma once 

#include "types.hpp"
#include "chat_types.hpp"
#include "chat_model.hpp"

struct OllamaChatModel : ChatModel {
    OllamaChatModel(std::string model);

    ChatResponse generate(const ChatRequest &request) override;

private:
    Json build_request(const ChatRequest &request);
    ChatResponse parse_response(const Json &response);

    std::string model;
};
