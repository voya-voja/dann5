//
//  QuboPageSolver.h
//  d5o
//
//  Created by Nebojsa Vojinovic on 2026-12-29.
//

#ifndef QuboPageSolver_h
#define QuboPageSolver_h
#pragma once

#include <pybind11/pybind11.h>

#include <PageSolver.h>
#include <Qubo.h>
#include <QuboCompiler.h>
#include <QuboSolver.h>

using namespace std;

namespace dann5 {
    namespace ocean {
        // Solves a quantum statement whose QUBO doesn't fit a solver, by
        // splitting the QUBO into pages, i.e. sub-QUBOs of no more nodes than
        // the solver of the pages takes, and joining their solutions.
        //
        // PageSolver holds the algorithm; this class says that a page is a
        // sub-QUBO: it splits a statement with QubosCompiler, measures a page
        // with QuboAnalyzer, and gives a page to the QuboSolver it was given.
        // A circuit page solver does the same for sub-circuits.
        class QuboPageSolver : public PageSolver, public QuboSolver
        {
        public:
            typedef shared_ptr<QuboPageSolver> Sp;

            // Initializes a QUBO page solver with the solver of its pages
            // and, optionally, a capacity that overrides the page solver's
            // when it is smaller, e.g. to page a statement into smaller pages
            // than the solver of the pages could take.
            // The solver of the pages has to be a quantum solver, too, as its
            // Qsolver::capacity() and Qsolver::fits(...) say how big a page
            // may be: D5QuboSolver, D5ElimSolver and DwaveSolver all are.
            // REVIEW: paging, step 4 - the granularity says what a page is
            // made of: a cell of the statement, e.g. a column of a product,
            // or a single QUBO table. Paging by table keeps the pages and the
            // nodes they share small whatever the operands' width.
            QuboPageSolver(QuboSolver::Sp pageSolver,
                           size_t capacity = cNoLimit,
                           QubosCompiler::Granularity granularity
                                            = QubosCompiler::cCell);

            // destructor
            virtual ~QuboPageSolver();

            // Returns the solutions of a quantum statement, solved page by
            // page (PageSolver::solution)
            virtual Qevaluations solution(const Qstatement& statement)
                            { return PageSolver::solution(statement); };

            // Returns the solutions of a QUBO. A QUBO has no cells to split
            // into pages, so it is solved as one page: compile a quantum
            // statement to page it.
            virtual Qevaluations solution(const Qubo& qubo);

            // Returns the biggest page this solver gives to the solver of its
            // pages: that solver's capacity, or the smaller capacity given to
            // this one
            virtual size_t pageCapacity() const;

            // Returns the solver of the pages, so that its own accessors stay
            // reachable, e.g. D5ElimSolver::width()
            QuboSolver::Sp solver() const { return mpSolver; };

            // Returns the pages the last statement was split into
            const Qubos& qubos() const { return mQubos; };

            // Returns what a page is made of: a cell, or a single QUBO table
            QubosCompiler::Granularity granularity() const
                                                    { return mGranularity; };

        protected:
            // Splits the statement into sub-QUBOs of no more than the given
            // number of nodes and returns the number of pages
            virtual size_t page(const Qstatement& statement, size_t capacity);

            // Returns the nodes of the biggest atom of the pages
            virtual size_t largestAtom() const { return mLargestAtom; };

            // Returns the order in which the pages should be joined
            virtual vector<size_t> order() const;

            // Returns the nodes and the branches of a page
            virtual size_t pageNodesNo(size_t at) const;
            virtual size_t pageBranchesNo(size_t at) const;

            // Returns true when the solver of the pages takes the page
            virtual bool pageFits(size_t at) const;

            // Returns the evaluations of a page
            virtual Qevaluations pageSolution(size_t at);

            // Returns what the solver of the pages reported about the page
            virtual string pageReport() const;

        private:
            // Returns the solver of the pages as a quantum solver, for its
            // capacity(), fits(...) and report()
            Qsolver* quantumSolver() const;

            QuboSolver::Sp  mpSolver;       // the solver of the pages
            size_t          mCapacity;      // a capacity given to override
            Qubos           mQubos;         // the pages of the statement
            Qinterfaces     mPagesNodes;    // the nodes of each page
            size_t          mLargestAtom = 0; // the biggest atom's nodes
            QubosCompiler::Granularity mGranularity; // what a page is made of
        };
    };
};

#endif /* QuboPageSolver_h */
