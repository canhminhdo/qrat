//
// Created by CanhDo on 2025/05/10.
//

#include "model/DTMC.hpp"
#include "Configuration.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <iomanip>
#include <iostream>
#include <limits>
#include <locale>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace {
// A step is deterministic or measures one qubit. Print the smaller probability
// directly, even when it comes last. Subtracting a rounded value near 1 can
// otherwise erase the only exit from a loop. Both checkers accept expressions.
bool formatProbabilities(const std::vector<std::pair<int, Prob>> &edges, std::array<std::string, 2> &values) {
    if (edges.empty() || edges.size() > 2) {
        return false;
    }
    constexpr double rowTolerance = 1e-9;
    const auto &first = edges[0].second;
    if (edges.size() == 1) {
        values[0] = "1";
        return first.exact ? first.exact->isOne() : std::abs(first.raw() - 1.0) <= rowTolerance;
    }

    const auto &second = edges[1].second;
    std::size_t small;
    std::ostringstream os;
    os.imbue(std::locale::classic());
    if (first.exact || second.exact) {
        if (!first.exact || !second.exact || !(*first.exact + *second.exact).isOne()) {
            return false;
        }
        // Keep the exact backend's 30 significant digits, even below double range.
        const auto p = first.exact->toComplexFloat().real();
        const auto q = second.exact->toComplexFloat().real();
        if (p <= 0 || q <= 0) {
            return false;
        }
        small = p <= q ? 0 : 1;
        os << std::setprecision(30) << std::min(p, q);
    } else {
        const double p = first.raw();
        const double q = second.raw();
        const double sum = p + q;
        // Normalize only small errors from floating-point gate operations.
        if (p <= 0 || q <= 0 || !std::isfinite(sum) || std::abs(sum - 1.0) > rowTolerance) {
            return false;
        }
        small = p <= q ? 0 : 1;
        os << std::setprecision(std::numeric_limits<double>::max_digits10) << std::min(p, q) / sum;
    }
    values[small] = os.str();
    values[1 - small] = values[small] == "0.5" ? "0.5" : "(1 - " + values[small] + ")";
    return true;
}

// label "name" = s=1 | s=4; for the states, or false for none
std::string labelLine(const std::string &name, const std::vector<int> &stateIds) {
    std::string label = "label \"" + name + "\" = ";
    for (std::size_t i = 0; i < stateIds.size(); i++) {
        label += (i == 0 ? "s=" : " | s=") + std::to_string(stateIds[i]);
    }
    if (stateIds.empty()) {
        label += "false";
    }
    return label + ";";
}
}// namespace

DTMC::DTMC(SyntaxProg *currentProg, StateSpaceGraph *graphSearch) {
    this->currentProg = currentProg;
    this->graphSearch = graphSearch;
    std::string fileName = std::string(Token::name(currentProg->getName())) + ".pm";
    fileWriter = new FileWriter(fileName);
}

DTMC::~DTMC() {
    delete fileWriter;
}

void DTMC::addHeader() {
    if (Configuration::backend == Configuration::SimBackend::EXACT) {
        fileWriter->writeLine("// NOTE: transition probabilities are 30-digit decimal approximations of "
                              "exact Q[w] values, which are not expressible in PRISM syntax.");
    }
    fileWriter->writeLine("dtmc");
    fileWriter->writeEmptyLine();
    fileWriter->writeLine("module " + std::string(Token::name(currentProg->getName())));
}

bool DTMC::buildModel() {
    Timer timer(true);
    addHeader();
    auto &seenStates = graphSearch->getSeenStates();
    fileWriter->writeLine("\ts : [0.." + std::to_string(seenStates.size() - 1) + "] init 0;");
    fileWriter->writeEmptyLine();
    for (const auto *state: seenStates) {
        const auto &edges = state->nextStates;
        if (edges.empty()) {
            continue;
        }
        std::array<std::string, 2> values;
        if (!formatProbabilities(edges, values)) {
            std::cerr << "Error: invalid transition probabilities at state " << state->stateNr << std::endl;
            return false;
        }
        std::string transition = "\t[] s=" + std::to_string(state->stateNr) + " -> ";
        for (std::size_t i = 0; i < edges.size(); ++i) {
            if (i != 0) {
                transition += " + ";
            }
            transition += values[i] + ":(s'=" + std::to_string(edges[i].first) + ")";
        }
        fileWriter->writeLine(transition + ";");
    }
    fileWriter->writeEmptyLine();
    addFooter();
    this->printDtmcTiming(timer);
    return true;
}

void DTMC::addFooter() {
    fileWriter->writeLine("endmodule");
    fileWriter->writeEmptyLine();
    addLabels();
    // fileWriter->writeEmptyLine();
    // addRewrads();
}

void DTMC::addLabels() {
    std::map<std::string, const std::vector<int> *> props;
    for (const auto &[propId, stateIds]: graphSearch->getProp2States()) {
        props[Token::name(propId)] = &stateIds;
    }
    for (const auto &[name, stateIds]: props) {
        fileWriter->writeLine(labelLine(name, *stateIds));
    }
    // the states a depth bound cut off: P=? [ F "t" ] is then a lower bound and P=? [ F ("t" | "cut") ] an upper one
    if (graphSearch->hasDepthBound()) {
        fileWriter->writeLine(labelLine("cut", graphSearch->getCutStates()));
    }
    const auto &ending = graphSearch->getEndingStates();
    if (!ending.empty()) {
        fileWriter->writeLine(labelLine("ending", ending));
    }
}

void DTMC::addRewrads() {
    fileWriter->writeLine("rewards");
    fileWriter->writeLine("\t[] true: 1;");
    fileWriter->writeLine("endrewards");
}

FileWriter *DTMC::getFileModel() {
    return fileWriter;
}

void DTMC::printDtmcTiming(const Timer &timer) {
    std::cout << "\n";
    if (Configuration::showTiming) {
        Int64 real;
        Int64 virt;
        Int64 prof;
        if (timer.getTimes(real, virt, prof)) {
            std::cout << "Timer for DTMC model generation in " << prof / 1000 << "ms cpu (" << real / 1000 << "ms real)";
        }
    }
    std::cout << "\n";
}

void DTMC::cleanup() {
    if (fileWriter != nullptr) {
        std::string fileName = fileWriter->getFileName();
        std::remove(fileName.c_str());
    }
}
