#include "sandbox.hpp"
#include "types.hpp"

#include <cerrno>
#include <csignal>
#include <stdexcept>
#include <string>

#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <cstdint>
#include <algorithm>

namespace {

const char *python_bootstrap = R"(
import sys
import json
import io
import contextlib
import traceback
import subprocess
import base64
from pathlib import Path

namespace = {"__name__": "__main__"}

for line in sys.stdin:
    try:
        request = json.loads(line)

        stdout = ""
        stderr = ""
        error = ""
        exit_code = 0

        if request["type"] == "python":
            output = io.StringIO()
            errors = io.StringIO()

            try:
                with contextlib.redirect_stdout(output), \
                     contextlib.redirect_stderr(errors):
                    exec(
                        compile(request["input"], "<agent>", "exec"),
                        namespace
                    )
            except BaseException:
                error = traceback.format_exc()
                exit_code = 1

            stdout = output.getvalue()
            stderr = errors.getvalue()

        elif request["type"] == "command":
            try:
                result = subprocess.run(
                    request["input"],
                    shell=True,
                    cwd="/tmp",
                    capture_output=True,
                    text=True
                )

                stdout = result.stdout
                stderr = result.stderr
                exit_code = result.returncode

            except BaseException:
                error = traceback.format_exc()
                exit_code = 1

        elif request["type"] == "upload":
            try:
                workspace = Path("/tmp").resolve()
                destination = Path(request["path"]).resolve()

                if workspace not in destination.parents:
                    raise ValueError("Upload path must be inside /tmp")

                destination.parent.mkdir(parents=True, exist_ok=True)

                content = base64.b64decode(request["content"])
                destination.write_bytes(content)

                stdout = f"Uploaded file to {destination}"

            except BaseException:
                error = traceback.format_exc()
                exit_code = 1

        elif request["type"] == "download":
            try:
                source = Path(request["path"]).resolve()
                workspace = Path("/tmp").resolve()

                if workspace not in source.parents:
                    raise ValueError("Download path must be inside /tmp")

                if not source.is_file():
                    raise ValueError("Source file does not exist")

                content = source.read_bytes()

                stdout = base64.b64encode(content).decode("ascii")

            except BaseException:
                error = traceback.format_exc()
                exit_code = 1

        else:
            error = "Unknown sandbox request type"
            exit_code = 1

        response = {
            "stdout": stdout,
            "stderr": stderr,
            "error": error,
            "exit_code": exit_code
        }

        sys.__stdout__.write(json.dumps(response) + "\n")
        sys.__stdout__.flush()

    except BaseException:
        response = {
            "stdout": "",
            "stderr": "",
            "error": traceback.format_exc(),
            "exit_code": 1
        }

        sys.__stdout__.write(json.dumps(response) + "\n")
        sys.__stdout__.flush()
)";



bool write_all(int fd, const std::string &data) {
    size_t written = 0;

    while (written < data.size()) {
        ssize_t result = write(
            fd,
            data.data() + written,
            data.size() - written
        );

        if (result < 0) {
            if (errno == EINTR)
                continue;

            return false;
        }

        written += static_cast<size_t>(result);
    }

    return true;
}

std::string read_line(int fd) {
    std::string line;
    char character;

    while (true) {
        ssize_t result = read(fd, &character, 1);

        if (result < 0) {
            if (errno == EINTR)
                continue;

            throw std::runtime_error("Failed to read from sandbox");
        }

        if (result == 0)
            throw std::runtime_error("Sandbox process closed its output");

        if (character == '\n')
            break;

        line += character;
    }

    return line;
}

std::string base64_encode(const std::string& input) {
    static constexpr char table[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789+/";

    std::string output;
    std::uint32_t buffer = 0;
    int bits = 0;

    for (unsigned char c : input) {
        buffer = (buffer << 8) | c;
        bits += 8;

        while (bits >= 6) {
            bits -= 6;
            output.push_back(table[(buffer >> bits) & 0x3F]);
        }
    }

    if (bits > 0)
        output.push_back(table[(buffer << (6 - bits)) & 0x3F]);

    while (output.size() % 4)
        output.push_back('=');

    return output;
}

std::string base64_decoder(const std::string &input) {
    static constexpr char table[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
        "abcdefghijklmnopqrstuvwxyz"
        "0123456789+/";

    if (input.size() % 4 != 0)
        throw std::runtime_error("Invalid Base64 length");

    std::string output;

    for (size_t i = 0; i < input.size(); i += 4) {
        int values[4] = {};

        for (int j = 0; j < 4; ++j) {
            char c = input[i + j];

            if (c == '=') {
                if (i + 4 != input.size() || j < 2)
                    throw std::runtime_error("Invalid Base64 padding");

                values[j] = 0;
                continue;
            }

            const char* position = std::find(
                    std::begin(table), std::end(table) - 1, c
                    );

            if (position == std::end(table) - 1)
                throw std::runtime_error("Invalid Base64 character");

            values[j] = static_cast<int>(position - table);
        }

        if (input[i + 2] == '=' && input[i + 3] != '=')
            throw std::runtime_error("Invalid Base64 padding");

        std::uint32_t block =
            (values[0] << 18) |
            (values[1] << 12) |
            (values[2] << 6) |
            values[3];

        output.push_back(static_cast<char>((block >> 16) & 0xFF));

        if (input[i + 2] != '=')
            output.push_back(static_cast<char>((block >> 8) & 0xFF));

        if (input[i + 3] != '=')
            output.push_back(static_cast<char>(block & 0xFF));
    }

    return output;
}

}

Sandbox::Sandbox() = default;

Sandbox::~Sandbox() {
    stop();
}

void Sandbox::start() {
    if (process_id != -1)
        throw std::runtime_error("Sandbox is already running");

    int input_pipe[2];
    int output_pipe[2];

    if (pipe(input_pipe) == -1)
        throw std::runtime_error("Failed to create input pipe");

    if (pipe(output_pipe) == -1) {
        close(input_pipe[0]);
        close(input_pipe[1]);
        throw std::runtime_error("Failed to create output pipe");
    }

    pid_t pid = fork();

    if (pid == -1) {
        close(input_pipe[0]);
        close(input_pipe[1]);
        close(output_pipe[0]);
        close(output_pipe[1]);

        throw std::runtime_error("Failed to fork sandbox process");
    }

    if (pid == 0) {
        setpgid(0, 0);

        close(input_pipe[1]);
        close(output_pipe[0]);

        dup2(input_pipe[0], STDIN_FILENO);
        dup2(output_pipe[1], STDOUT_FILENO);

        close(input_pipe[0]);
        close(output_pipe[1]);

        execlp(
                "bwrap",
                "bwrap",
                "--ro-bind", "/usr", "/usr",
                "--ro-bind", "/bin", "/bin",
                "--ro-bind", "/lib", "/lib",
                "--ro-bind", "/lib64", "/lib64",
                "--proc", "/proc",
                "--dev", "/dev",
                "--tmpfs", "/tmp",
                "--unshare-all",
                "--die-with-parent",
                "--chdir", "/tmp",
                "/usr/bin/python3",
                "-u",
                "-c",
                python_bootstrap,
                static_cast<char*>(nullptr)
              );

        _exit(127);
    }

    close(input_pipe[0]);
    close(output_pipe[1]);

    input_fd = input_pipe[1];
    output_fd = output_pipe[0];
    process_id = static_cast<int>(pid);
}

SandboxResult Sandbox::send_request(const Json& request) {
    SandboxResult result;

    if (process_id == -1) {
        result.error = "Sandbox is not running";
        return result;
    }

    try {
        std::string message = request.dump() + "\n";

        if (!write_all(input_fd, message)) {
            result.error = "Failed to send request to sandbox";
            return result;
        }

        Json response = Json::parse(read_line(output_fd));

        result.stdout_output = response.value("stdout", "");
        result.stderr_output = response.value("stderr", "");
        result.error = response.value("error", "");
        result.exit_code = response.value("exit_code", 1);
        result.success = result.error.empty() && result.exit_code == 0;
    }
    catch (const std::exception& e) {
        result.error = e.what();
    }

    return result;
}

SandboxResult Sandbox::execute(const std::string& code) {
    return send_request({
            {"type", "python"},
            {"input", code}
            });
}

SandboxResult Sandbox::run_command(const std::string& command) {
    return send_request({
            {"type", "command"},
            {"input", command}
            });
}

SandboxResult Sandbox::upload_file(const std::string& local_path, 
        const std::string& sandbox_path) {

    SandboxResult result;

    try {
        if (!std::filesystem::exists(local_path)) {
            result.error = "Local file does not exist";
            return result;
        }

        if (!std::filesystem::is_regular_file(local_path)) {
            result.error = "Local path is not a regular file";
            return result;
        }

        std::ifstream file(local_path, std::ios::binary);

        if (!file) {
            result.error = "Failed to open local file";
            return result;
        }

        std::string content{
            std::istreambuf_iterator<char>(file),
                std::istreambuf_iterator<char>()
        };

        return send_request(Json{
                {"type", "upload"},
                {"path", sandbox_path},
                {"content", base64_encode(content)}
                });
    }
    catch (const std::exception& e) {
        result.error = e.what();
        return result;
    }
}

SandboxResult Sandbox::download_file(const std::string &sandbox_path, 
        const std::string &local_path) {
    
    SandboxResult result;

    try {
        if (sandbox_path.empty() || local_path.empty()) {
            result.error = "Source and destination paths cannot be empty";
            return result;
        }

        // Request the file from the sandbox.
        result = send_request({
            {"type", "download"},
            {"path", sandbox_path}
        });

        if (!result.success)
            return result;

        // Decode the Base64 content returned by Python.
        std::string content = base64_decoder(result.stdout_output);

        // Create the destination directory if necessary.
        std::filesystem::path destination(local_path);

        if (!destination.parent_path().empty()) {
            std::filesystem::create_directories(
                destination.parent_path()
            );
        }

        // Write the downloaded file to the host.
        std::ofstream file(
            destination,
            std::ios::binary | std::ios::trunc
        );

        if (!file) {
            result.success = false;
            result.error = "Failed to open destination file";
            return result;
        }

        file.write(
            content.data(),
            static_cast<std::streamsize>(content.size())
        );

        if (!file) {
            result.success = false;
            result.error = "Failed to write downloaded file";
            return result;
        }

        result.stdout_output =
            "Downloaded " + sandbox_path + " to " + local_path;

        return result;
    }
    catch (const std::exception& e) {
        result.success = false;
        result.error = e.what();
        return result;
    }
}

void Sandbox::stop() {
    if (process_id == -1)
        return;

    close(input_fd);
    close(output_fd);

    input_fd = -1;
    output_fd = -1;

    kill(-process_id, SIGKILL);

    int status;
    while (waitpid(process_id, &status, 0) == -1 && errno == EINTR) {}

    process_id = -1;
}

