//
//  PageSolver.h
//  d5
//
//  Created by Nebojsa Vojinovic on 2026-12-29.
//

#ifndef PageSolver_h
#define PageSolver_h
#pragma once

#include <string>
#include <vector>

#include <Qsolver.h>
#include <Qjoin.h>
#include <Qstatement.h>

using namespace std;

namespace dann5 {
    // What solving one page cost and returned
    struct Qpage
    {
        size_t  nodesNo = 0;        // the page's nodes, or qubits
        size_t  branchesNo = 0;     // the page's branches, or gates
        size_t  evaluationsNo = 0;  // the evaluations the page solver returned
        double  energy = 0;         // the lowest energy of the page
        size_t  milliseconds = 0;   // the time the page took
        string  report;             // what the page solver reported
    };

    typedef vector<Qpage> Qpages;

    // Solves a quantum statement that doesn't fit a solver by splitting it
    // into pages and joining the solutions of the pages.
    //
    // A page solver is an orchestrator: it splits a statement into pages, has
    // each page solved by the solver it was given, and joins the solutions
    // with Qjoin. This class holds that algorithm, which is the same whatever
    // a page is, while a derived class says what a page is and how one is
    // split, solved and measured: QuboPageSolver solves pages that are
    // sub-QUBOs, and a circuit page solver pages that are sub-circuits.
    //
    // The solver of the pages decides how big a page may be, through
    // Qsolver::capacity() and Qsolver::fits(), so that a page always fits
    // what solves it: an exhaustive solver is limited by the time that
    // 2^nodes runs take, an elimination solver by its elimination width, and
    // a quantum processor by the qubits its topology can embed. A page that
    // its solver refuses is not cut, as a QUBO branch or a gate split between
    // two pages has no meaning: the statement is paged again, into smaller
    // pages, until the pages are single atoms, which cannot be split.
    //
    // Pages are solved one at a time, as a quantum processor takes one
    // submission at a time, and a page solver written in Python is called
    // through pybind11, which needs the interpreter's lock.
    //
    // valid() is true when every page joined, i.e. when the pages have
    // solutions in common. The join's energy is then the sum of the pages'
    // energies, which is the statement's valid energy, so a paged solve says
    // "no solution" exactly when an unpaged one does.
    class PageSolver : public Qsolver
    {
    public:
        typedef shared_ptr<PageSolver> Sp;

        // Default page solver constructor
        PageSolver() {};

        // destructor
        virtual ~PageSolver() {};

        // Returns the solutions of a quantum statement, solved page by page.
        // Sets valid() to false when the pages have no solution in common,
        // i.e. when the statement has no solution. Throws a logic_error when
        // the statement's smallest page is still above the page capacity.
        virtual Qevaluations solution(const Qstatement& statement);

        // Returns the last solutions
        const Qevaluations& solution() const { return mJoin.evaluations(); };

        // false when the pages have no solution in common
        virtual bool valid() const { return mValid; };

        // A page solver takes a statement of any size: that is what it is
        // for. What it gives the solver of its pages is pageCapacity().
        virtual size_t capacity() const { return cNoLimit; };

        // Returns the biggest page this solver gives to the solver of its
        // pages: that solver's capacity, or a smaller capacity given to this
        // one
        virtual size_t pageCapacity() const = 0;

        // REVIEW_START: durations out of the report
        // The durations moved out of report() into timing(): a report that a
        // unit test writes into its log must be the same on every machine and
        // in every build mode, and a measured duration is not.
        // Reports the pages and their join
        virtual string report() const;

        // Returns what the pages and the join took, as text for a human. It
        // differs on every run, so it is never written into a test log.
        string timing() const;
        // REVIEW_END

        // Returns what each page cost and returned
        const Qpages& pages() const { return mPages; };

        // Returns the join of the pages' solutions: its peak, its overflow
        // and its compromise
        const Qjoin& join() const { return mJoin; };

        // Returns the join of the pages' solutions, to set its limit and its
        // tolerance before solving, e.g. a tolerance for the samples of a
        // quantum processor
        Qjoin& join() { return mJoin; };

        // Returns the times the statement was paged again, into smaller
        // pages, because the solver of the pages refused a page
        size_t repagings() const { return mRepagings; };

        // Returns the time the pages, the join and both took, in milliseconds
        size_t pagesTime() const;
        size_t joinTime() const { return mJoinTime; };
        size_t time() const { return pagesTime() + mJoinTime; };

        // Clears the last solution
        virtual void reset();

    protected:
        // Splits the statement into pages of no more than the given capacity
        // and returns the number of pages
        virtual size_t page(const Qstatement& statement, size_t capacity) = 0;

        // Returns the nodes of the biggest atom of the pages, i.e. the
        // smallest capacity that the statement can be paged into
        virtual size_t largestAtom() const = 0;

        // Returns the order in which the pages should be solved and joined
        virtual vector<size_t> order() const = 0;

        // Returns the nodes and the branches of a page
        virtual size_t pageNodesNo(size_t at) const = 0;
        virtual size_t pageBranchesNo(size_t at) const = 0;

        // REVIEW_START: circuit paging
        // Returns true when a page has nothing to solve. A page of no nodes
        // is empty, unless a derived class measures a page by something
        // that can be 0 while the page still constrains its variables: a
        // circuit page of no qubits in superposition has one run, and that
        // run either satisfies its part of the statement or doesn't.
        virtual bool pageIsEmpty(size_t at) const
                                        { return pageNodesNo(at) == 0; };

        // Returns what a page is measured in, for report()
        virtual string unit() const { return "nodes"; };
        // REVIEW_END

        // Returns true when the solver of the pages can solve the page
        virtual bool pageFits(size_t at) const = 0;

        // Returns the evaluations of a page. Throws when the solver of the
        // pages can refuse a page only by throwing.
        virtual Qevaluations pageSolution(size_t at) = 0;

        // Returns what the solver of the pages reported about the last page
        virtual string pageReport() const = 0;

    private:
        // Solves the pages one at a time and joins their solutions
        void solvePages(size_t pagesNo);

        // Solves one page and joins its solutions. Returns false when the
        // page was refused or it has no solution.
        bool solvePage(size_t at);

        Qpages  mPages;             // what each page cost and returned
        Qjoin   mJoin;              // the join of the pages' solutions
        size_t  mJoinTime = 0;      // the time the join took
        bool    mValid = true;      // false, if the pages didn't join
        size_t  mRepagings = 0;     // times paged again, into smaller pages
        bool    mRefused = false;   // the page solver refused a page
        string  mRefusal;           // why it refused it
    };
};

#endif /* PageSolver_h */
