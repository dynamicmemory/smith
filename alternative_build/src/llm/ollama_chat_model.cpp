#include "ollama_chat_model.hpp"

#include <utility>
#include <curl/curl.h>

#include <iostream>
int DEBUG = 0;

OllamaChatModel::OllamaChatModel(std::string model) : model(std::move(model)) {}

static size_t write_callback(char *data, size_t size, size_t nmemb, void *user_data) {
    size_t bytes = size * nmemb;
    auto *response = static_cast<std::string*>(user_data);
    response->append(data, bytes);

    return bytes;
}

ChatResponse OllamaChatModel::generate(const ChatRequest &request) {
    try {
        Json body = build_request(request);

        std::string request_body = body.dump();
        std::string response_body;

        using CurlHandle = std::unique_ptr<CURL, decltype(&curl_easy_cleanup)>;
        CurlHandle curl(curl_easy_init(), curl_easy_cleanup);

        if (!curl) 
            throw std::runtime_error("Failed to initialise CURL");

        // Send/recv the HTTP request
        curl_slist *headers = nullptr;
        headers = curl_slist_append(headers, "Content-Type: application/json");

        using HeaderHandle = std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)>;
        HeaderHandle header_guard(headers, curl_slist_free_all);

        auto set_option = [&](CURLoption option, auto value) {
            CURLcode code = curl_easy_setopt(curl.get(), option, value);

            if (code != CURLE_OK)
                throw std::runtime_error(curl_easy_strerror(code));
        };

        set_option(CURLOPT_URL, "http://localhost:11434/api/chat");
        set_option(CURLOPT_HTTPHEADER, headers);
        set_option(CURLOPT_POSTFIELDS, request_body.c_str());
        set_option(CURLOPT_WRITEFUNCTION, write_callback);
        set_option(CURLOPT_WRITEDATA, &response_body);
        set_option(CURLOPT_TIMEOUT, 1800L);

        CURLcode result = curl_easy_perform(curl.get());

        if (result != CURLE_OK)
            throw std::runtime_error(curl_easy_strerror(result));

        long status_code = 0;

        result = curl_easy_getinfo(
            curl.get(), CURLINFO_RESPONSE_CODE, &status_code
        );

        if (result != CURLE_OK)
            throw std::runtime_error(curl_easy_strerror(result));

        if (status_code < 200 || status_code >= 300)
            throw std::runtime_error(
                "Ollama returned HTTP " + std::to_string(status_code) +
                ": " + response_body
            );

        return parse_response(Json::parse(response_body));

    }
    catch (const std::exception &e) {
        return ChatResponse {
            .contents = {},
            .error = e.what(),
            // .usage_metadata = Json::object()
        };
    }
}

/* Builds the out going message to the model*/
Json OllamaChatModel::build_request(const ChatRequest &request) {
    Json body;
    
    // Configuration settings
    body["model"] = model;
    body["stream"] = false;
    body["think"] = false;
    body["messages"] = Json::array();

    // Build the different types of message, i.e toolcalls, etc into the request

    // Add the conversation history to the request 
    for (auto const &message : request.messages)
        body["messages"].push_back({
                {"role", message.role},
                {"content", message.content}
        });

    if (DEBUG) 
        std::cout << "[build_request]\n" << body.dump(4) << '\n';

    return body;
}

/* Parses the returning response from the model*/
ChatResponse OllamaChatModel::parse_response(const Json &response) {
    ChatResponse result;
    const auto &message = response.at("message");

    if (DEBUG) 
        std::cout << "[parse_response]\n" << response.dump(4) << '\n';

    // Parse messages from the model
    if (message.contains("content") && !message["content"].get<std::string>().empty()) 
        result.contents.push_back(ChatMessage{
                "assistant", 
                message["content"].get<std::string>()
        });

    // Parse tool calls from the model
    // Store meta data from the response 

    return result;
}
