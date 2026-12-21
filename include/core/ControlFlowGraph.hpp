//
// Created by CanhDo on 2026/11/14.
//

#ifndef CONTROLFLOWGRAPH_HPP
#define CONTROLFLOWGRAPH_HPP

#include <cstdint>
#include <vector>

class AssignStmNode;
class ExpNode;
class MeasAssignStmNode;
class MeasExpNode;
class StmNode;
class StmSeq;
class UnitaryStmNode;

// Control flow for one parsed program, compiled once into `locations`.
// Each location is identified by its index in that vector; this index is the program counter in a search state.
// Successors are indices into the same vector. There is one location per statement occurrence in program order.
// If a statement node is shared across positions (see `StmNode::isShared()`), each position still gets its own location.
// The statements of an atomic body have locations too, right after the ATOMIC one; the last of them continues at the
// ATOMIC location, which marks the end of the body.
class ControlFlowGraph {
public:
    enum class Kind : std::uint8_t {
        SKIP,// skip, break and continue is a step that changes nothing
        UNITARY,
        ASSIGN,
        MEASURE,// a measurement statement, x := M[q]; or M[q]
        ATOMIC,
        BRANCH,
        CBRANCH,
        HALT,
    };

    struct Location {
        Kind kind{Kind::HALT};
        // indices into locations. BRANCH uses next[measurement outcome], CBRANCH next[1] when its condition holds
        // and next[0] otherwise, the others next[0] (for ATOMIC, the location after the whole block; for break,
        // the location after the innermost loop; for continue, that loop itself)
        int next[2]{0, 0};
        StmNode *stm{nullptr};                  // source statement (for printing); null for HALT
        UnitaryStmNode *gate{nullptr};          // UNITARY
        AssignStmNode *assign{nullptr};         // ASSIGN
        MeasAssignStmNode *measAssign{nullptr}; // MEASURE, with a null target for M[q];
        MeasExpNode *meas{nullptr};             // BRANCH, for a conditional and a loop alike
        ExpNode *cond{nullptr};                 // CBRANCH: the classical condition, for a conditional and a loop alike
    };

    void build(const StmSeq *seq);

    int entry() const;

    int halt() const;

    const Location &at(int loc) const;

    int size() const;

    // for debugging
    void dump() const;

private:
    void numberLocations(const StmSeq *seq, std::vector<int> &endOf);

    int setNext(const StmSeq *seq, int first, int after, int breakTo, int continueTo, const std::vector<int> &endOf);

    std::vector<Location> locations;
};

#endif//CONTROLFLOWGRAPH_HPP
