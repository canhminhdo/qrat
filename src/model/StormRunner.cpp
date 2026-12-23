//
// Created by CanhDo on 2025/05/19.
//

#include "model/StormRunner.hpp"
#include "Configuration.hpp"
#include <iostream>
#include "utility/Tty.hpp"
#include <unistd.h>

void StormRunner::modelCheck(const std::string &modelFile, const std::string &property) {
    Timer timer(true);
    runChecker({getPath(), "--prism", modelFile, "--prop", property}, "Result (for initial states):");
    printTiming(timer);
}

std::string StormRunner::getPath() {
    const char *stormPath = std::getenv("STORM_PATH");
    return stormPath ? std::string(stormPath) + "/storm" : "";
}

bool StormRunner::isAvailable() {
    const char *stormPath = std::getenv("STORM_PATH");
    if (stormPath == nullptr || *stormPath == '\0') {
        std::cerr << Tty(Tty::RED) << "Error: " << Tty(Tty::RESET) << "Environment variable STORM_PATH is not set." <<
                std::endl;
        return false;
    }
    // Check if the Storm model checker exists and executable
    if (access(getPath().c_str(), X_OK) == -1) {
        std::cerr << Tty(Tty::RED) << "Error: " << Tty(Tty::RESET) <<
                "Could not execute the Storm model checker in STORM_PATH." << std::endl;
        return false;
    }
    return true;
}

void StormRunner::printTiming(const Timer &timer) {
    if (Configuration::showTiming) {
        Int64 real;
        Int64 virt;
        Int64 prof;
        if (timer.getTimes(real, virt, prof)) {
            std::cout << "Time for model checking with Storm in " << prof / 1000 << "ms cpu (" << real / 1000 <<
                    "ms real)";
        }
    }
    std::cout << "\n";
}
