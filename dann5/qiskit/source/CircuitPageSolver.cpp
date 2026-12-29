//
//  CircuitPageSolver.cpp
//  d5q
//
//  Created by Nebojsa Vojinovic on 2026-12-29.
//

#include <CircuitPageSolver.h>

#include <CircuitSolver.h>

#include <stdexcept>

using namespace dann5;
using namespace dann5::qiskit;

/**** dann5 circuit page solver ****/
CircuitPageSolver::CircuitPageSolver(D5circuitSolver::Sp pageSolver,
                                     size_t capacity)
    : PageSolver(), mpSolver(pageSolver), mCapacity(capacity)
{
    if (mpSolver == nullptr)
        throw logic_error("ERROR @CircuitPageSolver: a page solver needs the"
                          " solver of its pages!");
    if (quantumSolver() == nullptr)
        throw logic_error("ERROR @CircuitPageSolver: the solver of the pages"
                          " has to be a quantum solver, too, as its capacity"
                          " says how big a page may be!");
}

CircuitPageSolver::~CircuitPageSolver()
{
}

Qsolver* CircuitPageSolver::quantumSolver() const
{   // every solver of dann5 circuits is a quantum solver, too, but
    // D5circuitSolver is an interface of its own, so that a page solver is
    // not one of them
    return dynamic_cast<Qsolver*>(mpSolver.get());
}

const D5circuit& CircuitPageSolver::circuit(size_t at) const
{
    const D5circuit* pCircuit = dynamic_cast<const D5circuit*>(
                                                        mCircuits[at].get());
    if (pCircuit == nullptr)
        throw logic_error("ERROR @CircuitPageSolver: page "
                          + to_string(at) + " is not a dann5 circuit!");
    return *pCircuit;
}

size_t CircuitPageSolver::pageCapacity() const
{   // the solver of the pages decides how big a page may be, unless this
    // solver was given a smaller capacity
    size_t capacity = quantumSolver()->capacity();
    return mCapacity < capacity ? mCapacity : capacity;
}

Qevaluations CircuitPageSolver::solution(const D5circuit& circuit)
{   // a circuit has no cells to split into pages: compile a statement to
    // page it
    return mpSolver->solution(circuit);
}

size_t CircuitPageSolver::page(const Qstatement& statement, size_t capacity)
{
    CircuitsCompiler compiler(capacity);
    statement.compile(compiler);
    mCircuits = compiler.circuits();
    mPagesNodes = compiler.pagesNodes();
    mLargestAtom = compiler.largestAtom();
    return mCircuits.size();
}

vector<size_t> CircuitPageSolver::order() const
{
    return Qjoin::order(mPagesNodes);
}

size_t CircuitPageSolver::pageNodesNo(size_t at) const
{   // a page is run once per value of its qubits in superposition, so they
    // and not all of its qubits are what the page costs
    return circuit(at).superposedNo();
}

size_t CircuitPageSolver::pageBranchesNo(size_t at) const
{
    return circuit(at).instructions().size();
}

bool CircuitPageSolver::pageFits(size_t at) const
{
    return quantumSolver()->fits(pageNodesNo(at));
}

Qevaluations CircuitPageSolver::pageSolution(size_t at)
{
    Qevaluations evaluations = mpSolver->solution(circuit(at));
    // a helper qubit is numbered as the page it is in counts its helpers,
    // so the same name means different qubits in two pages: the pages join
    // on the statement's variables
    for (Qevaluation& evaluation : evaluations)
    {
        Qsample& sample = evaluation.sample();
        for (auto at = sample.begin(); at != sample.end(); )
            if (D5circuit::IsHelper(at->first))
                at = sample.erase(at);
            else
                at++;
    }
    return evaluations;
}

string CircuitPageSolver::pageReport() const
{
    return quantumSolver()->report();
}
