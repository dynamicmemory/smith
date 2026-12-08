#pragma once 

#include "llm_types.hpp"
#include <string>
#include <utility>

struct LLMClient {
    LLMClient(std::string model) : model(std::move(model)) {}

    ~LLMClient() = default;

    virtual LlmResponse generate(std::string &request) = 0;
    virtual std::string build_request(std::string &request) = 0;
    virtual LlmResponse parse_response(std::string &response) = 0;

    static size_t write_callback(char *data, size_t size, 
                                 size_t nmemb, void *user_data) {

    size_t bytes = size * nmemb;
    auto *response = static_cast<std::string*>(user_data);
    response->append(data, bytes);

    return bytes;
}

private:
    std::string model;
};
