// REVIEW_START: exact variable elimination solver (new file)
#ifndef D5ElimSolver_h
#define D5ElimSolver_h

#pragma once

#include <pybind11/pybind11.h>

#include <Qsolver.h>
#include <Qubo.h>

#include <string>
#include <vector>

namespace dann5 {
    namespace ocean {

        // An exact local QUBO solver that returns all evaluations with the
        // lowest energy, the same results as D5QuboSolver, using variable
        // (bucket) elimination instead of trying all 2^n samples:
        //  1. nodes are eliminated one by one (fewest new couplings first);
        //     eliminating a node replaces all terms that contain it with one
        //     table over its neighbours, holding the lowest energy for each of
        //     their values;
        //  2. when all nodes are eliminated the lowest energy is known;
        //  3. walking back through the nodes, every value that keeps the
        //     lowest energy is followed, so all lowest-energy evaluations are
        //     listed.
        // The work grows with 2^width, where width is the largest number of
        // neighbours a node has when it is eliminated. Gate-based QUBOs
        // (adders, comparators, multipliers) have a small width, so they are
        // solved much faster than by an exhaustive search.
        // If the width exceeds cMaxWidth the solver throws logic_error.
        class D5ElimSolver : public Qsolver
        {
        public:
            typedef shared_ptr<D5ElimSolver> Sp;

            // Largest supported elimination width (a table of 2^width values)
            static const size_t cMaxWidth = 24;

            D5ElimSolver();
            D5ElimSolver(const Qubo& qubo);
            ~D5ElimSolver();

            // Returns the lowest-energy evaluations of a quantum statement and
            // sets valid(): false when the lowest energy is above the energy
            // of an exact solution (no assignment satisfies the statement)
            virtual Qevaluations solution(const Qstatement& statement);

            // Returns the lowest-energy evaluations of a QUBO (valid() is true)
            virtual Qevaluations solution(const Qubo& qubo);

            // Returns the last evaluations
            const Qevaluations& solution() const { return mSolution; };

            // The lowest energy found
            double minEnergy() const { return mMinEnergy; };

            // false, if no exact solution was found for the last statement
            virtual bool valid() const { return mValid; };

            // The energy of an exact solution of the last statement
            double validEnergy() const { return mValidEnergy; };

            // The largest elimination width of the last solved QUBO
            size_t width() const { return mWidth; };

            // Clears the last solution
            virtual void reset();

        protected:
            // Solves the QUBO
            void solve(const Qubo& qubo);

        private:
            double          mMinEnergy;     // lowest energy found
            Qevaluations    mSolution;      // lowest-energy evaluations
            bool            mValid;         // false, if no exact solution
            double          mValidEnergy;   // energy of an exact solution
            size_t          mWidth;         // largest elimination width
        };

        // Registers the local solvers with Qsolver::Register():
        // "exhaustive" (D5QuboSolver) and "elim" (D5ElimSolver)
        void RegisterSolvers();
    };
};

#endif /* D5ElimSolver_h */
// REVIEW_END
