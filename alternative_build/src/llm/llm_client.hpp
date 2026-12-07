#pragma once 

#include "llm_types.hpp"
#include <string>
#include <utility>

struct LLMClient {
    LLMClient(
            std::string service, 
            std::string model) 
            : 
            service(std::move(service)),
            model(std::move(model)
    ) {}

    ~LLMClient() = default;

    virtual LlmResponse generate(std::string &request) = 0;
    virtual std::string build_request(std::string &request) = 0;
    virtual LlmResponse parse_response(std::string &response) = 0;

    //TODO: Write the callback
    size_t write_callback(std::string &response) {
        std::string r = response;
        return 1;
    }

private:
    std::string service;
    std::string model;
};
