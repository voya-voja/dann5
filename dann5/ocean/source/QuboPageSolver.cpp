//
//  QuboPageSolver.cpp
//  d5o
//
//  Created by Nebojsa Vojinovic on 2026-12-29.
//

#include <QuboPageSolver.h>

#include <QuboAnalyzer.h>

#include <stdexcept>

using namespace dann5;
using namespace dann5::ocean;

/**** QUBO page solver ****/
QuboPageSolver::QuboPageSolver(QuboSolver::Sp pageSolver, size_t capacity,
                               QubosCompiler::Granularity granularity)
    : PageSolver(), mpSolver(pageSolver), mCapacity(capacity),
      mGranularity(granularity)
{
    if (mpSolver == nullptr)
        throw logic_error("ERROR @QuboPageSolver: a page solver needs the"
                          " solver of its pages!");
    if (quantumSolver() == nullptr)
        throw logic_error("ERROR @QuboPageSolver: the solver of the pages has"
                          " to be a quantum solver, too, as its capacity says"
                          " how big a page may be!");
}

QuboPageSolver::~QuboPageSolver()
{
}

Qsolver* QuboPageSolver::quantumSolver() const
{   // every solver of QUBOs is a quantum solver, too, but QuboSolver is an
    // interface of its own, so that a page solver is not one of them
    return dynamic_cast<Qsolver*>(mpSolver.get());
}

size_t QuboPageSolver::pageCapacity() const
{   // the solver of the pages decides how big a page may be, unless this
    // solver was given a smaller capacity
    size_t capacity = quantumSolver()->capacity();
    return mCapacity < capacity ? mCapacity : capacity;
}

Qevaluations QuboPageSolver::solution(const Qubo& qubo)
{   // a QUBO has no cells to split into pages: compile a statement to page it
    return mpSolver->solution(qubo);
}

size_t QuboPageSolver::page(const Qstatement& statement, size_t capacity)
{
    QubosCompiler compiler(capacity, mGranularity);
    statement.compile(compiler);
    mQubos = compiler.qubos();
    mPagesNodes = compiler.pagesNodes();
    mLargestAtom = compiler.largestAtom();
    return mQubos.size();
}

vector<size_t> QuboPageSolver::order() const
{
    return Qjoin::order(mPagesNodes);
}

size_t QuboPageSolver::pageNodesNo(size_t at) const
{
    QuboAnalyzer analyzer(mQubos[at]);
    return analyzer.nodesNo();
}

size_t QuboPageSolver::pageBranchesNo(size_t at) const
{
    QuboAnalyzer analyzer(mQubos[at]);
    return analyzer.branchesNo();
}

bool QuboPageSolver::pageFits(size_t at) const
{
    return quantumSolver()->fits(pageNodesNo(at));
}

Qevaluations QuboPageSolver::pageSolution(size_t at)
{
    return mpSolver->solution(mQubos[at]);
}

string QuboPageSolver::pageReport() const
{
    return quantumSolver()->report();
}
