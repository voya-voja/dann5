//
//  CircuitSolver.h
//  d5q
//
// REVIEW_START: local circuit solver (new file)
// A local solver of dann5 circuits (D5circuit). dann5 compiles a quantum
// statement into a dann5 circuit (CircuitCompiler); QiskitSolver translates
// that circuit into a Qiskit circuit and runs it on a Qiskit simulator or
// backend. CircuitSolver runs the dann5 circuit itself, on this computer.
//
// The gates of a dann5 circuit are h, x, cx, ccx, swap, reset and measure.
// Every h acts on a qubit before any other gate touches it: it puts an input
// in superposition (D5circuit::initialize()). All the other gates are
// classical: x, cx, ccx and swap are reversible (permutations of the basis
// states) and reset sets a qubit to 0. So the circuit's state is an equal
// superposition of 2^k classical runs, one for each value of its k qubits in
// superposition, and measuring it gives each run's result with probability
// 1/2^k. CircuitSolver executes these 2^k runs: the results are exact and
// complete (a simulator's limited number of shots can miss some), and come
// in the same order every time.
//
// REVIEW_START: comparisons with check bits
// A statement is a set of relations (==, <, a value assigned to a variable
// that already has one, ...). The circuit computes a check bit for each, and
// solve() keeps only the runs whose check bits are all 1: the runs that
// satisfy the statement. valid() is false when no run does.
// REVIEW_END
//
// A circuit with an h after another gate on the same qubit needs interference
// (e.g. h; h on a qubit always measures 0), which classical runs can't show:
// CircuitSolver throws logic_error for it. A future StatevectorSolver, derived
// from CircuitSolver, would override solve() for such circuits.

#ifndef CircuitSolver_h
#define CircuitSolver_h

#include <pybind11/pybind11.h>

#include <Qsolver.h>
#include <Circuits.h>
#include <D5circuitSolver.h>   // REVIEW: circuit paging

#include <vector>

namespace dann5 {
    namespace qiskit {
        // A local solver of dann5 circuits, and the superclass of the
        // solvers that run dann5 circuits elsewhere (QiskitSolver)
        // REVIEW_START: circuit paging
        // D5circuitSolver is the interface of everything that solves a dann5
        // circuit, so that a circuit page solver can be given any of them as
        // the solver of its pages without being one of them itself.
        //class CircuitSolver : public Qsolver
        class CircuitSolver : public Qsolver, public D5circuitSolver
        // REVIEW_END
        {
        public:
            // a shared pointer to a circuit solver
            typedef shared_ptr<CircuitSolver> Sp;

            // How solve() reports the results of the 2^k runs:
            //  cDistinct (default): each distinct result once, in the order
            //            first found, like the counts of a Qiskit simulator;
            //  cAll:     one evaluation per run (all 2^k, a truth table), in
            //            the order of the inputs' values.
            // REVIEW: both report only the runs that satisfy the statement
            // (see passed())
            enum Mode {
                cDistinct,
                cAll
            };

            // The largest number of qubits in superposition solve() runs:
            // 2^30 classical runs
            static const size_t cMaxSuperposed = 30;

            // REVIEW_START: circuit paging
            // A circuit of k qubits in superposition is run 2^k times, so
            // what limits this solver is the time a circuit takes, and its
            // capacity is the qubits in superposition that fit into its time
            // budget.
            //
            // Measured, r = a + b of growing width: 2^18 runs of a 205-gate
            // circuit take about 1.9 s, 2^20 of a 228-gate one about 9.6 s
            // and 2^22 of a 251-gate one about 41 s, i.e. every qubit in
            // superposition doubles the time. So
            //      qubits = cBudgetQubits + log2(seconds / cBudgetSeconds)
            // The constants are a measurement, not a law: a machine twice as
            // fast gets one qubit more into the same time. The "Capacity"
            // section of the paging unit test prints this machine's curve,
            // so that they can be measured again.
            constexpr static const size_t cBudgetQubits = 20;
            constexpr static const double cBudgetSeconds = 10;

            // The qubits in superposition this solver gets through in the
            // given time, at most cMaxSuperposed
            static size_t QubitsFor(double seconds);

            // The time budget of a circuit, in seconds; 15 s by default
            double timeBudget() const { return mTimeBudget; };
            void timeBudget(double seconds)
                        { mTimeBudget = seconds; mCapacity = cNoLimit; };

            // The biggest circuit this solver takes, in qubits in
            // superposition (D5circuit::superposedNo()): the qubits of its
            // time budget, unless a capacity was set
            virtual size_t capacity() const;
            void capacity(size_t qubitsNo) { mCapacity = qubitsNo; };

            // Reports the runs of the last local solve() and how many of
            // them satisfied the statement
            virtual string report() const;
            // REVIEW_END

            // Default constructor. The lowest flag is kept for QiskitSolver:
            // a solver that returns energies can return only the lowest.
            CircuitSolver(bool lowest = true);

            // destructor
            virtual ~CircuitSolver();

            // Compiles a quantum statement into a dann5 circuit, solves it
            // and returns its quantum evaluations.
            virtual Qevaluations solution(const Qstatement&);

            // Solves a given dann5 circuit and returns its quantum
            // evaluations.
            virtual Qevaluations solution(const D5circuit&);

            // Returns quantum evaluations
            const Qevaluations& solution() const { return mSolution; };

            // Sets quantum evaluations
            void solution(const Qevaluations& solution) { mSolution = solution; };

            // returns a circuit being solved
            const D5circuit& circuit() const { return mCircuit; };

            // Returns and sets how solve() reports the results of the runs
            Mode mode() const { return mMode; };
            void mode(Mode md) { mMode = md; };

            // For each evaluation of solution(), the number of runs with the
            // same result; its probability is counts()[at] / runs(). Filled
            // by the local solve() only.
            const vector<size_t>& counts() const { return mCounts; };

            // The number of runs of the last local solve(): 2^k for k qubits
            // in superposition
            size_t runs() const { return mRuns; };

            // REVIEW_START: comparisons with check bits
            // The number of runs of the last local solve() whose check bits
            // were all 1, i.e. that satisfy the statement
            size_t passed() const { return mPassed; };

            // Returns false when no run of the last local solve() satisfied
            // the statement
            virtual bool valid() const { return mPassed > 0; };
            // REVIEW_END

            // Resets evaluated solutions, counts and the corresponding circuit
            virtual void reset();

            // Runs the circuit's 2^k classical runs and sets solution() and
            // counts(). Throws logic_error for a circuit without measure
            // instructions, a gate it doesn't know, an h after another gate
            // on the same qubit, or more than cMaxSuperposed qubits in
            // superposition. Subclasses override it to solve the circuit in
            // another way.
            virtual void solve();

        protected:
            // returns the lowest energy flag
            bool lowest() const { return mLowest; };

        private:
            bool            mLowest;    // Return only evaluations with minimal energy
            Mode            mMode;      // How solve() reports the runs
            Qevaluations    mSolution;  // Solution evaluations
            vector<size_t>  mCounts;    // runs per evaluation of mSolution
            size_t          mRuns;      // runs of the last local solve()
            size_t          mPassed;    // runs whose check bits were all 1
            D5circuit       mCircuit;   // the circuit being solved
            // REVIEW_START: circuit paging
            double          mTimeBudget = 15;     // seconds per circuit
            size_t          mCapacity = cNoLimit; // set, or from the budget
            // REVIEW_END
        };
    };
};

#endif /* CircuitSolver_h */
// REVIEW_END
