//
// Created by CanhDo on 2026/12/04.
//

#ifndef SUBSPACEALGEBRA_HPP
#define SUBSPACEALGEBRA_HPP

#include "ast/KetExpNode.hpp"
#include "ast/MathConstExpNode.hpp"
#include "ast/NumExpNode.hpp"
#include "ast/OpExpNode.hpp"
#include "ast/ProductKetExpNode.hpp"
#include "ast/QubitExpNode.hpp"
#include "ast/SpanExpNode.hpp"
#include "dd/exact/Dw.hpp"
#include <cmath>
#include <complex>
#include <cstddef>
#include <sstream>
#include <stdexcept>
#include <vector>

// Dense linear algebra on the local space of a span[...] property, shared by
// both backends through ScalarTraits: std::complex<double> for MQT Core and the
// exact field element Dw (Q[omega]) for exact-dd. Local vectors have 2^k
// entries for the k listed qubits; the first listed qubit is the most
// significant bit of the index, so |01> is index 1.
namespace subspace {

    template<class T>
    struct ScalarTraits;

    template<>
    struct ScalarTraits<std::complex<double>> {
        using T = std::complex<double>;

        static T fromRational(long num, long den) { return {static_cast<double>(num) / static_cast<double>(den), 0.0}; }

        static T fromDecimal(double value) { return {value, 0.0}; }

        static T constant(MathConstType type) {
            switch (type) {
                case MathConstType::IMAG_UNIT:
                    return {0.0, 1.0};
                case MathConstType::OMEGA:
                    return {M_SQRT1_2, M_SQRT1_2};
                case MathConstType::SQRT2:
                    return {M_SQRT2, 0.0};
            }
            throw std::runtime_error("Unknown constant");
        }

        static T conj(const T &x) { return std::conj(x); }

        static bool isZero(const T &x) { return x == T{0.0, 0.0}; }

        static T divide(const T &a, const T &b) { return a / b; }

        // residual of Gram-Schmidt, relative to the vector it came from
        static bool negligible(const T &residualNorm2, const T &originalNorm2) {
            return residualNorm2.real() <= 1e-20 * originalNorm2.real();
        }
    };

    template<>
    struct ScalarTraits<dd::exact::Dw> {
        using T = dd::exact::Dw;

        static T fromRational(long num, long den) { return T{num} * T{den}.inverse(); }

        static T fromDecimal(double value) {
            std::ostringstream os;
            os << "Error: the exact backend cannot represent the decimal coefficient " << value
               << " exactly; write it as a fraction such as 1/2";
            throw std::runtime_error(os.str());
        }

        static T constant(MathConstType type) {
            switch (type) {
                case MathConstType::IMAG_UNIT:
                    return T::omega() * T::omega();
                case MathConstType::OMEGA:
                    return T::omega();
                case MathConstType::SQRT2:
                    return T::sqrt2();
            }
            throw std::runtime_error("Unknown constant");
        }

        static T conj(const T &x) { return x.conjugate(); }

        static bool isZero(const T &x) { return x.isZero(); }

        static T divide(const T &a, const T &b) { return a * b.inverse(); }

        static bool negligible(const T &residualNorm2, const T & /*originalNorm2*/) { return residualNorm2.isZero(); }
    };

    template<class T>
    T evalScalar(ExpNode *e) {
        using Tr = ScalarTraits<T>;
        if (auto *num = dynamic_cast<NumExpNode *>(e)) {
            if (num->getType() == NumType::REAL) {
                return Tr::fromDecimal(num->getFloatVal());
            }
            return Tr::fromRational(num->getNumerator(), num->getDenominator());
        }
        if (auto *c = dynamic_cast<MathConstExpNode *>(e)) {
            return Tr::constant(c->getType());
        }
        if (auto *op = dynamic_cast<OpExpNode *>(e)) {
            const T right = evalScalar<T>(op->getRight());
            switch (op->getType()) {
                case OpExpType::MINUS:
                    return T{} - right;
                case OpExpType::ADD:
                    return evalScalar<T>(op->getLeft()) + right;
                case OpExpType::SUB:
                    return evalScalar<T>(op->getLeft()) - right;
                case OpExpType::MUL:
                    return evalScalar<T>(op->getLeft()) * right;
                case OpExpType::DIV:
                    if (Tr::isZero(right)) {
                        throw std::runtime_error("Error: division by zero in a ket coefficient");
                    }
                    return Tr::divide(evalScalar<T>(op->getLeft()), right);
                default:
                    break;
            }
        }
        throw std::runtime_error("Error: unsupported ket coefficient");
    }

    // a ⊗ b with a on the more significant qubits
    template<class T>
    std::vector<T> kron(const std::vector<T> &a, const std::vector<T> &b) {
        std::vector<T> r;
        r.reserve(a.size() * b.size());
        for (const auto &x: a) {
            for (const auto &y: b) {
                r.push_back(x * y);
            }
        }
        return r;
    }

    template<class T>
    std::vector<T> evalKet(ExpNode *e) {
        using Tr = ScalarTraits<T>;
        const T one = Tr::fromRational(1, 1);
        const T zero{};
        const T s = Tr::divide(one, Tr::constant(MathConstType::SQRT2));// 1/sqrt(2)
        if (auto *product = dynamic_cast<ProductKetExpNode *>(e)) {
            std::vector<T> r{one};
            for (char c: product->getBits()) {
                switch (c) {
                    case '0':
                        r = kron<T>(r, {one, zero});
                        break;
                    case '1':
                        r = kron<T>(r, {zero, one});
                        break;
                    case '+':
                        r = kron<T>(r, {s, s});
                        break;
                    default:// '-'
                        r = kron<T>(r, {s, zero - s});
                        break;
                }
            }
            return r;
        }
        if (auto *bell = dynamic_cast<KetExpNode *>(e)) {
            switch (bell->getType()) {
                case KetType::KET_PHI_PLUS:
                    return {s, zero, zero, s};
                case KetType::KET_PHI_MINUS:
                    return {s, zero, zero, zero - s};
                case KetType::KET_PSI_PLUS:
                    return {zero, s, s, zero};
                case KetType::KET_PSI_MINUS:
                    return {zero, s, zero - s, zero};
                default:
                    break;
            }
        }
        if (auto *scaled = dynamic_cast<QubitExpNode *>(e)) {
            const T c = evalScalar<T>(scaled->getExp());
            auto r = evalKet<T>(scaled->getKet());
            for (auto &x: r) {
                x = c * x;
            }
            return r;
        }
        if (auto *op = dynamic_cast<OpExpNode *>(e)) {
            auto r = evalKet<T>(op->getRight());
            if (op->getType() == OpExpType::MINUS) {
                for (auto &x: r) {
                    x = zero - x;
                }
                return r;
            }
            auto l = evalKet<T>(op->getLeft());
            for (std::size_t i = 0; i < l.size(); i++) {
                l[i] = op->getType() == OpExpType::ADD ? l[i] + r[i] : l[i] - r[i];
            }
            return l;
        }
        throw std::runtime_error("Error: unsupported ket in a span");
    }

    template<class T>
    T inner(const std::vector<T> &u, const std::vector<T> &v) {
        T r{};
        for (std::size_t i = 0; i < u.size(); i++) {
            r = r + ScalarTraits<T>::conj(u[i]) * v[i];
        }
        return r;
    }

    // Unnormalized (modified) Gram-Schmidt: an orthogonal basis of span(vs),
    // dropping vectors that depend on earlier ones. Only field operations, so
    // it is exact over Q[omega].
    template<class T>
    std::vector<std::vector<T>> orthogonalBasis(const std::vector<std::vector<T>> &vs) {
        using Tr = ScalarTraits<T>;
        std::vector<std::vector<T>> basis;
        std::vector<T> norms;// <b|b> of each basis vector
        for (const auto &v: vs) {
            auto b = v;
            for (std::size_t j = 0; j < basis.size(); j++) {
                const T c = Tr::divide(inner(basis[j], b), norms[j]);
                for (std::size_t i = 0; i < b.size(); i++) {
                    b[i] = b[i] - c * basis[j][i];
                }
            }
            const T norm = inner(b, b);
            if (Tr::isZero(norm) || Tr::negligible(norm, inner(v, v))) {
                continue;
            }
            basis.push_back(std::move(b));
            norms.push_back(norm);
        }
        return basis;
    }

    // P = sum_b |b><b| / <b|b>, row-major d x d
    template<class T>
    std::vector<T> projectorMatrix(const std::vector<std::vector<T>> &basis, std::size_t d) {
        using Tr = ScalarTraits<T>;
        std::vector<T> p(d * d);
        for (const auto &b: basis) {
            const T norm = inner(b, b);
            for (std::size_t r = 0; r < d; r++) {
                if (Tr::isZero(b[r])) {
                    continue;
                }
                const T br = Tr::divide(b[r], norm);
                for (std::size_t c = 0; c < d; c++) {
                    p[r * d + c] = p[r * d + c] + br * Tr::conj(b[c]);
                }
            }
        }
        return p;
    }

    // local projector of span[...]{...} on its listed qubits
    template<class T>
    std::vector<T> spanProjector(SpanExpNode *span) {
        const std::size_t d = std::size_t{1} << span->getVars().size();
        std::vector<std::vector<T>> vs;
        for (auto *ket: span->getKets()) {
            vs.push_back(evalKet<T>(ket));
        }
        return projectorMatrix(orthogonalBasis(vs), d);
    }

    // Lifts a dense local operator on the listed DD qubits to a DD on all
    // qubits (identity elsewhere) as sum_{a,b} |a><b|_{q_j} (x) block_{ab},
    // recursing one listed qubit at a time and skipping zero blocks. Ops
    // supplies the backend: zero(), isZero(op), scaledIdentity(T),
    // matrixUnit(qubit, a, b), multiply(op, op), add(op, op).
    template<class T, class Ops>
    auto liftLocalOperator(const std::vector<std::size_t> &qubits, const std::vector<T> &mat, Ops &ops) {
        const std::size_t d = std::size_t{1} << qubits.size();
        auto build = [&](auto &self, std::size_t j, std::size_t row, std::size_t col) -> decltype(ops.zero()) {
            if (j == qubits.size()) {
                const T &entry = mat[row * d + col];
                return ScalarTraits<T>::isZero(entry) ? ops.zero() : ops.scaledIdentity(entry);
            }
            auto result = ops.zero();
            for (int a = 0; a < 2; a++) {
                for (int b = 0; b < 2; b++) {
                    auto block = self(self, j + 1, row * 2 + a, col * 2 + b);
                    if (ops.isZero(block)) {
                        continue;
                    }
                    result = ops.add(result, ops.multiply(ops.matrixUnit(qubits[j], a, b), block));
                }
            }
            return result;
        };
        return build(build, 0, 0, 0);
    }
}// namespace subspace

#endif//SUBSPACEALGEBRA_HPP
