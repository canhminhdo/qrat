//
// Created by CanhDo on 2025/05/19.
//

#include "model/Runner.hpp"
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <iostream>
#include <memory>
#include <spawn.h>
#include <stdexcept>
#include <system_error>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

namespace {
    void checkSpawn(int error, const std::string &action) {
        if (error != 0) {
            throw std::system_error(error, std::generic_category(), action);
        }
    }

    // Keep stderr attached to the terminal. Only stdout can supply a result.
    // An anonymous file allows the checker to finish even for large outputs.
    int runProcess(std::vector<std::string> &args, FILE *output) {
        std::vector<char *> argv;
        for (auto &arg: args) {
            argv.push_back(arg.data());
        }
        argv.push_back(nullptr);

        posix_spawn_file_actions_t actions;
        checkSpawn(posix_spawn_file_actions_init(&actions), "Cannot initialize checker");
        const std::unique_ptr<posix_spawn_file_actions_t, decltype(&posix_spawn_file_actions_destroy)>
            cleanup(&actions, posix_spawn_file_actions_destroy);
        const int fd = fileno(output);
        checkSpawn(posix_spawn_file_actions_adddup2(&actions, fd, STDOUT_FILENO), "Cannot redirect checker output");
        if (fd != STDOUT_FILENO) {
            checkSpawn(posix_spawn_file_actions_addclose(&actions, fd), "Cannot close output descriptor");
        }
        checkSpawn(posix_spawn_file_actions_addopen(&actions, STDIN_FILENO, "/dev/null", O_RDONLY, 0),
                   "Cannot redirect checker input");
        pid_t pid;
        checkSpawn(posix_spawn(&pid, argv[0], &actions, nullptr, argv.data(), environ),
                   "Cannot start " + args.front());

        int status;
        while (waitpid(pid, &status, 0) == -1) {
            if (errno != EINTR) {
                throw std::system_error(errno, std::generic_category(), "Cannot wait for checker");
            }
        }
        return status;
    }

    std::string parseResult(FILE *output, const std::string &prefix, int status) {
        if (std::fseek(output, 0, SEEK_SET) != 0) {
            throw std::system_error(errno, std::generic_category(), "Cannot rewind checker output");
        }
        std::string result;
        std::string diagnostic;
        bool multiple = false;
        for (;;) {
            char *buffer = nullptr;
            std::size_t capacity = 0;
            const auto length = ::getline(&buffer, &capacity, output);
            const std::unique_ptr<char, decltype(&std::free)> lineBuffer(buffer, std::free);
            if (length < 0) {
                break;
            }
            std::string line(buffer, length);
            line.erase(0, line.find_first_not_of(" \t"));
            line.erase(line.find_last_not_of(" \t\r\n") + 1);
            if (line.compare(0, prefix.size(), prefix) == 0 && line.size() > prefix.size()) {
                multiple |= !result.empty();
                result = std::move(line);
            } else if (line.compare(0, 5, "Error") == 0 || line.compare(0, 5, "ERROR") == 0) {
                diagnostic = ": " + line;
            }
        }
        if (!std::feof(output)) {
            throw std::runtime_error("Cannot read checker output");
        }
        if (WIFSIGNALED(status)) {
            throw std::runtime_error("Checker terminated by signal " + std::to_string(WTERMSIG(status)) + diagnostic);
        }
        if (!WIFEXITED(status)) {
            throw std::runtime_error("Checker did not exit normally" + diagnostic);
        }
        if (WEXITSTATUS(status) != 0) {
            throw std::runtime_error("Checker exited with status " + std::to_string(WEXITSTATUS(status)) + diagnostic);
        }
        if (result.empty()) {
            throw std::runtime_error("Checker returned no result" + diagnostic);
        }
        if (multiple) {
            throw std::runtime_error("Checker returned multiple results. Use one property per pcheck.");
        }
        return result;
    }
}

void Runner::runChecker(std::vector<std::string> args, const std::string &resultPrefix) {
    const std::unique_ptr<FILE, decltype(&std::fclose)> output(std::tmpfile(), std::fclose);
    if (!output) {
        throw std::system_error(errno, std::generic_category(), "Cannot capture checker output");
    }
    const int status = runProcess(args, output.get());
    const auto result = parseResult(output.get(), resultPrefix, status);
    std::cout << "\n" << result << std::endl;
}

void Runner::setSaveModel(bool saveModel) {
    this->saveModel = saveModel;
}

bool Runner::getSaveModel() {
    return saveModel;
}
