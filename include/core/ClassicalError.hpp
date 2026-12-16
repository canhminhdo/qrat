//
// Created by CanhDo on 2026/12/15.
//

#ifndef CLASSICALERROR_HPP
#define CLASSICALERROR_HPP

#include "ast/StmNode.hpp"
#include <stdexcept>
#include <string>

// An error found while running a classical statement
class ClassicalError : public std::runtime_error {
public:
    explicit ClassicalError(const std::string &message);

    void setStm(StmNode *stm);

    void setStateNr(int stateNr);

    void report() const;

private:
    StmNode *stm{nullptr};
    int stateNr{-1};
};

#endif//CLASSICALERROR_HPP
