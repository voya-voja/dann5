// REVIEW_START: exact variable elimination solver (new file)
#ifndef D5ElimSolver_h
#define D5ElimSolver_h

#pragma once

#include <pybind11/pybind11.h>

#include <Qsolver.h>
#include <Qubo.h>
#include <QuboSolver.h> // REVIEW: paging, step 3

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
        class D5ElimSolver : public Qsolver,
                             public QuboSolver // REVIEW: paging, step 3
        {
        public:
            typedef shared_ptr<D5ElimSolver> Sp;

            // Largest supported elimination width (a table of 2^width values)
            static const size_t cMaxWidth = 24;

            D5ElimSolver(size_t capacity = cCapacityNodes); // REVIEW: paging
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

            // REVIEW_START: paging, step 3
            // What limits this solver is its elimination width, not the
            // nodes and not the time: measured, a 96 node QUBO takes 0.5 s
            // and a 133 node one 3.5 s, while a 169 node QUBO is refused
            // because its width is 25. A QUBO's width is known only once its
            // elimination order is built, so the capacity is a node count
            // that the gate QUBOs of dann5 stay inside, and a page that is
            // refused is split again by a paged solver.
            constexpr static const size_t cCapacityNodes = 128;

            // The nodes an elimination solver gets through in the given time
            static size_t NodesFor(double seconds);

            // The biggest problem this solver takes
            virtual size_t capacity() const { return mCapacity; };
            void capacity(size_t nodesNo) { mCapacity = nodesNo; };

            // Sets the capacity to the nodes of a time budget, for a test
            // that needs pages this machine solves in that time
            void timeBudget(double seconds)
                                        { mCapacity = NodesFor(seconds); };

            // Reports the elimination width of the last solution
            virtual string report() const;
            // REVIEW_END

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
            // REVIEW: paging, step 3
            size_t          mCapacity = cCapacityNodes;
        };

        // Registers the local solvers with Qsolver::Register():
        // "exhaustive" (D5QuboSolver) and "elim" (D5ElimSolver)
        void RegisterSolvers();
    };
};

#endif /* D5ElimSolver_h */
// REVIEW_END
