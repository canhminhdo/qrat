//
// Created by CanhDo on 2025/05/19.
//

#ifndef RUNNER_HPP
#define RUNNER_HPP

#include <string>
#include <vector>
#include "utility/Timer.hpp"

class Runner {
public:
    virtual ~Runner() = default;

    virtual void modelCheck(const std::string &modelFile, const std::string &property) = 0;

    virtual std::string getPath() = 0;

    virtual bool isAvailable() = 0;

    virtual void printTiming(const Timer &timer) = 0;

    void setSaveModel(bool saveModel);

    bool getSaveModel();

protected:
    void runChecker(std::vector<std::string> args, const std::string &resultPrefix);

private:
    bool saveModel = false;
};
#endif //RUNNER_HPP
