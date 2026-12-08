#include "ollama_client.hpp"

OllamaClient::OllamaClient(std::string model) : LLMClient(model) {}

// TODO
LlmResponse OllamaClient::generate(std::string &temp) {
    LlmResponse response{
        temp,""
    };

    return response;
}

// TODO
std::string build_request(std::string &request) {
    return request;
}


// TODO
LlmResponse parse_response(std::string &response) {
    LlmResponse result{
        response,""
    };

    return result;
}
