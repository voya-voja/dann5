//
//  UTestCircuit.cpp
//  d5_ta
//
// REVIEW_START: local circuit solver (new file)
// Unit tests of CircuitSolver (CircuitSolver.h), the local solver of dann5
// circuits. Every example prints its circuit or statement and its results,
// with an explanation, so the sections can be used as material for the
// Jupyter notebooks.
//
// The section "Circuit solver vs. dann5 solver" compares the circuit solver
// with the active dann5 solver on the same statements. It records the
// current state of CircuitCompiler: where the two solvers agree, and where
// the circuits don't yet express the statement (see the explanations). When
// CircuitCompiler is fixed, the baseline changes to "agree: yes".

#include "UTestCircuit.hpp"

#include <Qwhole.h>
#include <Qbit.h>
#include <Qblock.h>
#include <Qassign.h>
#include <CircuitSolver.h>
#include <CircuitCompiler.h>

#include <algorithm>
#include <sstream>
#include <stdexcept>
#include <vector>

using namespace dann5test;
using namespace dann5;
using namespace dann5::qiskit;

namespace
{
    // A qubit of a one-qubit register with the given name
    Qubit qubit(const string& name)
    {
        return Qubit(QuantumRegister(1, name), 0);
    }

    // A measure instruction of the named qubit into classical bit 'at'
    Instruction measure(const string& name, size_t at)
    {
        return Instruction("measure", { qubit(name) },
            { Clbit(ClassicalRegister(3, "cl"), at) });
    }

    // Declares the named one-qubit operands of a hand-built circuit, so
    // draw() shows them: the first ones in superposition, the last one 0
    void declare(D5circuit& circuit, const vector<string>& superposed,
                 const string& result = "")
    {
        for (const string& name : superposed)
            circuit.operands()[name] = QuOperand(qubit(name), cSuperposition);
        if (!result.empty())
            circuit.operands()[result] = QuOperand(qubit(result), 0);
    }

    // The lines of a text, sorted: two solvers agree when they list the same
    // solutions, in any order
    vector<string> sortedLines(const string& text)
    {
        vector<string> lines;
        istringstream in(text);
        string line;
        while (getline(in, line))
            if (!line.empty()) lines.push_back(line);
        sort(lines.begin(), lines.end());
        return lines;
    }

    // Solves a statement with the active dann5 solver and with the circuit
    // solver, prints both solutions and whether they agree
    template<class Statement>
    void compare(ostream& out, Statement statement)
    {
        out << statement << endl;
        string dann5Solutions = statement.solve();
        // REVIEW_START: comparisons with check bits
        // A statement without an exact solution: the dann5 solver returns a
        // best compromise, which depends on the solver, so only the validity
        // is printed and compared
        bool dann5Valid = Qsolver::Active()->valid();
        if (!dann5Valid) dann5Solutions = " no exact solution\n";
        // REVIEW_END
        statement.reset();
        CircuitSolver solver;
        statement.add(solver.solution(statement));
        string circuitSolutions = statement.solutions();
        // REVIEW_START: comparisons with check bits
        if (!solver.valid()) circuitSolutions = " no exact solution\n";
        //out << " the dann5 solver:" << endl << dann5Solutions
        //    << " the circuit solver (" << solver.runs() << " runs):" << endl
        //    << circuitSolutions << " agree: "
        //    << (sortedLines(dann5Solutions) == sortedLines(circuitSolutions)
        //        ? "yes" : "no") << endl;
        out << " the dann5 solver:" << endl << dann5Solutions
            << " the circuit solver (" << solver.passed() << " of "
            << solver.runs() << " runs pass the checks):" << endl
            << circuitSolutions << " agree: "
            << (dann5Valid == solver.valid()
                && sortedLines(dann5Solutions) == sortedLines(circuitSolutions)
                ? "yes" : "no") << endl;
        // REVIEW_END
    }

    // Prints a circuit solver's evaluations with their counts
    void showCounts(ostream& out, const CircuitSolver& solver)
    {
        const Qevaluations& evaluations = solver.solution();
        for (size_t at = 0; at < evaluations.size(); at++)
        {
            out << " ";
            for (auto node : evaluations[at].sample())
                out << node.first << " = " << int(node.second) << "  ";
            out << "count " << solver.counts()[at] << " of "
                << solver.runs() << endl;
        }
    }

    // The test sections of the circuit solver: a fixed title, no Q type
    class ClassicalRunsUTest : public UTestSection
    {
    public:
        virtual string title() const { return "Circuit solver: classical runs"; };
        virtual void operator()(ostream& out);
    };

    class CompareUTest : public UTestSection
    {
    public:
        virtual string title() const { return "Circuit solver vs. dann5 solver"; };
        virtual void operator()(ostream& out);
    };

    class LimitsUTest : public UTestSection
    {
    public:
        virtual string title() const { return "Circuit solver: limits"; };
        virtual void operator()(ostream& out);
    };
}

void ClassicalRunsUTest::operator()(ostream& out)
{
    out << "A dann5 circuit puts its inputs in superposition with h, then uses"
        << endl << "only classical gates (x, cx, ccx, swap, reset). Its state is an"
        << endl << "equal superposition of 2^k classical runs, one per value of its k"
        << endl << "inputs, and the circuit solver executes these runs." << endl
        << endl;

    D5circuit circuit;
    circuit.instructions() = {
        Instruction("h", { qubit("a") }),
        Instruction("h", { qubit("b") }),
        Instruction("ccx", { qubit("a"), qubit("b"), qubit("c") }),
        measure("c", 0) };
    declare(circuit, { "a", "b" }, "c");
    out << "c = a & b, measuring only c:" << endl << circuit.draw() << endl;
    CircuitSolver solver;
    solver.solution(circuit);
    out << "Mode distinct (the default) gives each result once, with the number"
        << endl << "of runs that gave it; its probability is count / runs:" << endl;
    showCounts(out, solver);
    out << endl;

    circuit.instructions().pop_back();
    circuit.instructions().push_back(measure("a", 0));
    circuit.instructions().push_back(measure("b", 1));
    circuit.instructions().push_back(measure("c", 2));
    solver.mode(CircuitSolver::cAll);
    solver.solution(circuit);
    out << "Mode all gives one evaluation per run, in the order of the inputs'"
        << endl << "values (a is bit 0 of the run number): the truth table of &."
        << endl;
    showCounts(out, solver);
}

void CompareUTest::operator()(ostream& out)
{
    out << "The same statements, solved by the active dann5 solver and by the"
        << endl << "circuit solver on the circuit CircuitCompiler makes of them:"
        << endl << endl;
    // REVIEW_START: comparisons with check bits
    out << "A statement is a set of relations. The circuit computes what it can"
        << endl << "and a check bit for each relation: a comparison, or a cell whose"
        << endl << "result already has a value. The circuit solver keeps the runs"
        << endl << "whose check bits are all 1." << endl << endl;
    // REVIEW_END

    // REVIEW_START: finalize the circuit when it is asked for
    // A statement of single Q bits gets its h and measure instructions now
    Qbit a("a"), b("b");
    out << "An expression computes its result into a new Q bit, _&0:" << endl;
    compare(out, a & b);
    out << endl;
    // REVIEW_END

    Qwhole x(2, "x"), y(2, "y"), s(3, "s");
    out << "An assignment computes its result, which is what a circuit does:"
        << endl;
    compare(out, s = x + y);
    out << endl;

    Qwhole x2(2, "x"), y2(2, "y"), z(2, "z");
    Qblock times;
    times << (y2 == x2) << (z = x2 * y2);
    // REVIEW_START: comparisons with check bits
    //out << "The product doesn't fit z's 2 Q bits for x = y = 2 or 3. The dann5"
    //    << endl << "solver keeps only exact products; the circuit drops the carries,"
    //    << endl << "so it also gives z = 4 mod 4 = 0 and z = 9 mod 4 = 1:" << endl;
    out << "The product doesn't fit z's 2 Q bits for x = y = 2 or 3: the carries"
        << endl << "beyond z must be 0, and their check bits keep only the exact"
        << endl << "products:" << endl;
    // REVIEW_END
    compare(out, times);
    out << endl;

    Qwhole x3(2, "x"), y3(2, "y"), three("t", 3);
    // REVIEW_START: comparisons with check bits
    //out << "Equal to a known value: the circuit computes the sum into the known"
    //    << endl << "value's Q bits (exclusive or) instead of checking it, so it gives"
    //    << endl << "all 16 inputs; the statement needs its runs filtered (or a search"
    //    << endl << "such as Grover's) to keep the 4 that sum to 3:" << endl;
    out << "Equal to a known value: a check bit per Q bit compares the sum with"
        << endl << "3, and 4 of the 16 runs pass:" << endl;
    // REVIEW_END
    compare(out, x3 + y3 == three);
    out << endl;

    Qwhole x4(2, "x"), y4(2, "y");
    // REVIEW_START: finalize the circuit when it is asked for
    //out << "A comparison of Q whole numbers: the circuit measures Q bits named"
    //    << endl << "after its internal nodes, not x0, x1, y0 and y1, so the solutions"
    //    << endl << "show U:" << endl;
    //out << "A comparison of Q whole numbers: like ==, the circuit computes it"
    //    << endl << "but doesn't require it, so it gives all 16 pairs of x and y. Each"
    //    << endl << "pair appears twice: the circuit also puts an internal carry"
    //    << endl << "(_<0c2) in superposition, and its two values give two runs:"
    //    << endl;
    // REVIEW_END
    // REVIEW_START: comparisons with check bits
    out << "A comparison of Q whole numbers: dann5 writes x < y as x = d + y with"
        << endl << "a carry that must not be 0; the checks keep the 6 pairs:" << endl;
    // REVIEW_END
    compare(out, x4 < y4);
    out << endl;

    // REVIEW_START: prime candidates p = 6f + 1 as circuits, moved from
    // d5_ta.cpp (qiskitPNs)
    out << "Prime candidates p = 6 * f + 1, written three ways:" << endl;
    {
        Qwhole prime(3, "p"), _6("_6", 6), factor(1, "f");
        out << "As an assignment, which a circuit computes:" << endl;
        compare(out, prime = _6 * factor + Qwhole::_1);
        out << endl;
    }
    {
        Qwhole prime(3, "p"), _6("_6", 6), factor(1, "f");
        // REVIEW_START: comparisons with check bits
        //out << "As an expression: the circuit computes both sides of == but"
        //    << endl << "doesn't check that they are equal:" << endl;
        out << "As an expression: both sides are computed and checked equal:"
            << endl;
        // REVIEW_END
        compare(out, prime + Qwhole::_1 == _6 * factor);
        out << endl;
    }
    {
        Qwhole prime(3, "p"), _6("_6", 6), factor(1, "f");
        Qwhole pP1(4, "pP1"), _6Tf(3, "_6Tf");
        Qassign<Qwhole> assPp1(pP1 = prime + Qwhole::_1),
                        ass6tF(_6Tf = _6 * factor);
        Qexpr<Qwhole> eqExpr = assPp1 == ass6tF;
        Qblock blckPN;
        blckPN << ass6tF << eqExpr << assPp1;
        // REVIEW_START: comparisons with check bits
        //out << "As a block of assignments and an expression: == again isn't"
        //    << endl << "checked; it computes into pP1's Q bits (exclusive or):" << endl;
        out << "As a block of assignments and an expression: pP1 is assigned,"
            << endl << "so == checks it against _6Tf:" << endl;
        // REVIEW_END
        compare(out, blckPN);
    }
    // REVIEW_END
    // REVIEW_START: comparisons with check bits
    out << endl << "Primality by unsatisfiability: p = a * b with a > 1 and b > 1 has a"
        << endl << "solution for a composite p and none for a prime:" << endl;
    {
        Qwhole a(3, "a"), b(3, "b"), p("p", 6);
        Qblock factors;
        factors << (p == a * b) << (a > Qwhole::_1) << (b > Qwhole::_1);
        compare(out, factors);
        out << endl;
    }
    {
        Qwhole a(3, "a"), b(3, "b"), p("p", 7);
        Qblock factors;
        factors << (p == a * b) << (a > Qwhole::_1) << (b > Qwhole::_1);
        compare(out, factors);
    }
    // REVIEW_END
}

void LimitsUTest::operator()(ostream& out)
{
    D5circuit circuit;
    circuit.instructions() = {
        Instruction("h", { qubit("a") }),
        Instruction("h", { qubit("a") }),
        measure("a", 0) };
    declare(circuit, { "a" });
    out << "h; h on the same qubit always measures 0, because the two paths to"
        << endl << "1 cancel (interference). Classical runs can't show that, so the"
        << endl << "circuit solver refuses it; a statevector solver would solve it:"
        << endl << circuit.draw() << endl;
    CircuitSolver solver;
    try
    {
        solver.solution(circuit);
        out << " no error" << endl;
    }
    catch (logic_error& e)
    {
        out << " " << e.what() << endl;
    }
    // REVIEW_START: finalize the circuit when it is asked for
    // A statement of single Q bits used to get no h or measure instructions
    // (the compiler's count of cells wrapped around); it now compiles into a
    // working circuit, see "Circuit solver vs. dann5 solver"
    //out << endl;
    //
    //Qbit a("a"), b("b");
    //out << "A statement of single Q bits: CircuitCompiler doesn't add the h and"
    //    << endl << "measure instructions yet (its count of Q bits to compile wraps"
    //    << endl << "around for a single Q bit), so the circuit has no results:"
    //    << endl << (a & b) << endl;
    //try
    //{
    //    solver.solution(a & b);
    //    out << " no error" << endl;
    //}
    //catch (logic_error& e)
    //{
    //    out << " " << e.what() << endl;
    //}
    // REVIEW_END
}

UTestCircuit::UTestCircuit()
{
    add(make_shared<ClassicalRunsUTest>());
    add(make_shared<CompareUTest>());
    add(make_shared<LimitsUTest>());
}
// REVIEW_END
