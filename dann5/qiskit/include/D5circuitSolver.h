//
//  D5circuitSolver.h
//  d5q
//
//  Created by Nebojsa Vojinovic on 2026-12-29.
//

#ifndef D5circuitSolver_h
#define D5circuitSolver_h
#pragma once

#include <memory>

#include <Qevaluation.h>
#include <Circuits.h>

using namespace std;

namespace dann5 {
    namespace qiskit {
        // An interface of a solver of a dann5 circuit, i.e. of a compiled
        // quantum statement or of one page of it.
        //
        // It is an interface and not a quantum solver (Qsolver): a solver of
        // dann5 circuits is also a Qsolver, like CircuitSolver and the
        // QiskitSolver subclasses that run a circuit on a Qiskit simulator
        // or backend, while CircuitPageSolver gives a page to the solver it
        // was given without being a circuit solver of that kind itself.
        class D5circuitSolver
        {
        public:
            typedef shared_ptr<D5circuitSolver> Sp;

            // destructor
            virtual ~D5circuitSolver() = default;

            // Returns the evaluations of a dann5 circuit
            virtual Qevaluations solution(const D5circuit& circuit) = 0;
        };
    };
};

#endif /* D5circuitSolver_h */
