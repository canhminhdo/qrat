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
#include <string>
#include <utility>
#include <vector>

// Dense linear algebra on the local space of a span[...] property, shared by
// both backends through ScalarTraits: std::complex<double> for MQT Core and the
// exact field element Dw (Q[omega]) for exact-dd. Local vectors have 2^k
// entries for the k listed qubits; the first listed qubit is the most
// significant bit of the index, so |01> is index 1.
namespace subspace {

    template<class T>
    struct ScalarTraits;

    // Maximum support for span[...] and noncommuting intersections and joins.
    // A dense local projector on k qubits has 4^k entries.
    constexpr std::size_t maxDenseSupport = 10;

    template<>
    struct ScalarTraits<std::complex<double>> {
        using T = std::complex<double>;

        static constexpr bool exact = false;

        // singular values (sines of principal angles) and vector norms at or
        // below this count as zero
        static constexpr double tolerance = 1e-10;

        // a squared norm that is not rounding noise
        static bool significant(const T &norm2) { return norm2.real() > tolerance * tolerance; }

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
    };

    template<>
    struct ScalarTraits<dd::exact::Dw> {
        using T = dd::exact::Dw;

        static constexpr bool exact = true;

        static bool significant(const T &norm2) { return !norm2.isZero(); }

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

    // Rank-revealing Gram-Schmidt: an orthogonal basis of span(rest) that
    // always continues with the remaining vector of largest residual (any
    // nonzero one when exact), so rounding noise is what is left over and
    // dropped. Exact results use field operations only, over Q[omega]. In
    // floating point the tolerance is absolute, so the inputs must be at unit
    // scale (projector columns, normalized vectors); the results are
    // normalized, and each is orthogonalized twice.
    template<class T>
    std::vector<std::vector<T>> pivotedBasis(std::vector<std::vector<T>> rest) {
        using Tr = ScalarTraits<T>;
        std::vector<std::vector<T>> basis;
        while (!rest.empty()) {
            std::size_t best = rest.size();
            T bestNorm{};
            for (std::size_t i = 0; i < rest.size(); i++) {
                const T norm = inner(rest[i], rest[i]);
                if constexpr (Tr::exact) {
                    if (!Tr::isZero(norm)) {
                        best = i;
                        bestNorm = norm;
                        break;
                    }
                } else {
                    if (best == rest.size() || norm.real() > bestNorm.real()) {
                        best = i;
                        bestNorm = norm;
                    }
                }
            }
            if (best == rest.size() || !Tr::significant(bestNorm)) {
                break;
            }
            auto b = std::move(rest[best]);
            rest.erase(rest.begin() + static_cast<std::ptrdiff_t>(best));
            if constexpr (!Tr::exact) {
                for (const auto &q: basis) {
                    const T c = inner(q, b);
                    for (std::size_t i = 0; i < b.size(); i++) {
                        b[i] = b[i] - c * q[i];
                    }
                }
                bestNorm = inner(b, b);
                if (!Tr::significant(bestNorm)) {
                    continue;// its residual was rounding error after all
                }
                const double scale = 1.0 / std::sqrt(bestNorm.real());
                for (auto &x: b) {
                    x *= scale;
                }
                bestNorm = 1.0;
            }
            for (auto &v: rest) {
                const T c = Tr::divide(inner(b, v), bestNorm);
                for (std::size_t i = 0; i < v.size(); i++) {
                    v[i] = v[i] - c * b[i];
                }
            }
            basis.push_back(std::move(b));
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
        using Tr = ScalarTraits<T>;
        const auto k = span->getVars().size();
        if (k > maxDenseSupport) {
            throw std::runtime_error("Error: span on " + std::to_string(k) +
                                     " qubits exceeds the dense limit of " + std::to_string(maxDenseSupport));
        }
        const std::size_t d = std::size_t{1} << k;
        std::vector<std::vector<T>> vs;
        for (auto *ket: span->getKets()) {
            auto v = evalKet<T>(ket);
            if constexpr (!Tr::exact) {
                const T norm = inner(v, v);
                if (Tr::isZero(norm)) {
                    continue;
                }
                const double scale = 1.0 / std::sqrt(norm.real());
                for (auto &x: v) {
                    x *= scale;
                }
            }
            vs.push_back(std::move(v));
        }
        return projectorMatrix(pivotedBasis(std::move(vs)), d);
    }

    // amplitudes {a, b} of the one-qubit initial value a|0> + b|1>; scaled to
    // unit length in floating point, kept as written when exact
    template<class T>
    std::vector<T> initAmplitudes(ExpNode *ket) {
        using Tr = ScalarTraits<T>;
        auto v = evalKet<T>(ket);
        const T norm = inner(v, v);
        if (Tr::isZero(norm)) {
            throw std::runtime_error("Error: the initial value of a qubit is the zero ket");
        }
        if constexpr (!Tr::exact) {
            const double scale = 1.0 / std::sqrt(norm.real());
            for (auto &x: v) {
                x *= scale;
            }
        }
        return v;
    }

    // ---- meet and join of closed subspaces on a local space ----

    // A subspace stored by the smaller of its two descriptions: the span of
    // vecs (RANGE), or the orthocomplement of that span (KERNEL). The vectors
    // are pairwise orthogonal, and normalized in floating point.
    template<class T>
    struct LocalSubspace {
        bool kernel{false};
        std::vector<std::vector<T>> vecs;
    };

    // columns of a row-major d x d matrix
    template<class T>
    std::vector<std::vector<T>> columnsOf(const std::vector<T> &m, std::size_t d) {
        std::vector<std::vector<T>> cols(d, std::vector<T>(d));
        for (std::size_t r = 0; r < d; r++) {
            for (std::size_t c = 0; c < d; c++) {
                cols[c][r] = m[r * d + c];
            }
        }
        return cols;
    }

    // I - m for a row-major d x d matrix
    template<class T>
    std::vector<T> identityMinus(const std::vector<T> &m, std::size_t d) {
        const T one = ScalarTraits<T>::fromRational(1, 1);
        std::vector<T> r(d * d);
        for (std::size_t i = 0; i < d * d; i++) {
            r[i] = (i % (d + 1) == 0 ? one : T{}) - m[i];
        }
        return r;
    }

    // the subspace a local projector projects onto, in its smaller form
    template<class T>
    LocalSubspace<T> subspaceOf(const std::vector<T> &p, std::size_t d) {
        auto range = pivotedBasis(columnsOf(p, d));
        if (2 * range.size() <= d) {
            return {false, std::move(range)};
        }
        return {true, pivotedBasis(columnsOf(identityMinus(p, d), d))};
    }

    template<class T>
    std::vector<T> projectorOf(const LocalSubspace<T> &s, std::size_t d) {
        auto p = projectorMatrix(s.vecs, d);
        return s.kernel ? identityMinus(p, d) : p;
    }

    // sum_i coeffs[i] * vs[i]
    template<class T>
    std::vector<T> combine(const std::vector<std::vector<T>> &vs, const std::vector<T> &coeffs, std::size_t d) {
        std::vector<T> r(d);
        for (std::size_t i = 0; i < vs.size(); i++) {
            if (ScalarTraits<T>::isZero(coeffs[i])) {
                continue;
            }
            for (std::size_t j = 0; j < d; j++) {
                r[j] = r[j] + coeffs[i] * vs[i][j];
            }
        }
        return r;
    }

    // Null space of the m x n matrix given by its rows, by reduced row
    // echelon form; exact field arithmetic only.
    template<class T>
    std::vector<std::vector<T>> exactNullSpace(std::vector<std::vector<T>> rows, std::size_t n) {
        using Tr = ScalarTraits<T>;
        const T one = Tr::fromRational(1, 1);
        std::vector<std::size_t> pivotCols;
        std::size_t r = 0;
        for (std::size_t c = 0; c < n && r < rows.size(); c++) {
            std::size_t p = r;
            while (p < rows.size() && Tr::isZero(rows[p][c])) {
                p++;
            }
            if (p == rows.size()) {
                continue;
            }
            std::swap(rows[r], rows[p]);
            const T inv = Tr::divide(one, rows[r][c]);
            for (auto &x: rows[r]) {
                x = x * inv;
            }
            for (std::size_t i = 0; i < rows.size(); i++) {
                if (i == r || Tr::isZero(rows[i][c])) {
                    continue;
                }
                const T f = rows[i][c];
                for (std::size_t j = 0; j < n; j++) {
                    rows[i][j] = rows[i][j] - f * rows[r][j];
                }
            }
            pivotCols.push_back(c);
            r++;
        }
        std::vector<std::vector<T>> nulls;
        for (std::size_t f = 0, k = 0; f < n; f++) {
            if (k < pivotCols.size() && pivotCols[k] == f) {
                k++;
                continue;
            }
            std::vector<T> x(n);
            x[f] = one;
            for (std::size_t i = 0; i < pivotCols.size(); i++) {
                x[pivotCols[i]] = T{} - rows[i][f];
            }
            nulls.push_back(std::move(x));
        }
        return nulls;
    }

    // One-sided Jacobi SVD (Hestenes): rotates the columns of w until they are
    // pairwise orthogonal, applying the same rotations to v (starting from I),
    // so that w_final = w_initial * v. The singular values are the final
    // column norms.
    inline void jacobiSvd(std::vector<std::vector<std::complex<double>>> &w,
                          std::vector<std::vector<std::complex<double>>> &v) {
        using C = std::complex<double>;
        const std::size_t m = w.size();
        v.assign(m, std::vector<C>(m));
        for (std::size_t i = 0; i < m; i++) {
            v[i][i] = 1.0;
        }
        auto rotate = [](std::vector<C> &xp, std::vector<C> &xq, double c, double s, C phase) {
            for (std::size_t i = 0; i < xp.size(); i++) {
                const C a = xp[i];
                const C b = std::conj(phase) * xq[i];
                xp[i] = c * a - s * b;
                xq[i] = s * a + c * b;
            }
        };
        for (int sweep = 0; sweep < 100; sweep++) {
            bool rotated = false;
            for (std::size_t p = 0; p < m; p++) {
                for (std::size_t q = p + 1; q < m; q++) {
                    const double alpha = inner(w[p], w[p]).real();
                    const double beta = inner(w[q], w[q]).real();
                    const C gamma = inner(w[p], w[q]);
                    const double g = std::abs(gamma);
                    if (g == 0.0 || g <= 1e-15 * std::sqrt(alpha * beta)) {
                        continue;
                    }
                    rotated = true;
                    // with x_q multiplied by conj(phase), <x_p|x_q> = g is real
                    const C phase = gamma / g;
                    const double zeta = (beta - alpha) / (2.0 * g);
                    const double t = (zeta >= 0.0 ? 1.0 : -1.0) / (std::abs(zeta) + std::sqrt(1.0 + zeta * zeta));
                    const double c = 1.0 / std::sqrt(1.0 + t * t);
                    const double s = c * t;
                    rotate(w[p], w[q], c, s, phase);
                    rotate(v[p], v[q], c, s, phase);
                }
            }
            if (!rotated) {
                break;
            }
        }
    }

    // Coefficient vectors n with sum_i n_i cols[i] = 0, where cols are the
    // columns of a matrix with `n` columns.
    template<class T>
    std::vector<std::vector<T>> nullSpaceOfColumns(const std::vector<std::vector<T>> &cols) {
        if constexpr (ScalarTraits<T>::exact) {
            const std::size_t m = cols.empty() ? 0 : cols[0].size();
            std::vector<std::vector<T>> rows(m, std::vector<T>(cols.size()));
            for (std::size_t j = 0; j < cols.size(); j++) {
                for (std::size_t i = 0; i < m; i++) {
                    rows[i][j] = cols[j][i];
                }
            }
            return exactNullSpace(rows, cols.size());
        } else {
            auto w = cols;
            std::vector<std::vector<T>> v;
            jacobiSvd(w, v);
            std::vector<std::vector<T>> nulls;
            for (std::size_t j = 0; j < w.size(); j++) {
                if (std::sqrt(inner(w[j], w[j]).real()) <= ScalarTraits<T>::tolerance) {
                    nulls.push_back(v[j]);
                }
            }
            return nulls;
        }
    }

    // A ∩ B for subspaces given by spanning sets, by Zassenhaus' algorithm:
    // row-reduce [a | a] and [b | 0] on the left half; the right halves of
    // the rows whose left half vanished span A ∩ B. Field operations only.
    template<class T>
    std::vector<std::vector<T>> zassenhausMeet(const std::vector<std::vector<T>> &as,
                                               const std::vector<std::vector<T>> &bs, std::size_t d) {
        using Tr = ScalarTraits<T>;
        std::vector<std::vector<T>> rows;
        for (const auto &a: as) {
            auto row = a;
            row.insert(row.end(), a.begin(), a.end());
            rows.push_back(std::move(row));
        }
        for (const auto &b: bs) {
            auto row = b;
            row.resize(2 * d);
            rows.push_back(std::move(row));
        }
        std::size_t r = 0;
        for (std::size_t c = 0; c < d && r < rows.size(); c++) {
            std::size_t p = r;
            while (p < rows.size() && Tr::isZero(rows[p][c])) {
                p++;
            }
            if (p == rows.size()) {
                continue;
            }
            std::swap(rows[r], rows[p]);
            for (std::size_t i = r + 1; i < rows.size(); i++) {
                if (Tr::isZero(rows[i][c])) {
                    continue;
                }
                const T f = Tr::divide(rows[i][c], rows[r][c]);
                for (std::size_t j = c; j < 2 * d; j++) {
                    rows[i][j] = rows[i][j] - f * rows[r][j];
                }
            }
            r++;
        }
        std::vector<std::vector<T>> meet;
        for (std::size_t i = r; i < rows.size(); i++) {
            meet.emplace_back(rows[i].begin() + static_cast<std::ptrdiff_t>(d), rows[i].end());
        }
        return pivotedBasis(std::move(meet));
    }

    // A ∩ B for orthonormal bases qa, qb, by the sine method: the singular
    // values of R = qb - qa (qa^† qb) are the sines of the principal angles
    // between A and B, and the right singular vectors with sine 0 give
    // A ∩ B = span{qb v}. Sines, unlike cosines, keep tiny angles apart.
    inline std::vector<std::vector<std::complex<double>>> sineMeet(const std::vector<std::vector<std::complex<double>>> &qa,
                                                                   const std::vector<std::vector<std::complex<double>>> &qb,
                                                                   std::size_t d) {
        using C = std::complex<double>;
        auto r = qb;
        for (auto &col: r) {
            for (const auto &a: qa) {
                const C c = inner(a, col);
                for (std::size_t i = 0; i < d; i++) {
                    col[i] -= c * a[i];
                }
            }
        }
        std::vector<std::vector<C>> v;
        jacobiSvd(r, v);
        std::vector<std::vector<C>> meet;
        for (std::size_t j = 0; j < r.size(); j++) {
            if (std::sqrt(inner(r[j], r[j]).real()) <= ScalarTraits<C>::tolerance) {
                meet.push_back(combine(qb, v[j], d));
            }
        }
        return pivotedBasis(std::move(meet));
    }

    // A ∩ B with A = span(qa) and B = span(kb)^⊥: x = qa n with kb^† qa n = 0
    template<class T>
    std::vector<std::vector<T>> rangeMeetKernel(const std::vector<std::vector<T>> &qa,
                                                const std::vector<std::vector<T>> &kb, std::size_t d) {
        std::vector<std::vector<T>> cols;// column i is kb^† qa_i
        for (const auto &a: qa) {
            std::vector<T> col;
            for (const auto &k: kb) {
                col.push_back(inner(k, a));
            }
            cols.push_back(std::move(col));
        }
        std::vector<std::vector<T>> meet;
        for (const auto &n: nullSpaceOfColumns(cols)) {
            meet.push_back(combine(qa, n, d));
        }
        return pivotedBasis(std::move(meet));
    }

    // A ∩ B, working only on the stored (smaller) side of each operand
    template<class T>
    LocalSubspace<T> meetLocal(LocalSubspace<T> a, LocalSubspace<T> b, std::size_t d) {
        if (!a.kernel && !b.kernel) {
            if constexpr (ScalarTraits<T>::exact) {
                return {false, zassenhausMeet(a.vecs, b.vecs, d)};
            } else {
                return {false, sineMeet(a.vecs, b.vecs, d)};
            }
        }
        if (a.kernel && b.kernel) {
            // (A^⊥ + B^⊥)^⊥
            auto all = a.vecs;
            all.insert(all.end(), b.vecs.begin(), b.vecs.end());
            return {true, pivotedBasis(std::move(all))};
        }
        if (a.kernel) {
            std::swap(a, b);
        }
        return {false, rangeMeetKernel(a.vecs, b.vecs, d)};
    }

    // Projector onto the meet (A ∩ B) or join (A + B) of the subspaces of two
    // local d x d projectors. The join is the dual meet
    // (A^⊥ ∩ B^⊥)^⊥, and taking ^⊥ only flips RANGE / KERNEL.
    template<class T>
    std::vector<T> meetOrJoinLocal(const std::vector<T> &pa, const std::vector<T> &pb, std::size_t d, bool meet) {
        auto a = subspaceOf(pa, d);
        auto b = subspaceOf(pb, d);
        if (!meet) {
            a.kernel = !a.kernel;
            b.kernel = !b.kernel;
        }
        auto result = meetLocal(std::move(a), std::move(b), d);
        if (!meet) {
            result.kernel = !result.kernel;
        }
        return projectorOf(result, d);
    }

    // Embed each local basis state in the full register, with unlisted qubits set to zero.
    inline std::vector<std::vector<bool>> localBasisBits(std::size_t nqubits,
                                                         const std::vector<std::size_t> &qubits) {
        const auto k = qubits.size();
        const std::size_t d = std::size_t{1} << k;
        std::vector<std::vector<bool>> basis(d, std::vector<bool>(nqubits, false));
        for (std::size_t a = 0; a < d; ++a) {
            for (std::size_t j = 0; j < k; ++j) {
                basis[a][qubits[j]] = ((a >> (k - 1 - j)) & 1U) != 0;
            }
        }
        return basis;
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
