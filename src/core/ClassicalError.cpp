//
// Created by CanhDo on 2026/12/15.
//

#include "core/ClassicalError.hpp"
#include "utility/Tty.hpp"
#include <iostream>

ClassicalError::ClassicalError(const std::string &message) : std::runtime_error(message) {
}

void ClassicalError::setStm(StmNode *stm) {
    this->stm = stm;
}

void ClassicalError::setStateNr(int stateNr) {
    this->stateNr = stateNr;
}

void ClassicalError::report() const {
    std::cout << Tty(Tty::RED) << "Error: " << what();
    if (stateNr >= 0) {
        std::cout << " at state " << stateNr;
    }
    if (stm != nullptr) {
        std::cout << ": ";
        stm->info();
    }
    std::cout << Tty(Tty::RESET) << std::endl;
}
