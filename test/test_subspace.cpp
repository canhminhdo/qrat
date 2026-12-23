//
// Created by CanhDo on 2026/12/08.
//

#include "dd/SubspaceAlgebra.hpp"
#include "gtest/gtest.h"
#include <cmath>
#include <complex>
#include <random>
#include <vector>

namespace {
    using C = std::complex<double>;
    using dd::exact::Dw;

    template<class T>
    using Vecs = std::vector<std::vector<T>>;

    // projector onto span(vs); every vector here is at unit scale, as
    // pivotedBasis' absolute tolerance needs
    template<class T>
    std::vector<T> spanProj(const Vecs<T> &vs, std::size_t d) {
        return subspace::projectorMatrix(subspace::pivotedBasis(vs), d);
    }

    // A ∩ B by brute-force De Morgan, (A^⊥ + B^⊥)^⊥, on full complements
    template<class T>
    std::vector<T> deMorganMeet(const std::vector<T> &pa, const std::vector<T> &pb, std::size_t d) {
        auto all = subspace::columnsOf(subspace::identityMinus(pa, d), d);
        auto colsB = subspace::columnsOf(subspace::identityMinus(pb, d), d);
        all.insert(all.end(), colsB.begin(), colsB.end());
        return subspace::identityMinus(spanProj(all, d), d);
    }

    template<class T>
    Vecs<T> concat(Vecs<T> a, const Vecs<T> &b) {
        a.insert(a.end(), b.begin(), b.end());
        return a;
    }

    Vecs<C> randomComplex(std::mt19937 &rng, std::size_t n, std::size_t d) {
        std::uniform_real_distribution<double> u(-1.0, 1.0);
        Vecs<C> vs(n, std::vector<C>(d));
        for (auto &v: vs) {
            for (auto &x: v) {
                x = {u(rng), u(rng)};
            }
        }
        return vs;
    }

    // small Gaussian integers of Z[omega]
    Vecs<Dw> randomExact(std::mt19937 &rng, std::size_t n, std::size_t d) {
        std::uniform_int_distribution<long> u(-2, 2);
        const Dw w = Dw::omega();
        Vecs<Dw> vs(n, std::vector<Dw>(d));
        for (auto &v: vs) {
            for (auto &x: v) {
                x = Dw{u(rng)} + Dw{u(rng)} * w + Dw{u(rng)} * w * w;
            }
        }
        return vs;
    }

    void expectNear(const std::vector<C> &a, const std::vector<C> &b) {
        ASSERT_EQ(a.size(), b.size());
        for (std::size_t i = 0; i < a.size(); i++) {
            EXPECT_NEAR(std::abs(a[i] - b[i]), 0.0, 1e-9) << "entry " << i;
        }
    }

    void expectNear(const std::vector<Dw> &a, const std::vector<Dw> &b) {
        ASSERT_EQ(a.size(), b.size());
        for (std::size_t i = 0; i < a.size(); i++) {
            EXPECT_TRUE(a[i] == b[i]) << "entry " << i;
        }
    }

    // A = span(shared ∪ x), B = span(shared ∪ y) on d = 8, with x, y of the
    // given sizes: covers RANGE ∧ RANGE (3 and 3), KERNEL ∧ KERNEL (5 and 5)
    // and RANGE ∧ KERNEL (3 and 5); meet and join are checked against
    // brute-force De Morgan and the span of the union.
    template<class T, class Gen>
    void checkAgainstBruteForce(Gen random) {
        const std::size_t d = 8;
        std::mt19937 rng(7);
        for (auto [nx, ny]: {std::pair{2, 2}, std::pair{4, 4}, std::pair{2, 4}, std::pair{4, 2}}) {
            for (int trial = 0; trial < 5; trial++) {
                const auto shared = random(rng, 1, d);
                const auto as = concat(shared, random(rng, nx, d));
                const auto bs = concat(shared, random(rng, ny, d));
                const auto pa = spanProj(as, d);
                const auto pb = spanProj(bs, d);
                expectNear(subspace::meetOrJoinLocal(pa, pb, d, true), deMorganMeet(pa, pb, d));
                expectNear(subspace::meetOrJoinLocal(pa, pb, d, false), spanProj(concat(as, bs), d));
            }
        }
    }
}// namespace

TEST(SubspaceTest, localBasisKeepsHighAndLowPositionsDistinct) {
    const auto basis = subspace::localBasisBits(130, {129, 1, 64});
    ASSERT_EQ(basis.size(), 8);
    for (std::size_t i = 0; i < basis.size(); ++i) {
        std::vector<bool> expected(130, false);
        expected[129] = (i & 4) != 0;
        expected[1] = (i & 2) != 0;
        expected[64] = (i & 1) != 0;
        EXPECT_EQ(basis[i], expected);
    }
}

TEST(SubspaceTest, sineMethodMatchesBruteForce) {
    checkAgainstBruteForce<C>(randomComplex);
}

TEST(SubspaceTest, zassenhausMatchesBruteForce) {
    checkAgainstBruteForce<Dw>(randomExact);
}

TEST(SubspaceTest, exactLinesMeetInZeroAndJoinToEverything) {
    const Dw s = Dw::sqrt2().inverse();
    const auto p0 = spanProj<Dw>({{Dw::one(), Dw::zero()}}, 2);
    const auto pPlus = spanProj<Dw>({{s, s}}, 2);
    expectNear(subspace::meetOrJoinLocal(p0, pPlus, 2, true), std::vector<Dw>(4));
    expectNear(subspace::meetOrJoinLocal(p0, pPlus, 2, false), {Dw::one(), Dw::zero(), Dw::zero(), Dw::one()});
}

TEST(SubspaceTest, sineMethodSeparatesNearbyLines) {
    // the cosine of a 1e-9 angle rounds to 1, its sine does not
    const double theta = 1e-9;
    const auto pa = spanProj<C>({{1.0, 0.0}}, 2);
    const auto pb = spanProj<C>({{std::cos(theta), std::sin(theta)}}, 2);
    expectNear(subspace::meetOrJoinLocal(pa, pb, 2, true), std::vector<C>(4));
    expectNear(subspace::meetOrJoinLocal(pa, pb, 2, false), {1.0, 0.0, 0.0, 1.0});
    // the same line meets itself in itself
    expectNear(subspace::meetOrJoinLocal(pa, pa, 2, true), pa);
}

TEST(SubspaceTest, nearlyDependentSpanningSetSpansOnce) {
    // the second vector lies 1e-9 from the first and (0, 1) completes C^2, so
    // the span is everything; rounding must not add a spurious third vector
    const C w{M_SQRT1_2, M_SQRT1_2};
    expectNear(spanProj<C>({{1.0, w}, {1.0, w + 1e-9}, {0.0, 1.0}}, 2), {1.0, 0.0, 0.0, 1.0});
}

TEST(SubspaceTest, rotatedNearbyLinesJoinToEverything) {
    // unlike |0> and (cos, sin) above, the residual of a line 1e-9 from |+>
    // cancels inexactly, so the join needs a second Gram-Schmidt pass to be I
    const double s = M_SQRT1_2;
    const double delta = 1e-9;
    const auto pa = spanProj<C>({{s, s}}, 2);
    const auto pb = spanProj<C>({{s * (1 + delta), s * (1 - delta)}}, 2);
    expectNear(subspace::meetOrJoinLocal(pa, pb, 2, false), {1.0, 0.0, 0.0, 1.0});
    expectNear(subspace::meetOrJoinLocal(pa, pb, 2, true), std::vector<C>(4));
}
