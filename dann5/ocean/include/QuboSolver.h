//
//  QuboSolver.h
//  d5o
//
//  Created by Nebojsa Vojinovic on 2026-12-29.
//

#ifndef QuboSolver_h
#define QuboSolver_h
#pragma once

#include <memory>

#include <Qevaluation.h>
#include <Qubo.h>

using namespace std;

namespace dann5 {
    namespace ocean {
        // An interface of a solver of a QUBO, i.e. of a compiled quantum
        // statement or of one page of it.
        //
        // It is an interface and not a quantum solver (Qsolver): a solver of
        // QUBOs is also a Qsolver, like D5QuboSolver, D5ElimSolver and
        // DwaveSolver, while QuboPageSolver gives a page to the solver it was
        // given without being a QUBO solver of that kind itself.
        class QuboSolver
        {
        public:
            typedef shared_ptr<QuboSolver> Sp;

            // destructor
            virtual ~QuboSolver() = default;

            // Returns the evaluations of a QUBO
            virtual Qevaluations solution(const Qubo& qubo) = 0;
        };
    };
};

#endif /* QuboSolver_h */
