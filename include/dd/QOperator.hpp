//
// Created by CanhDo on 2026/12/04.
//

#ifndef QOPERATOR_HPP
#define QOPERATOR_HPP

#include "dd/Package_fwd.hpp"
#include "dd/exact/DwNode.hpp"
#include <utility>
#include <variant>

// Backend-neutral handle for an operator on all qubits either
// an MQT Core matrix DD (floating-point backend) or an exact-dd matrix DD (exact backend).
// Used for the projectors that property formulas compile to.
struct QOperator {
    std::variant<qc::MatrixDD, dd::exact::DwMEdge> m;

    QOperator() = default;
    QOperator(qc::MatrixDD e) : m{e} {}
    QOperator(dd::exact::DwMEdge e) : m{std::move(e)} {}

    [[nodiscard]] qc::MatrixDD &mqt() { return std::get<qc::MatrixDD>(m); }
    [[nodiscard]] const qc::MatrixDD &mqt() const { return std::get<qc::MatrixDD>(m); }
    [[nodiscard]] dd::exact::DwMEdge &exact() { return std::get<dd::exact::DwMEdge>(m); }
    [[nodiscard]] const dd::exact::DwMEdge &exact() const { return std::get<dd::exact::DwMEdge>(m); }
};

#endif//QOPERATOR_HPP
