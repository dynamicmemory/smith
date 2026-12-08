#pragma once 

#include <string> 

/**/
struct LlmRequest {
    std::string system_prompt;
    std::string instructions;
    //tools;
    //callbacks;
};

/**/
struct LlmResponse {
    std::string response;
    std::string error;
};
