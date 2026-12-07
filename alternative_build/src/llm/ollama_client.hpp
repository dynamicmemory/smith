#pragma once 

#include "llm_client.hpp"

struct OllamaClient : LLMClient {
    OllamaClient(std::string service, std::string model);

    LlmResponse generate(std::string &temp) override;
    std::string build_request(std::string &request) override;
    LlmResponse parse_response(std::string &response) override;

private: 
    std::string service;
    std::string model;
};
