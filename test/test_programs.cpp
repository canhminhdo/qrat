//
// Created by CanhDo on 2024/09/06.
//

#include <gtest/gtest.h>
#include <cstdlib>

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

TEST(ProgTest, basisOrderProg) {
    int res = std::system("bash testScript.sh mix/basis-order");
    EXPECT_EQ(res, 0);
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

TEST(ProgTest, commandErrorsProg) {
    EXPECT_EQ(std::system("bash testScript.sh mix/command-errors"), 0);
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
