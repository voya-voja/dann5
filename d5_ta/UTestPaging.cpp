//
//  UTestPaging.cpp
//  d5_ta
//
// REVIEW_START: paging, step 1 (new file)
// Unit tests of QubosCompiler (QuboCompiler.h), which splits a quantum
// statement into pages, i.e. sub-QUBOs of a limited number of nodes.
//
// A large statement doesn't fit a quantum processor with a limited number of
// physical nodes. Paging solves it in parts: each page is solved on its own
// and the solutions of the pages are joined into the solutions of the whole
// statement. Two solutions of two pages join when they give the same value to
// every node the pages share (Qevaluation::operator+).
//
// An atom, i.e. a Q cell operation with the QUBO tables of its nested
// operations, is never split: a QUBO branch is a coupling of two nodes, and a
// branch split between two pages has no meaning. So the biggest atom of a
// statement, largestAtom(), is the smallest page the statement can be split
// into, and a page is bigger than the maximum only when it is one such atom.
//
// Every example prints its statement, its pages and its results, so the
// sections can be used as material for the Jupyter notebooks.

#include "UTestPaging.hpp"

// REVIEW_START: durations out of the report
#include <iostream>
// REVIEW_END

#include <Qwhole.h>
#include <Qbit.h>
#include <Qblock.h>
#include <Qassign.h>
#include <Qbinder.h>
#include <QuboCompiler.h>
#include <Qjoin.h>
#include <QuboPageSolver.h>
#include <D5QuboSolver.h>
#include <QuboAnalyzer.h>
#include <Qsolver.h>
#include <D5ElimSolver.h>
// REVIEW_START: circuit paging
#include <CircuitCompiler.h>
#include <CircuitSolver.h>
#include <CircuitPageSolver.h>
// REVIEW_END

#include <algorithm>
#include <stdexcept>
#include <vector>

using namespace dann5test;
using namespace dann5;
using namespace dann5::ocean;
using namespace dann5::qiskit;  // REVIEW: circuit paging

namespace
{
    // Compiles a statement into pages of no more than maxNoNodes nodes and
    // reports the pages, the nodes they share and the biggest atom
    void showPages(ostream& out, const Qstatement& statement,
                   size_t maxNoNodes)
    {
        QuboCompiler wholeCompiler;
        statement.compile(wholeCompiler);
        QuboAnalyzer whole(wholeCompiler.qubo());
        QubosCompiler compiler(maxNoNodes);
        statement.compile(compiler);
        const Qubos& pages = compiler.qubos();
        out << statement.toString() << endl
            << " the whole statement: " << whole.nodesNo() << " nodes & "
            << whole.branchesNo() << " branches" << endl
            << " no more than " << maxNoNodes << " nodes per page: "
            << pages.size() << " page(s)" << endl;
        for (size_t at = 0; at < pages.size(); at++)
        {
            QuboAnalyzer page(pages[at]);
            out << "  page " << at << ": " << page.nodesNo() << " nodes & "
                << page.branchesNo() << " branches, shares "
                << compiler.interfaces()[at].size()
                << " node(s) with the pages before it" << endl;
        }
        out << " the biggest atom has " << compiler.largestAtom()
            << " nodes, so " << compiler.largestAtom()
            << " is the smallest page this statement can be split into"
            << endl;
    }

    // Solves the pages one by one and joins their evaluations into the
    // evaluations of the whole statement (Qjoin).
    //
    // This is what a page solver does (QuboPageSolver): here the pages are
    // solved by D5ElimSolver, so that the sections compare the two ways of
    // solving and not two solvers.
    Qevaluations solvePages(const Qubos& pages, Qjoin& join,
                            const vector<size_t>& order)
    {
        for (size_t at = 0; at < order.size(); at++)
        {
            D5ElimSolver solver;
            join.add(solver.solution(pages[order[at]]));
        }
        return join.evaluations();
    }

    // The lines of a solutions string, sorted: two solvers can find the same
    // solutions in another order
    vector<string> lines(const string& solutions)
    {
        vector<string> lines;
        string line;
        for (char c : solutions)
        {
            if (c != '\n') { line += c; continue; }
            if (!line.empty()) lines.push_back(line);
            line.clear();
        }
        if (!line.empty()) lines.push_back(line);
        sort(lines.begin(), lines.end());
        return lines;
    }

    // Solves a statement as a whole and in pages, and compares the solutions
    // of the variables in the binder
    void compare(ostream& out, Qstatement& statement, Qbinder& binder,
                 size_t maxNoNodes)
    {
        out << statement.toString() << endl;
        QuboCompiler wholeCompiler;
        statement.compile(wholeCompiler);
        QuboAnalyzer whole(wholeCompiler.qubo());
        D5ElimSolver solver;
        Qevaluations wholeEvltns = solver.solution(wholeCompiler.qubo());
        binder.reset();
        binder.add(wholeEvltns);
        string wholeSolutions = binder.solutions();
        out << " the whole statement, " << whole.nodesNo() << " nodes:"
            << endl << wholeSolutions;

        QubosCompiler compiler(maxNoNodes);
        statement.compile(compiler);
        Qjoin join;
        vector<size_t> order = Qjoin::order(compiler.pagesNodes());
        Qevaluations pagedEvltns = solvePages(compiler.qubos(), join, order);
        binder.reset();
        binder.add(pagedEvltns);
        string pagedSolutions = binder.solutions();
        out << " in " << compiler.qubos().size() << " page(s) of no more than "
            << maxNoNodes << " nodes, joined in " << join.peak()
            << " evaluations at most:" << endl << pagedSolutions;

        // the solutions are sets: the pages can find them in another order
        out << " same solutions: "
            << (lines(wholeSolutions) == lines(pagedSolutions) ? "yes" : "NO")
            << endl;
    }

    // REVIEW_START: circuit paging
    // Returns a page of a circuit page solver as a dann5 circuit
    const D5circuit& page(const Circuits& pages, size_t at)
    {
        return *dynamic_cast<const D5circuit*>(pages[at].get());
    }

    // Compiles a statement into circuit pages of no more than maxSuperposed
    // qubits in superposition and reports the pages
    void showCircuitPages(ostream& out, const Qstatement& statement,
                          size_t maxSuperposed)
    {
        CircuitCompiler wholeCompiler;
        statement.compile(wholeCompiler);
        const D5circuit& whole = wholeCompiler.circuit();
        CircuitsCompiler compiler(maxSuperposed);
        statement.compile(compiler);
        const Circuits& pages = compiler.circuits();
        out << statement.toString() << endl
            << " the whole statement: " << whole.nodesNo() << " qubits, "
            << whole.superposedNo() << " of them in superposition & "
            << whole.instructions().size() << " gates" << endl
            << " no more than " << maxSuperposed
            << " qubits in superposition per page: " << pages.size()
            << " page(s)" << endl;
        for (size_t at = 0; at < pages.size(); at++)
        {
            const D5circuit& circuit = page(pages, at);
            out << "  page " << at << ": " << circuit.superposedNo()
                << " of " << circuit.nodesNo() << " qubits in superposition & "
                << circuit.instructions().size() << " gates, shares "
                << compiler.interfaces()[at].size()
                << " variable(s) with the pages before it" << endl;
        }
        out << " the biggest atom puts " << compiler.largestAtom()
            << " qubits in superposition, so " << compiler.largestAtom()
            << " is the smallest page this statement can be split into"
            << endl;
    }

    // Solves a statement as one circuit and as circuit pages, and compares
    // the solutions of the variables in the binder
    void compareCircuits(ostream& out, Qstatement& statement, Qbinder& binder,
                         size_t maxSuperposed)
    {
        out << statement.toString() << endl;
        CircuitCompiler wholeCompiler;
        statement.compile(wholeCompiler);
        const D5circuit& whole = wholeCompiler.circuit();
        CircuitSolver solver(false);
        Qevaluations wholeEvltns = solver.solution(whole);
        binder.reset();
        binder.add(wholeEvltns);
        string wholeSolutions = binder.solutions();
        out << " the whole statement, " << whole.superposedNo()
            << " qubits in superposition, i.e. " << solver.runs()
            << " runs:" << endl << wholeSolutions;

        CircuitPageSolver paged(
            D5circuitSolver::Sp(new CircuitSolver(false)), maxSuperposed);
        Qevaluations pagedEvltns = paged.solution(statement);
        binder.reset();
        binder.add(pagedEvltns);
        string pagedSolutions = binder.solutions();
        size_t runs = 0;
        for (const Qpage& p : paged.pages())
            runs += size_t(1) << p.nodesNo;
        out << " in " << paged.pages().size()
            << " page(s) of no more than " << maxSuperposed
            << " qubits in superposition, i.e. " << runs
            << " runs, joined in " << paged.join().peak()
            << " evaluations at most:" << endl << pagedSolutions;

        // the solutions are sets: the pages can find them in another order
        out << " same solutions: "
            << (lines(wholeSolutions) == lines(pagedSolutions) ? "yes" : "NO")
            << endl;
    }
    // REVIEW_END
};

namespace dann5test
{
    // Splitting a statement into pages
    class SplitUTest : public UTestSection
    {
    public:
        virtual string title() const { return "Paging a statement"; };
        virtual void operator()(ostream& out);
    };

    // Solving a statement page by page gives the same solutions
    class PagedSolvingUTest : public UTestSection
    {
    public:
        virtual string title() const
                            { return "Paged solving vs. the whole statement"; };
        virtual void operator()(ostream& out);
    };

    // Joining the solutions of the pages
    class JoinUTest : public UTestSection
    {
    public:
        virtual string title() const { return "Joining the pages"; };
        virtual void operator()(ostream& out);
    };

    // The paged solver, and what a page size costs
    class PageSolverUTest : public UTestSection
    {
    public:
        virtual string title() const { return "The paged solver"; };
        virtual void operator()(ostream& out);
    };

    // What a page is made of: a cell, or a single QUBO table
    class GranularityUTest : public UTestSection
    {
    public:
        virtual string title() const { return "What a page is made of"; };
        virtual void operator()(ostream& out);
    };

    // REVIEW_START: circuit paging
    // Splitting a statement into circuit pages
    class CircuitSplitUTest : public UTestSection
    {
    public:
        virtual string title() const { return "Paging a circuit"; };
        virtual void operator()(ostream& out);
    };

    // Solving a circuit page by page gives the same solutions
    class CircuitPagedSolvingUTest : public UTestSection
    {
    public:
        virtual string title() const
                        { return "Paged circuit solving vs. the whole circuit"; };
        virtual void operator()(ostream& out);
    };
    // REVIEW_END

    // What paging cannot do
    class PagingLimitsUTest : public UTestSection
    {
    public:
        virtual string title() const { return "Paging: limits"; };
        virtual void operator()(ostream& out);
    };
};

void SplitUTest::operator()(ostream& out)
{
    out << "A page is a set of whole atoms. An atom is a Q cell operation with"
        << endl << "the QUBO tables of its nested operations: the smallest part"
        << endl << "of a statement that still has a meaning on its own." << endl
        << endl;

    Qop::ResetIds();
    {
        Qwhole a(2, "a"), b(2, "b"), p("p", 6);
        Qassign<Qwhole> product = p = a * b;
        out << "A small product, which still fits one page of 10 nodes:" << endl;
        showPages(out, product, 10);
    }
    out << endl;
    Qop::ResetIds();
    {
        Qwhole a(4, "a"), b(4, "b"), p("p", 143);
        Qassign<Qwhole> product = p = a * b;
        out << "The same product of 4 Q bit factors, split into pages of 16:"
            << endl;
        showPages(out, product, 16);
        out << " The atoms of a product are the columns of a long"
            << endl << " multiplication: column k adds k+1 partial products and"
            << endl << " the carries of the column before it, which is 6k+1"
            << endl << " nodes. A column of a product of wider factors is a"
            << endl << " bigger atom, so the pages of a big product cannot be"
            << endl << " small while an atom is a whole column." << endl;
    }
    out << endl;
    Qop::ResetIds();
    {
        Qwhole x(3, "x"), y(3, "y"), z(4, "z");
        Qassign<Qwhole> sum = z = x + y;
        out << "A sum, where every atom is one Q bit of the addition:" << endl;
        showPages(out, sum, 6);
    }
}

void PagedSolvingUTest::operator()(ostream& out)
{
    out << "A page is solved on its own, and the solutions of the pages are"
        << endl << "joined: two solutions join when they give the same value to"
        << endl << "every node their pages share. Here both ways of solving use"
        << endl << "D5ElimSolver, so the sections compare the two ways of"
        << endl << "solving and not two solvers." << endl << endl;

    Qop::ResetIds();
    {
        Qwhole x(2, "x"), y(2, "y"), z(3, "z");
        Qassign<Qwhole> sum = z = x + y;
        Qbinder binder; binder = x, y, z;
        compare(out, sum, binder, 6);
    }
    out << endl;
    Qop::ResetIds();
    {
        Qwhole a(2, "a"), b(2, "b"), p("p", 6);
        Qassign<Qwhole> product = p = a * b;
        Qbinder binder; binder = a, b;
        out << "The factors of 6:" << endl;
        compare(out, product, binder, 7);
    }
    out << endl;
    Qop::ResetIds();
    {
        Qwhole a(4, "a"), b(4, "b"), p("p", 143);
        Qassign<Qwhole> product = p = a * b;
        Qbinder binder; binder = a, b;
        out << "The factors of 143, in pages of no more than 16 nodes, while"
            << endl << "the whole statement has 40:" << endl;
        compare(out, product, binder, 16);
    }
    out << endl;
    Qop::ResetIds();
    {
        Qwhole a(3, "a"), b(3, "b"), p("p", 15);
        Qblock factors;
        factors << (p == a * b) << (a > Qwhole::_1) << (b > Qwhole::_1);
        Qbinder binder; binder = a, b;
        out << "A block of statements, where the pages of every statement"
            << endl << "follow the pages of the statement before it:" << endl;
        compare(out, factors, binder, 12);
    }
}

void JoinUTest::operator()(ostream& out)
{
    out << "Qjoin joins the evaluations of the pages. Two evaluations join"
        << endl << "when they give the same value to every node their pages"
        << endl << "share, and the joined energy is the sum of their energies."
        << endl << endl;

    Qop::ResetIds();
    {
        Qwhole a(4, "a"), b(4, "b"), p("p", 143);
        Qassign<Qwhole> product = p = a * b;
        QuboCompiler wholeCompiler;
        product.compile(wholeCompiler);
        QubosCompiler compiler(16);
        product.compile(compiler);
        out << product.toString() << endl;

        // the order of the pages decides what the join costs
        vector<size_t> ordered = Qjoin::order(compiler.pagesNodes());
        out << " the order to join the pages in:";
        for (auto at : ordered) out << " " << at;
        out << endl;

        Qjoin join;
        solvePages(compiler.qubos(), join, ordered);
        out << " joined " << join.pages() << " pages into "
            << join.evaluations().size() << " solution(s), "
            << join.peak() << " evaluations at most, energy "
            << join.energy() << endl;
        out << " the whole statement's valid energy is "
            << wholeCompiler.validEnergy()
            << ", i.e. the sum of the energies of the pages" << endl;

        // the pages in the order they were compiled in
        vector<size_t> asCompiled;
        for (size_t at = 0; at < compiler.qubos().size(); at++)
            asCompiled.push_back(at);
        Qjoin asIs;
        solvePages(compiler.qubos(), asIs, asCompiled);
        out << " in the order the pages were compiled in: "
            << asIs.evaluations().size() << " solution(s), " << asIs.peak()
            << " evaluations at most" << endl;

        // a limit on the join drops the evaluations of a higher energy
        Qjoin limited(2);
        solvePages(compiler.qubos(), limited, ordered);
        out << " with no more than " << limited.limit()
            << " evaluations per join: " << limited.evaluations().size()
            << " solution(s), overflowed: "
            << (limited.overflowed() ? "yes" : "no")
            << " (a solution can be missing)" << endl;
    }
    out << endl;
    Qop::ResetIds();
    {
        Qwhole a(2, "a"), b(2, "b"), p("p", 7);
        Qassign<Qwhole> product = p = a * b;
        out << product.toString() << endl;
        QubosCompiler compiler(7);
        product.compile(compiler);
        Qjoin join;
        solvePages(compiler.qubos(), join, Qjoin::order(compiler.pagesNodes()));
        out << " 7 is a prime, so the pages have no solution in common:"
            << endl << " solved: " << (join.solved() ? "yes" : "no")
            << ", the join was empty at page " << join.emptyAt()
            << " of " << join.pages() << endl
            << " the best the pages before it could do is "
            << join.compromise().size() << " evaluation(s)" << endl;
    }
}

void PageSolverUTest::operator()(ostream& out)
{
    out << "A page solver orchestrates: it splits a statement, has each page"
        << endl << "solved by the solver it was given, and joins the solutions."
        << endl << "The page solver says how big a page may be, through its"
        << endl << "capacity(), and a capacity given to the paged solver can"
        << endl << "only make the pages smaller." << endl << endl;

    out << "What limits a page solver is not the same thing for each of them:"
        << endl
        << " - an exhaustive solver runs 2^nodes times, so its capacity is the"
        << endl << "   nodes that fit into its time budget;" << endl
        << " - an elimination solver is limited by its elimination width, so"
        << endl << "   its capacity is a node count its pages stay inside;"
        << endl
        << " - a quantum processor is limited by the qubits its topology can"
        << endl << "   embed, so it answers fits() by embedding the page."
        << endl << endl;

    // the time budget of an exhaustive search, measured on the machine that
    // generated the baseline; a faster machine solves more nodes in the time
    out << "The nodes an exhaustive search gets through, by time budget:"
        << endl;
    for (double seconds : { 1.0, 5.0, 15.0, 60.0 })
        out << "  " << seconds << " s: " << D5QuboSolver::NodesFor(seconds)
            << " nodes" << endl;
    out << endl;

    Qop::ResetIds();
    {
        Qwhole a(6, "a"), b(6, "b"), p("p", 3233);
        Qassign<Qwhole> product = p = a * b;
        out << product.toString() << endl;
        D5ElimSolver::Sp pageSolver = make_shared<D5ElimSolver>();
        QuboPageSolver solver(pageSolver, 24);
        Qevaluations evltns = solver.solution(product);
        Qbinder binder; binder = a, b;
        binder.add(evltns);
        out << " pages of no more than 24 nodes, solved by the elimination"
            << endl << " solver, whose own capacity is "
            << pageSolver->capacity() << " nodes:" << endl;
        for (auto& page : solver.pages())
            out << "  " << page.nodesNo << " nodes, " << page.evaluationsNo
                << " evaluation(s), " << page.report << endl;
        out << " valid: " << (solver.valid() ? "yes" : "no")
            << ", the biggest join was " << solver.join().peak()
            << " evaluation(s)" << endl << binder.solutions();
    }
    out << endl;

    // what a page size costs: the pages are cheaper to solve the smaller they
    // are, while the join grows with the nodes the pages share
    out << "What a page size costs for 899 = a * b, 65 nodes as a whole. The"
        << endl << "pages get cheaper as they get smaller, while the join"
        << endl << "grows with the"
        << endl << "nodes that the pages share, so the best page size is the"
        << endl << "smallest one whose joins still fit:" << endl;
    out << " capacity  pages  biggest  peak join  valid" << endl;
    for (size_t capacity : { 16, 24, 32, 48, 65 })
    {
        Qop::ResetIds();
        Qwhole a(5, "a"), b(5, "b"), p("p", 899);
        Qassign<Qwhole> product = p = a * b;
        QuboPageSolver solver(make_shared<D5ElimSolver>(), capacity);
        solver.solution(product);
        out << "  " << capacity << "\t    " << solver.pages().size()
            << "\t   " << (solver.pages().empty() ? 0
                           : max_element(solver.pages().begin(),
                                solver.pages().end(),
                                [](const Qpage& l, const Qpage& r)
                                    { return l.nodesNo < r.nodesNo; })->nodesNo)
            << "\t     " << solver.join().peak()
            << "\t    " << (solver.valid() ? "yes" : "no") << endl;
    }
    out << " (times are left out, as they differ from machine to machine)"
        << endl;
    out << endl;

    Qop::ResetIds();
    {
        Qwhole a(2, "a"), b(2, "b"), p("p", 7);
        Qassign<Qwhole> product = p = a * b;
        out << product.toString() << endl;
        QuboPageSolver solver(make_shared<D5ElimSolver>(), 7);
        solver.solution(product);
        out << " 7 is a prime: " << solver.report() << endl
            << " valid: " << (solver.valid() ? "yes" : "no") << endl;
        // REVIEW_START: durations out of the report
        cout << "      7 is a prime: " << solver.timing() << endl;
        // REVIEW_END
    }
}

void GranularityUTest::operator()(ostream& out)
{
    out << "An atom is the smallest part of a statement that still has a"
        << endl << "meaning, and a page is a set of whole atoms. What an atom"
        << endl << "is, is the compiler's granularity:" << endl
        << " - a cell of the statement, e.g. a column of a product, which"
        << endl << "   adds k+1 partial products and the carries before it,"
        << endl << "   i.e. 6k+1 nodes, so it grows with the operands' width;"
        << endl << " - a single QUBO table, i.e. one primitive operation,"
        << endl << "   which is a handful of nodes whatever that width is."
        << endl << endl
        << "The nodes between the nested operations of a cell are named, so"
        << endl << "the tables share them the way the cells share their"
        << endl << "carries, and the pages join on them either way." << endl
        << endl;

    out << "The factors of a product, paged into no more than 16 nodes:"
        << endl
        << " bits  whole     by cell: atom pages  by table: atom pages" << endl;
    unsigned long products[] = { 6, 15, 143, 899, 3233, 16637 };
    for (size_t bits = 2; bits <= 7; bits++)
    {
        Qop::ResetIds();
        Qwhole a(bits, "a"), b(bits, "b"), p("p", products[bits - 2]);
        Qassign<Qwhole> product = p = a * b;
        QuboCompiler wholeCompiler;
        product.compile(wholeCompiler);
        QuboAnalyzer whole(wholeCompiler.qubo());
        out << "  " << bits << "\t " << whole.nodesNo() << "\t";
        for (auto granularity : { QubosCompiler::cCell, QubosCompiler::cTable })
        {
            Qop::ResetIds();
            Qwhole x(bits, "a"), y(bits, "b"), q("p", products[bits - 2]);
            Qassign<Qwhole> again = q = x * y;
            QubosCompiler compiler(16, granularity);
            again.compile(compiler);
            out << "\t   " << compiler.largestAtom()
                << "    " << compiler.qubos().size();
        }
        out << endl;
    }
    out << " A cell's atom grows as 6 * bits - 5, while a table's atom stays"
        << endl << " at 5 nodes: a page of tables is as small for a product of"
        << endl << " 1024 bit factors as for one of 2 bit factors, which a"
        << endl << " page of cells can never be." << endl << endl;

    out << "Both page the same statement into the same solutions:" << endl;
    for (auto granularity : { QubosCompiler::cCell, QubosCompiler::cTable })
    {
        Qop::ResetIds();
        Qwhole a(5, "a"), b(5, "b"), p("p", 899);
        Qassign<Qwhole> product = p = a * b;
        QuboPageSolver solver(make_shared<D5ElimSolver>(), 16, granularity);
        Qevaluations evltns = solver.solution(product);
        Qbinder binder; binder = a, b;
        binder.add(evltns);
        size_t biggest = 0;
        for (auto& page : solver.pages())
            if (page.nodesNo > biggest) biggest = page.nodesNo;
        out << " by " << (granularity == QubosCompiler::cCell ? "cell:  "
                                                              : "table: ")
            << solver.pages().size() << " page(s), the biggest of " << biggest
            << " nodes, joined in " << solver.join().peak()
            << " evaluation(s), valid: " << (solver.valid() ? "yes" : "no")
            << endl << binder.solutions();
    }
    out << " Paging by table keeps every page small, so what a page costs no"
        << endl << " longer grows with the statement; what grows instead is"
        << endl << " the join, which is the real wall for a big problem."
        << endl;
}

void PagingLimitsUTest::operator()(ostream& out)
{
    Qop::ResetIds();
    {
        Qwhole a(4, "a"), b(4, "b"), p("p", 143);
        Qassign<Qwhole> product = p = a * b;
        out << "A maximum below the biggest atom cannot be kept: an atom is"
            << endl << "never split, so it is a page of its own." << endl;
        showPages(out, product, 4);
    }
    out << endl;
    Qop::ResetIds();
    {
        Qwhole a(6, "a"), b(6, "b"), p("p", 3233);
        Qassign<Qwhole> product = p = a * b;
        out << "A page solver that cannot take even the biggest atom of a"
            << endl << "statement is told so, rather than left to report that"
            << endl << "the statement has no solution:" << endl
            << product.toString() << endl;
        D5QuboSolver::Sp pageSolver = make_shared<D5QuboSolver>(true);
        pageSolver->timeBudget(1);
        out << " an exhaustive search of a page in 1 s takes "
            << pageSolver->capacity() << " nodes" << endl;
        try
        {
            QuboPageSolver solver(pageSolver);
            solver.solution(product);
            out << " ERROR: the statement was paged" << endl;
        }
        catch (const logic_error& refused)
        {
            out << " " << refused.what() << endl;
        }
    }
    out << endl;
    Qop::ResetIds();
    {
        Qbit a("a"), b("b"), r("r");
        Qassign<Qbit> andOp = r = a & b;
        out << "A statement of single Q bits is one atom, so it is one page:"
            << endl;
        showPages(out, andOp, 10);
    }
    out << endl;
    Qop::ResetIds();
    {
        Qwhole x(2, "x"), y(2, "y");
        Qexpr<Qwhole> comparison = x < y;
        out << "An expression is paged like an assignment:" << endl;
        showPages(out, comparison, 6);
    }
}

// REVIEW_START: circuit paging
void CircuitSplitUTest::operator()(ostream& out)
{
    out << "A dann5 circuit is paged the same way a QUBO is, but a page is"
        << endl << "measured by the qubits it puts in superposition: a circuit"
        << endl << "of k of them is run 2^k times, whatever else is in it."
        << endl << "A page's qubits in superposition are its own free inputs"
        << endl << "and the variables it shares with the pages before it,"
        << endl << "which it takes as free inputs of its own." << endl
        << endl << "A page is compiled by one CircuitCompiler, which is given"
        << endl << "the page's cells one after another: a circuit is an"
        << endl << "ordered list of instructions on its own qubit registers,"
        << endl << "so the circuits of two cells cannot be added together the"
        << endl << "way the QUBOs of two cells can, and a cell is the only"
        << endl << "granularity a circuit has." << endl << endl;

    Qop::ResetIds();
    {
        Qbit a("a"), b("b"), r("r");
        Qassign<Qbit> andOp = r = a & b;
        out << "A single Q bit operation is one atom, i.e. one page:" << endl;
        showCircuitPages(out, andOp, 4);
    }
    out << endl;
    Qop::ResetIds();
    {
        Qwhole x(3, "x"), y(3, "y"), z(4, "z");
        Qassign<Qwhole> sum = z = x + y;
        out << "A sum, where every atom is one Q bit of the addition:" << endl;
        showCircuitPages(out, sum, 4);
    }
    out << endl;
    Qop::ResetIds();
    {
        Qwhole a(3, "a"), b(3, "b"), p("p", 21);
        Qassign<Qwhole> product = p = a * b;
        out << "A product, whose atoms are the columns of a long"
            << endl << "multiplication:" << endl;
        showCircuitPages(out, product, 5);
    }
}

void CircuitPagedSolvingUTest::operator()(ostream& out)
{
    out << "A circuit page is run on its own, and the runs of the pages that"
        << endl << "satisfy their part of the statement are joined: two of"
        << endl << "them join when they give the same value to every variable"
        << endl << "their pages share. A page's helper qubits are left out of"
        << endl << "the join: the compiler numbers them as the circuit it"
        << endl << "builds counts them, so the same name means different"
        << endl << "qubits in two pages." << endl
        << endl << "Here both ways of solving use CircuitSolver, so the"
        << endl << "section compares the two ways of solving and not two"
        << endl << "solvers. Paging trades one run of 2^k for a few runs of"
        << endl << "2^(a page's qubits in superposition), which is what a"
        << endl << "quantum processor of a limited number of qubits needs."
        << endl << endl;

    Qop::ResetIds();
    {
        Qwhole x(2, "x"), y(2, "y"), z(3, "z");
        Qassign<Qwhole> sum = z = x + y;
        Qbinder binder; binder = x, y, z;
        compareCircuits(out, sum, binder, 3);
    }
    out << endl;
    Qop::ResetIds();
    {
        Qwhole a(2, "a"), b(2, "b"), p("p", 6);
        Qassign<Qwhole> product = p = a * b;
        Qbinder binder; binder = a, b;
        out << "The factors of 6:" << endl;
        compareCircuits(out, product, binder, 4);
    }
    out << endl;
    Qop::ResetIds();
    {
        Qwhole a(3, "a"), b(3, "b"), p("p", 21);
        Qassign<Qwhole> product = p = a * b;
        Qbinder binder; binder = a, b;
        out << "The factors of 21:" << endl;
        compareCircuits(out, product, binder, 5);
    }
    out << endl;
    Qop::ResetIds();
    {
        Qwhole a(2, "a"), b(2, "b"), p("p", 6);
        Qassign<Qwhole> product = p = a * b;
        CircuitPageSolver solver(
            D5circuitSolver::Sp(new CircuitSolver(false)), 4);
        solver.solution(product);
        out << "What the page solver reports:" << endl << solver.report();
        // REVIEW_START: durations out of the report
        cout << "      the page solver: " << solver.timing() << endl;
        // REVIEW_END
    }
}
// REVIEW_END

UTestPaging::UTestPaging()
{
    add(make_shared<SplitUTest>());
    add(make_shared<PagedSolvingUTest>());
    add(make_shared<JoinUTest>());
    add(make_shared<PageSolverUTest>());
    add(make_shared<GranularityUTest>());
    // REVIEW_START: circuit paging
    add(make_shared<CircuitSplitUTest>());
    add(make_shared<CircuitPagedSolvingUTest>());
    // REVIEW_END
    add(make_shared<PagingLimitsUTest>());
}
// REVIEW_END
