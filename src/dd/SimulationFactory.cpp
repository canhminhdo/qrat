//
// Created by CanhDo on 2026/07/28.
//

#include "dd/SimulationFactory.hpp"

#include "Configuration.hpp"
#include "core/Token.hpp"
#include "dd/exact/DwSimulation.hpp"
#include "dd/mqt/DDSimulation.hpp"
#include <stdexcept>
#include <string>

SimulationBase *SimulationFactory::create(SyntaxProg *prog) {
    if (prog->getNqubits() == 0) {
        throw std::runtime_error("Error: Program " + std::string(Token::name(prog->getName())) + " declares no qubits");
    }
    switch (Configuration::backend) {
        case Configuration::SimBackend::EXACT:
            return new DwSimulation(prog);
        case Configuration::SimBackend::MQT:
        default:
            return new DDSimulation(prog);
    }
}