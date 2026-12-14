#include <iostream>

#include "chat_types.hpp"
#include "ollama_chat_model.hpp"

const std::string model = "qwen3.5:9b";
void run_loop(ChatModel &agent);

int main(void) {
    std::cout << "Agent Smith." << '\n';

    OllamaChatModel agent (model);
    run_loop(agent); 

    return 0;
}

void run_loop(ChatModel &agent) {
    std::vector<ChatMessage> messages;
    while (true) {
        std::cout << ">> ";
        std::string input;
        std::getline(std::cin, input);

        if (input == "quit")
            break;

        ChatMessage msg = {"user", input};
        messages.push_back(msg);
        ChatRequest req = {messages};
        ChatResponse res = agent.generate(req);

        if (!res.contents.empty())
            for (auto const &msg : res.contents)
                std::cout << "[" << msg.role << "] - " << msg.content << '\n';
        else 
            std::cout << "Agents reply was empty.\n";
    }
}
