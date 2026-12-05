#pragma once 

#include "types.hpp"
#include <string>

struct SandboxResult {
    std::string stdout_output;
    std::string stderr_output;
    std::string error;
    int exit_code = -1;
    bool success = false;
};

class Sandbox {
public:
    Sandbox();
    ~Sandbox();

    Sandbox(const Sandbox&) = delete;
    Sandbox &operator=(const Sandbox &) = delete;

    void start();
    SandboxResult execute(const std::string &code);
    SandboxResult run_command(const std::string &command);
    SandboxResult upload_file(const std::string &local_path, const std::string &sandbox_path);
    SandboxResult download_file(const std::string &sandbox_path, const std::string &local_path);
    void stop();

private:
    SandboxResult send_request(const Json &request);

    int input_fd = -1;
    int output_fd = -1;
    int process_id = -1;
};
