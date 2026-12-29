//
//  CircuitSolver.cpp
//  d5q
//
// REVIEW_START: local circuit solver (new file)

#include <CircuitSolver.h>

#include <Qstatement.h>
#include <CircuitCompiler.h>

#include <cmath>    // REVIEW: circuit paging
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

using namespace dann5;
using namespace dann5::qiskit;

namespace
{
    // A qubit of a dann5 circuit, by its register name and position
    typedef pair<string, size_t> QubitKey;

    QubitKey key(const Qubit& qubit)
    {
        return QubitKey(qubit.first.second, qubit.second);
    }

    // The name of a measured qubit in a sample: its register name, which is
    // the name of the dann5 Q cell, e.g. x0 or _&4. A register with more than
    // one qubit adds the position, e.g. r[1].
    string sampleName(const Qubit& qubit)
    {
        if (qubit.first.first <= 1)
            return qubit.first.second;
        return qubit.first.second + "[" + to_string(qubit.second) + "]";
    }

    // One gate of the circuit, with its qubits as indexes into the state
    struct Gate
    {
        enum Kind { cX, cCx, cCcx, cSwap, cReset, cMeasure };
        Kind            kind;
        vector<size_t>  qubits;
        string          name;   // the sample name of a measured qubit
    };
}

/**** dann5 circuit solver ****/

CircuitSolver::CircuitSolver(bool lowest)
    :mLowest(lowest), mMode(cDistinct), mRuns(0), mPassed(0)
{
}

CircuitSolver::~CircuitSolver()
{
}

// REVIEW_START: circuit paging
size_t CircuitSolver::QubitsFor(double seconds)
{
    if (seconds <= 0) return 0;
    double qubits = double(cBudgetQubits) + log2(seconds / cBudgetSeconds);
    if (qubits < 1) return 1;
    if (qubits > double(cMaxSuperposed)) return cMaxSuperposed;
    return size_t(qubits);
}

size_t CircuitSolver::capacity() const
{   // the capacity that was set, otherwise the qubits of the time budget
    if (mCapacity != cNoLimit) return mCapacity;
    return QubitsFor(mTimeBudget);
}

string CircuitSolver::report() const
{
    return to_string(mPassed) + " of " + to_string(mRuns) + " runs passed";
}
// REVIEW_END

Qevaluations CircuitSolver::solution(const Qstatement& statement)
{
    reset();
    CircuitCompiler compiler;
    statement.compile(compiler);
    mCircuit = compiler.circuit();
    solve();
    return(mSolution);
}

Qevaluations CircuitSolver::solution(const D5circuit& crct)
{
    reset();
    mCircuit = crct;
    solve();
    return(mSolution);
}

void CircuitSolver::reset()
{
    mSolution.clear();
    mCounts.clear();
    mRuns = 0;
    mPassed = 0; // REVIEW: comparisons with check bits
    mCircuit.reset();
}

void CircuitSolver::solve()
{
    mSolution.clear();
    mCounts.clear();
    mRuns = 0;
    mPassed = 0; // REVIEW: comparisons with check bits

    // index the qubits: operands first, then any other qubit an instruction
    // uses
    map<QubitKey, size_t> index;
    vector<Qubit> qubits;
    auto indexOf = [&](const Qubit& qubit) {
        QubitKey k = key(qubit);
        auto found = index.find(k);
        if (found != index.end()) return found->second;
        size_t at = qubits.size();
        index[k] = at;
        qubits.push_back(qubit);
        return at;
    };
    for (auto operand : mCircuit.operands())
        indexOf(operand.second.first);

    // translate the instructions: an h on a qubit no other gate has touched
    // makes it a free input; any other h needs interference
    const Instructions& instructions = mCircuit.instructions();
    vector<Gate> gates;
    vector<size_t> superposed;
    vector<bool> touched;
    bool measured = false;
    for (size_t at = 0; at < instructions.size(); at++)
    {
        const Instruction& instruction = instructions[at];
        const string& name = instruction.name();
        vector<size_t> args;
        for (auto qubit : instruction.qubits())
            args.push_back(indexOf(qubit));
        if (touched.size() < qubits.size())
            touched.resize(qubits.size(), false);
        auto expect = [&](size_t noQubits) {
            if (args.size() != noQubits)
                throw logic_error("ERROR @CircuitSolver: instruction #"
                    + to_string(at) + " '" + name + "' has "
                    + to_string(args.size()) + " qubits, expected "
                    + to_string(noQubits) + ".");
        };
        if (name == "h")
        {
            expect(1);
            if (touched[args[0]])
                throw logic_error("ERROR @CircuitSolver: instruction #"
                    + to_string(at) + " 'h' on qubit '"
                    + sampleName(qubits[args[0]])
                    + "' follows another gate on it; that needs interference,"
                    + " which a statevector simulation can show but the"
                    + " classical runs of CircuitSolver can't.");
            touched[args[0]] = true;
            superposed.push_back(args[0]);
            continue;
        }
        Gate gate;
        if (name == "x") { expect(1); gate.kind = Gate::cX; }
        else if (name == "cx") { expect(2); gate.kind = Gate::cCx; }
        else if (name == "ccx") { expect(3); gate.kind = Gate::cCcx; }
        else if (name == "swap") { expect(2); gate.kind = Gate::cSwap; }
        else if (name == "reset") { expect(1); gate.kind = Gate::cReset; }
        else if (name == "measure")
        {
            expect(1);
            gate.kind = Gate::cMeasure;
            gate.name = sampleName(qubits[args[0]]);
            measured = true;
        }
        else
            throw logic_error("ERROR @CircuitSolver: instruction #"
                + to_string(at) + " has an unknown gate '" + name + "'.");
        for (auto arg : args)
            touched[arg] = true;
        gate.qubits = args;
        gates.push_back(gate);
    }
    // a circuit without measure instructions has no results: report it
    // rather than guess which qubits to measure
    if (!measured)
        throw logic_error("ERROR @CircuitSolver: the circuit has no measure"
            " instructions (see D5circuit::initialize() and measure()).");

    // REVIEW_START: comparisons with check bits
    vector<size_t> checks;
    for (auto qubit : mCircuit.checks())
        checks.push_back(indexOf(qubit));
    // REVIEW_END

    size_t k = superposed.size();
    if (k > cMaxSuperposed)
        throw logic_error("ERROR @CircuitSolver: " + to_string(k)
            + " qubits in superposition would need 2^" + to_string(k)
            + " runs; the limit is 2^" + to_string(cMaxSuperposed) + ".");
    mRuns = size_t(1) << k;

    // run the circuit for every value of the qubits in superposition: bit j
    // of the run number is the value of the j-th of them
    map<Qsample, size_t> found;     // a distinct result's evaluation index
    vector<size_t> resultOf;        // cAll: each run's distinct result
    vector<Qsample> distinct;
    vector<unsigned char> state(qubits.size());
    for (size_t run = 0; run < mRuns; run++)
    {
        fill(state.begin(), state.end(), 0);
        for (size_t j = 0; j < k; j++)
            state[superposed[j]] = (run >> j) & 1;
        Qsample sample;
        for (const Gate& gate : gates)
        {
            const vector<size_t>& q = gate.qubits;
            switch (gate.kind)
            {
            case Gate::cX: state[q[0]] ^= 1; break;
            case Gate::cCx: state[q[1]] ^= state[q[0]]; break;
            case Gate::cCcx: state[q[2]] ^= (state[q[0]] & state[q[1]]); break;
            case Gate::cSwap: swap(state[q[0]], state[q[1]]); break;
            case Gate::cReset: state[q[0]] = 0; break;
            case Gate::cMeasure: sample[gate.name] = state[q[0]]; break;
            }
        }
        // REVIEW_START: comparisons with check bits
        // keep the run only if all its check bits are 1
        bool satisfied = true;
        for (size_t check : checks)
            if (state[check] != 1) satisfied = false;
        if (!satisfied) continue;
        mPassed++;
        // REVIEW_END
        auto at = found.find(sample);
        size_t result;
        if (at == found.end())
        {
            result = distinct.size();
            found[sample] = result;
            distinct.push_back(sample);
            mCounts.push_back(0);
        }
        else
            result = at->second;
        mCounts[result]++;
        if (mMode == cAll)
            resultOf.push_back(result);
    }

    // every run measures without energy; report the results by mode
    if (mMode == cDistinct)
    {
        for (const Qsample& sample : distinct)
            mSolution.push_back(Qevaluation(sample, 0));
    }
    else
    {
        vector<size_t> distinctCounts(mCounts);
        mCounts.clear();
        for (size_t result : resultOf)
        {
            mSolution.push_back(Qevaluation(distinct[result], 0));
            mCounts.push_back(distinctCounts[result]);
        }
    }
}
// REVIEW_END
