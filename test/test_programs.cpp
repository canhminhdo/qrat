//
// Created by CanhDo on 2024/09/06.
//

#include <gtest/gtest.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <string>

TEST(ProgTest, teleportProg) {
    // Define a buffer to store the current working directory
    char buffer[1024];

    // Get the current working directory
    if (getcwd(buffer, sizeof(buffer)) != nullptr) {
        std::cout << "Current working directory: " << buffer << std::endl;
    } else {
        std::cerr << "Error getting current working directory" << std::endl;
    }
    int res = std::system("bash testScript.sh teleport");
    EXPECT_EQ(res, 0);
}

TEST(ProgTest, loopProg) {
    int res = std::system("bash testScript.sh loop");
    EXPECT_EQ(res, 0);
}

TEST(ProgTest, rusProg) {
    int res = std::system("bash testScript.sh rus");
    EXPECT_EQ(res, 0);
}

TEST(ProgTest, groverProg) {
    int res = std::system("bash testScript.sh grover");
    EXPECT_EQ(res, 0);
}

// exact backend

TEST(ProgTest, teleportExactProg) {
    int res = std::system("bash testScript.sh exact/teleport");
    EXPECT_EQ(res, 0);
}

TEST(ProgTest, loopExactProg) {
    int res = std::system("bash testScript.sh exact/loop");
    EXPECT_EQ(res, 0);
}

TEST(ProgTest, rusExactProg) {
    int res = std::system("bash testScript.sh exact/rus");
    EXPECT_EQ(res, 0);
}

TEST(ProgTest, groverExactProg) {
    int res = std::system("bash testScript.sh exact/grover");
    EXPECT_EQ(res, 0);
}

TEST(ProgTest, seqmeasExactProg) {
    int res = std::system("bash testScript.sh exact/seqmeas");
    EXPECT_EQ(res, 0);
}

TEST(ProgTest, unsupportedExactProg) {
    int res = std::system("bash testScript.sh exact/unsupported");
    EXPECT_EQ(res, 0);
}

// mix

TEST(ProgTest, mixedBackendProg) {
    int res = std::system("bash testScript.sh mix/mixed-backend");
    EXPECT_EQ(res, 0);
}

TEST(ProgTest, positiveReturnProg) {
    EXPECT_EQ(std::system("bash testScript.sh mix/positive-return"), 0);
}

TEST(ProgTest, nestedIfProg) {
    int res = std::system("bash testScript.sh mix/nested-if");
    EXPECT_EQ(res, 0);
}

TEST(ProgTest, ifInLoopProg) {
    int res = std::system("bash testScript.sh mix/if-in-loop");
    EXPECT_EQ(res, 0);
}

TEST(ProgTest, redefineProg) {
    int res = std::system("bash testScript.sh mix/redefine-prog");
    EXPECT_EQ(res, 0);
}

TEST(ProgTest, emptyProg) {
    int res = std::system("bash testScript.sh mix/empty-prog");
    EXPECT_EQ(res, 0);
}

TEST(ProgTest, cfgDemoProg) {
    int res = std::system("bash testScript.sh mix/cfg-demo");
    EXPECT_EQ(res, 0);
}

TEST(ProgTest, repeatedGateProg) {
    int res = std::system("bash testScript.sh mix/repeated-gate");
    EXPECT_EQ(res, 0);
}

TEST(ProgTest, gateCoverageProg) {
    EXPECT_EQ(std::system("bash testScript.sh mix/gate-coverage"), 0);
}

TEST(ProgTest, gateResolutionProg) {
    EXPECT_EQ(std::system("bash testScript.sh mix/gate-resolution"), 0);
}

TEST(ProgTest, basisOrderProg) {
    int res = std::system("bash testScript.sh mix/basis-order");
    EXPECT_EQ(res, 0);
}

TEST(ProgTest, qubitOrderProg) {
    EXPECT_EQ(std::system("bash testScript.sh mix/qubit-order"), 0);
}

TEST(ProgTest, quantumLogicProg) {
    int res = std::system("bash testScript.sh mix/quantum-logic");
    EXPECT_EQ(res, 0);
}

TEST(ProgTest, spanProg) {
    EXPECT_EQ(std::system("bash testScript.sh mix/span"), 0);
}

TEST(ProgTest, noncommutingProg) {
    EXPECT_EQ(std::system("bash testScript.sh mix/noncommuting"), 0);
}

TEST(ProgTest, nearDependentProg) {
    EXPECT_EQ(std::system("bash testScript.sh mix/near-dependent"), 0);
}

TEST(ProgTest, initKetProg) {
    EXPECT_EQ(std::system("bash testScript.sh mix/init-ket"), 0);
}

TEST(ProgTest, signedNumbersProg) {
    EXPECT_EQ(std::system("bash testScript.sh mix/signed-numbers"), 0);
}

TEST(ProgTest, gateParamsProg) {
    EXPECT_EQ(std::system("bash testScript.sh mix/gate-params"), 0);
}

TEST(ProgTest, phaseGateProg) {
    EXPECT_EQ(std::system("bash testScript.sh mix/phase-gate"), 0);
}

TEST(ProgTest, commandErrorsProg) {
    EXPECT_EQ(std::system("bash testScript.sh mix/command-errors"), 0);
}

TEST(ProgTest, ifThenProg) {
    EXPECT_EQ(std::system("bash testScript.sh mix/if-then"), 0);
}

TEST(ProgTest, breakContinueProg) {
    EXPECT_EQ(std::system("bash testScript.sh mix/break-continue"), 0);
}

TEST(ProgTest, controlErrorsProg) {
    EXPECT_EQ(std::system("bash testScript.sh mix/control-errors"), 0);
}

TEST(ProgTest, measureStmProg) {
    // M[q]; measures and keeps no outcome: the same states as an if with empty branches, under both backends
    EXPECT_EQ(std::system("bash testScript.sh mix/measure-stm"), 0);
}

TEST(ProgTest, emptyBranchProg) {
    // empty then and else branches, in a loop body and inside atomic, under both backends
    EXPECT_EQ(std::system("bash testScript.sh mix/empty-branch"), 0);
}

TEST(ProgTest, classicalDeclareInitProg) {
    EXPECT_EQ(std::system("bash testScript.sh classical/declare-init"), 0);
}

TEST(ProgTest, classicalSameAsQuantumProg) {
    EXPECT_EQ(std::system("bash testScript.sh classical/same-as-quantum"), 0);
}

TEST(ProgTest, classicalInitErrorsProg) {
    EXPECT_EQ(std::system("bash testScript.sh classical/init-errors"), 0);
}

TEST(ProgTest, classicalArithProg) {
    EXPECT_EQ(std::system("bash testScript.sh classical/arith"), 0);
}

TEST(ProgTest, classicalMeasureAssignProg) {
    EXPECT_EQ(std::system("bash testScript.sh classical/measure-assign"), 0);
}

TEST(ProgTest, classicalAtomicProg) {
    EXPECT_EQ(std::system("bash testScript.sh classical/atomic-classical"), 0);
}

TEST(ProgTest, classicalAtomicControlProg) {
    EXPECT_EQ(std::system("bash testScript.sh classical/atomic-control"), 0);
}

TEST(ProgTest, classicalDedupProg) {
    EXPECT_EQ(std::system("bash testScript.sh classical/dedup"), 0);
}

TEST(ProgTest, classicalRuntimeErrorsProg) {
    EXPECT_EQ(std::system("bash testScript.sh classical/runtime-errors"), 0);
}

TEST(ProgTest, classicalAssignErrorsProg) {
    EXPECT_EQ(std::system("bash testScript.sh classical/assign-errors"), 0);
}

TEST(ProgTest, classicalTeleportBitsProg) {
    EXPECT_EQ(std::system("bash testScript.sh classical/teleport-bits"), 0);
}

TEST(ProgTest, classicalRusCounterProg) {
    EXPECT_EQ(std::system("bash testScript.sh classical/rus-counter"), 0);
}

TEST(ProgTest, classicalUnboundedProg) {
    EXPECT_EQ(std::system("bash testScript.sh classical/unbounded"), 0);
}

TEST(ProgTest, classicalGuardErrorsProg) {
    EXPECT_EQ(std::system("bash testScript.sh classical/guard-errors"), 0);
}

TEST(ProgTest, classicalGroupingProg) {
    EXPECT_EQ(std::system("bash testScript.sh classical/grouping"), 0);
}

TEST(ProgTest, longPathProg) {
    // only checks that qrat finishes: the path it prints is too long for an .expected file. The stack is pinned
    // to 8 MB, since a launcher such as CTest may raise the limit enough to hide a deep recursion
    EXPECT_EQ(std::system("ulimit -s 8192 && ../src/qrat mix/long-path/long-path.qw -no-banner < /dev/null > /dev/null 2>&1"), 0);
}

TEST(ProgTest, nestedAtomicProg) {
    EXPECT_EQ(std::system("bash testScript.sh mix/nested-atomic"), 0);
}

TEST(ProgTest, showAfterProgProg) {
    EXPECT_EQ(std::system("bash testScript.sh mix/show-after-prog"), 0);
}

TEST(ProgTest, classicalAtomicLoopFlagProg) {
    // the check for loops in atomic blocks that never end, turned on from the command line
    EXPECT_EQ(std::system("bash testScript.sh classical/atomic-loop-flag -check-atomic-loop=true"), 0);
}

TEST(ProgTest, classicalAtomicLoopFlagErrorProg) {
    EXPECT_EQ(std::system("bash testScript.sh classical/atomic-loop-flag-error -check-atomic-loop=yes"), 0);
}

TEST(ProgTest, classicalPcheckProg) {
    // a stub stands in for PRISM, so this checks the command, the state spaces and the saved models
    EXPECT_EQ(std::system("bash pcheckScript.sh classical/pcheck"), 0);
}

TEST(ProgTest, pcheckRunner) {
    EXPECT_EQ(std::system("bash classical/pcheck/runner.sh"), 0);
}

TEST(ProgTest, intervalProg) {
    EXPECT_EQ(std::system("bash testScript.sh mix/interval"), 0);
}

TEST(ProgTest, exactSolverComparison) {
    EXPECT_EQ(std::system("bash exact/scc/compare.sh"), 0);
}

TEST(ProgTest, intervalLimitProg) {
    ASSERT_EQ(std::system("../src/qrat mix/interval/slow.qw -no-banner < /dev/null > mix/interval/slow.out 2>&1"), 0);
    std::ifstream output("mix/interval/slow.out");
    ASSERT_TRUE(output.is_open());
    bool warned = false;
    bool bounded = false;
    std::string line;
    while (std::getline(output, line)) {
        EXPECT_EQ(line.find("Result:"), std::string::npos);
        warned |= line.find("did not converge") != std::string::npos;
        double lower, upper;
        if (std::sscanf(line.c_str(), "Probability bounds for the explored graph: [%lf, %lf]", &lower, &upper) == 2) {
            EXPECT_GE(lower, 0);
            EXPECT_LT(lower, 0.5);
            EXPECT_GT(upper, 0.5);
            EXPECT_LE(upper, 1);
            bounded = true;
        }
    }
    EXPECT_TRUE(warned);
    EXPECT_TRUE(bounded);
}

TEST(ProgTest, rareExportProg) {
    // Run in the fixture directory so the model names below are local to this test.
    ASSERT_EQ(std::system("cd mix/rare-export && PRISM_PATH=\"$PWD/../../classical/pcheck\" "
                          "../../../src/qrat rare-export.qw -no-banner < /dev/null"), 0);
    // Compare the probability numerically so platform differences in sin() do not affect the test.
    auto checkRow = [](const std::string &file, int source, int target, double expected) {
        const std::string path = "mix/rare-export/" + file;
        std::ifstream model(path);
        ASSERT_TRUE(model.is_open()) << file;
        std::remove(path.c_str());
        const auto prefix = "[] s=" + std::to_string(source) + " -> ";
        std::string line;
        while (std::getline(model, line)) {
            auto start = line.find(prefix);
            if (start == std::string::npos) {
                continue;
            }
            start += prefix.size();
            const auto end = line.find(":(s'=" + std::to_string(target) + ")", start);
            ASSERT_NE(end, std::string::npos) << line;
            const auto split = line.find(" + ", start);
            ASSERT_NE(split, std::string::npos) << line;
            if (split < end) {
                start = split + 3;
            }
            const auto small = line.substr(start, end - start);
            EXPECT_NEAR(std::stod(small), expected, expected * 1e-13) << line;
            EXPECT_NE(line.find("(1 - " + small + ")"), std::string::npos) << line;
            return;
        }
        FAIL() << "Missing transition in " << file;
    };
    const double exitProb = std::pow(std::sin(0.0005), 2);
    checkRow("RARE.pm", 2, 3, exitProb);
    checkRow("REVERSE.pm", 2, 3, exitProb);
    checkRow("TINY.pm", 0, 2, 1e-32);
}

// run: one random execution of a program, whose final state is state 0

TEST(ProgTest, runTeleportProg) {
    EXPECT_EQ(std::system("bash testScript.sh run/teleport"), 0);
}

TEST(ProgTest, runRusProg) {
    EXPECT_EQ(std::system("bash testScript.sh run/rus"), 0);
}

TEST(ProgTest, runFrequencyProg) {
    EXPECT_EQ(std::system("bash testScript.sh run/frequency"), 0);
}

TEST(ProgTest, runAtomicProg) {
    EXPECT_EQ(std::system("bash testScript.sh run/atomic"), 0);
}

TEST(ProgTest, runErrorsProg) {
    EXPECT_EQ(std::system("bash testScript.sh run/errors"), 0);
}

TEST(ProgTest, runLoopCheckProg) {
    // a loop in an atomic block that never ends stops the run with an error once the loop check is on
    EXPECT_EQ(std::system("bash testScript.sh run/loop-check"), 0);
}

TEST(ProgTest, qarrayDeclareInitProg) {
    // qubit arrays next to scalar qubits: every init form, the qubit order in show prob|amp, both backends
    EXPECT_EQ(std::system("bash testScript.sh qarray/declare-init"), 0);
}

TEST(ProgTest, qarrayGroverProg) {
    // test/grover with its qubits in an array and while loops in atomic: the same result in the same 126 states
    EXPECT_EQ(std::system("bash testScript.sh qarray/grover"), 0);
}

TEST(ProgTest, qarrayDynamicIndexProg) {
    // indices from a loop counter, a measured value, in measurement assignments and guards, and under run
    EXPECT_EQ(std::system("bash testScript.sh qarray/dynamic-index"), 0);
}

TEST(ProgTest, qarrayErrorsProg) {
    // runtime errors of indices (out of range, a qubit used twice) and the parse errors of qubit arrays
    EXPECT_EQ(std::system("bash testScript.sh qarray/errors"), 0);
}

TEST(ProgTest, qarrayPropsProg) {
    // properties, spans and init[...] on array elements with literal indices; other indices are rejected
    EXPECT_EQ(std::system("bash testScript.sh qarray/props"), 0);
}

TEST(ProgTest, qarrayWideProg) {
    EXPECT_EQ(std::system("bash testScript.sh qarray/wide"), 0);
}
