//
//  CircuitPageSolver.h
//  d5q
//
//  Created by Nebojsa Vojinovic on 2026-12-29.
//

#ifndef CircuitPageSolver_h
#define CircuitPageSolver_h
#pragma once

#include <pybind11/pybind11.h>

#include <PageSolver.h>
#include <Circuits.h>
#include <CircuitCompiler.h>
#include <D5circuitSolver.h>

using namespace std;

namespace dann5 {
    namespace qiskit {
        // Solves a quantum statement whose circuit doesn't fit a solver, by
        // splitting the circuit into pages, i.e. sub-circuits of no more
        // qubits than the solver of the pages takes, and joining their
        // solutions.
        //
        // PageSolver holds the algorithm; this class says that a page is a
        // sub-circuit: it splits a statement with CircuitsCompiler, measures
        // a page by its qubits and its gates, and gives a page to the
        // D5circuitSolver it was given. QuboPageSolver does the same for
        // sub-QUBOs.
        //
        // A page is measured by the qubits it puts in superposition, i.e.
        // by its free inputs and the variables it shares with the pages
        // before it: a circuit of k qubits in superposition is run 2^k
        // times, whatever else is in it, so that is what a page costs and
        // what the capacity of the solver of the pages limits. A page can
        // hold many more qubits than that.
        //
        // A circuit's helper qubits are left out of a page's evaluations:
        // the compiler numbers them as the circuit it builds counts them, so
        // the same name means different qubits in two pages. The pages join
        // on the statement's variables (D5circuit::variables()).
        class CircuitPageSolver : public PageSolver, public D5circuitSolver
        {
        public:
            typedef shared_ptr<CircuitPageSolver> Sp;

            // Initializes a circuit page solver with the solver of its pages
            // and, optionally, a capacity that overrides the page solver's
            // when it is smaller, e.g. to page a statement into smaller
            // pages than the solver of the pages could take.
            // The solver of the pages has to be a quantum solver, too, as
            // its Qsolver::capacity() and Qsolver::fits(...) say how big a
            // page may be: CircuitSolver and the QiskitSolver subclasses
            // that run a circuit on a Qiskit simulator or backend all are.
            CircuitPageSolver(D5circuitSolver::Sp pageSolver,
                              size_t capacity = cNoLimit);

            // destructor
            virtual ~CircuitPageSolver();

            // Returns the solutions of a quantum statement, solved page by
            // page (PageSolver::solution)
            virtual Qevaluations solution(const Qstatement& statement)
                            { return PageSolver::solution(statement); };

            // Returns the solutions of a dann5 circuit. A circuit has no
            // cells to split into pages, so it is solved as one page:
            // compile a quantum statement to page it.
            virtual Qevaluations solution(const D5circuit& circuit);

            // Returns the biggest page this solver gives to the solver of
            // its pages: that solver's capacity, or the smaller capacity
            // given to this one
            virtual size_t pageCapacity() const;

            // Returns the solver of the pages, so that its own accessors
            // stay reachable, e.g. CircuitSolver::counts()
            D5circuitSolver::Sp solver() const { return mpSolver; };

            // Returns the pages the last statement was split into
            const Circuits& circuits() const { return mCircuits; };

        protected:
            // Splits the statement into sub-circuits of no more than the
            // given number of qubits in superposition and returns the
            // number of pages
            virtual size_t page(const Qstatement& statement, size_t capacity);

            // Returns the qubits in superposition of the biggest atom of
            // the pages
            virtual size_t largestAtom() const { return mLargestAtom; };

            // Returns the order in which the pages should be joined
            virtual vector<size_t> order() const;

            // Returns the qubits in superposition and the gates of a page
            virtual size_t pageNodesNo(size_t at) const;
            virtual size_t pageBranchesNo(size_t at) const;

            // Returns true when the solver of the pages takes the page
            virtual bool pageFits(size_t at) const;

            // Returns true when a page has no gates. A page of no qubits in
            // superposition is not empty: it has one run, and that run
            // either satisfies its part of the statement or doesn't.
            virtual bool pageIsEmpty(size_t at) const
                                        { return pageBranchesNo(at) == 0; };

            // Returns what a page is measured in, for report()
            virtual string unit() const
                                { return "qubits in superposition"; };

            // Returns the evaluations of a page, without its helper qubits
            virtual Qevaluations pageSolution(size_t at);

            // Returns what the solver of the pages reported about the page
            virtual string pageReport() const;

        private:
            // Returns a page as a dann5 circuit
            const D5circuit& circuit(size_t at) const;

            // Returns the solver of the pages as a quantum solver, for its
            // capacity(), fits(...) and report()
            Qsolver* quantumSolver() const;

            D5circuitSolver::Sp mpSolver;   // the solver of the pages
            size_t          mCapacity;      // a capacity given to override
            Circuits        mCircuits;      // the pages of the statement
            Qinterfaces     mPagesNodes;    // the variables of each page
            size_t          mLargestAtom = 0; // the biggest atom's qubits
        };
    };
};

#endif /* CircuitPageSolver_h */
