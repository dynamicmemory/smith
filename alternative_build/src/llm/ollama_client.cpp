#include "ollama_client.hpp"

OllamaClient::OllamaClient(std::string service, std::string model) : LLMClient(
        service, model
) {}

size_t write_callback();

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
