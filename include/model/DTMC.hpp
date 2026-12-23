//
// Created by CanhDo on 2025/05/10.
//

#ifndef DTMC_H
#define DTMC_H

#include "utility/FileWriter.hpp"
#include <core/StateSpaceGraph.hpp>
#include <memory>

class DTMC {

public:
    DTMC(SyntaxProg *currentProg, StateSpaceGraph *graphSearch, bool saveModel);

    ~DTMC();

    [[nodiscard]] bool buildModel();

    std::string modelPath() const;

private:
    void addHeader();

    void addFooter();

    void addLabels();

    void addRewrads();

    void printDtmcTiming(const Timer &timer);

    std::string directory;
    std::string fileName;
    bool saveModel;
    std::unique_ptr<FileWriter> fileWriter;
    StateSpaceGraph *graphSearch;
    SyntaxProg *currentProg;
};

#endif//DTMC_H
