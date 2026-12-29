// dllmain.cpp : Defines the entry point for the DLL application.

// pybind11 ? Seamless operability between C++11 and Python
// https://pybind11.readthedocs.io/en/stable/index.html
//
#include <pybind11/pybind11.h>


#include <Circuits.h>

#include <CircuitCompiler.h>
#include <CircuitSolver.h> // REVIEW: local circuit solver
#include <QiskitSolver.h>
// REVIEW_START: circuit paging
#include <D5circuitSolver.h>
#include <CircuitPageSolver.h>
#include <PageSolver.h>
// REVIEW_END

#include <pybind11/stl.h>

using namespace dann5;
using namespace dann5::qiskit;


#define VERSION_INFO "3.0.0"

namespace py = pybind11;

#ifdef _DEBUG
PYBIND11_MODULE(d5q_d, m) {
#else
PYBIND11_MODULE(d5q, m) {
#endif

#ifdef VERSION_INFO
	m.attr("__version__") = VERSION_INFO;
#else
	m.attr("__version__") = "dev";
#endif

	m.doc() = R"pbdoc(
        d5o plugin
        -----------------------

        .. currentmodule:: d5o

        .. autosummary::
           :toctree: _generate
    )pbdoc";

	/*--- Circuits.h definitions ---*/
	py::class_<QuReg>(m, "QuReg",
		R"pbdoc(A QuantumRegister wraper.)pbdoc")

		.def(py::init<>(), 
			R"pbdoc(default constructor  creates 0 size instance
					 with an empty name)pbdoc")
		.def(py::init<size_t, const string& >(),
			R"pbdoc(Construct an instance by specifying size and name
					 of a quantum register.)pbdoc")
		.def(py::init<const QuantumRegister&>(),
			R"pbdoc(Construct an instance of a wraper for the quantum register.
					)pbdoc")

		.def("numQubits", [](QuReg& self) { return self.mNumQubits; },
			R"pbdoc(returns a size of the quantum register)pbdoc")

		.def("name", [](QuReg& self) { return self.mName; },
			R"pbdoc(returns a name of the quantum register)pbdoc")

		.def("QuantumRegister", [](QuReg& self)
			{ return QuantumRegister(self); },
			R"pbdoc(returns a QuantumRegister instance with same size and name.
					)pbdoc")

		.def("__str__", [](QuReg& self) { return string(self); })
		.def("__repr__", [](QuReg& self) { return string(self); });

	py::class_<QuantumBit>(m, "QuantumBit",
		R"pbdoc(A Qu(antum)-Bit wraper.)pbdoc")

		.def(py::init<>(), 
			R"pbdoc(default constructor creates an instance with 
					an default quantum register and position set to 0)pbdoc")
		.def(py::init<const QuReg &, size_t >(),
			R"pbdoc(Construct an instance by specifying a quantum register and 
					the position of the quantum bit within the register.)pbdoc")
		.def(py::init<const Qubit&>(),
			R"pbdoc(Construct an instance of a wraper for the quantum bit.)pbdoc")

		.def("register", [](QuantumBit& self) { return QuReg(self.mRegister); },
			R"pbdoc(returns a quantum bit register as a QuReg instance.)pbdoc")

		.def("at", [](QuantumBit& self) { return self.mAt; },
			R"pbdoc(returns a quantum bit position within the register.)pbdoc")

		.def("Qubit", [](QuantumBit& self) { return Qubit(self); },
			R"pbdoc(returns a Qubit instance with the same register and
					the same position.)pbdoc")

		.def("__str__", [](QuantumBit& self) { return string(self); })
		.def("__repr__", [](QuantumBit& self) { return string(self); });

	py::class_<ClReg>(m, "ClReg",
		R"pbdoc(A ClassicalRegister wraper.)pbdoc")

		.def(py::init<>(),
			R"pbdoc(default constructor  creates 0 size instance
					 with an empty name)pbdoc")
		.def(py::init<size_t, const string& >(),
			R"pbdoc(Construct an instance by specifying size and name
					 of a classical register.)pbdoc")
		.def(py::init<const ClassicalRegister&>(),
			R"pbdoc(Construct an instance of a wraper for the classical register.
					)pbdoc")

		.def("numClbits", [](ClReg& self) { return self.mNumClbits; },
			R"pbdoc(returns a size of the classical register)pbdoc")

		.def("name", [](ClReg& self) { return self.mName; },
			R"pbdoc(returns a name of the classical register)pbdoc")

		.def("ClassicalRegister", [](ClReg& self)
			{ return ClassicalRegister(self); },
			R"pbdoc(returns a ClassicalRegister instance with same size and name.
					)pbdoc")

		.def("__str__", [](ClReg& self) { return string(self); })
		.def("__repr__", [](ClReg& self) { return string(self); });

	py::class_<ClassicalBit>(m, "ClassicalBit",
		R"pbdoc(A Cl(assical)-Bit wraper.)pbdoc")

		.def(py::init<>(),
			R"pbdoc(default constructor creates an instance with 
					an default classical register and position set to 0)pbdoc")
		.def(py::init<const ClReg&, size_t >(),
			R"pbdoc(Construct an instance by specifying a classical register and
					the position of the classical bit within the register.
					)pbdoc")
		.def(py::init<const Clbit&>(),
			R"pbdoc(Construct an instance of a wraper for the classical bit.
					)pbdoc")

		.def("register", [](ClassicalBit& self) { return ClReg(self.mRegister); },
			R"pbdoc(returns a classical bit register as a QuReg instance.)pbdoc")

		.def("at", [](ClassicalBit& self) { return self.mAt; },
		R"pbdoc(returns a classical bit position within the register.)pbdoc")

		.def("Clbit", [](ClassicalBit& self) { return Clbit(self); },
			R"pbdoc(returns a Clbit instance with the same register and
					the same position.)pbdoc")

		.def("__str__", [](ClassicalBit& self) { return string(self); })
		.def("__repr__", [](ClassicalBit& self) { return string(self); });

	py::class_<Instruction, Instruction::Sp>(m, "Instruction",
		R"pbdoc( Qiskit instruction identifies qiskit gate and a list of its
         arguments as qiskit qu(antum)-bits or cl(asical)-bits.)pbdoc")

		.def(py::init<const string&>(), R"pbdoc( Construct the instruction with
				a name corresponding to a name of one of qiskit gates: measure, 
				swap, h, reset, x, cx, or ccx.)pbdoc")
		.def(py::init<const string&, const Qubits&>(), 
				R"pbdoc( Construct the instruction with a name corresponding to
				a name of one of qiskit gates: measure, swap, h, reset, x, cx,
				or ccx, with the list of instruction's qu(antum)-bits.)pbdoc")
		.def(py::init<const string&, const Qubits&, const Clbits>(),
			R"pbdoc( Construct the instruction with a name corresponding to
				a name of one of qiskit gates: measure, swap, h, reset, x, cx,
				or ccx, with the lists of instruction's qu(antum)-bits and 
				cl(assical)-bits.)pbdoc")

		.def("name", static_cast<const string & (Instruction::*)() const>(&Instruction::name),
			R"pbdoc(Returns an instruction name.)pbdoc")
		.def("name", static_cast<void (Instruction::*)(const string&)>(&Instruction::name),
			R"pbdoc(Sets an instruction name.)pbdoc")

		.def("qubits", static_cast<const Qubits & (Instruction::*)() const>(&Instruction::qubits),
			R"pbdoc(Returns a list of instruction's qu(antum)-bits.)pbdoc")
		.def("qubits", static_cast<void (Instruction::*)(const Qubits&)>(&Instruction::qubits),
			R"pbdoc(Sets a list of instruction's qu(antum)-bits.)pbdoc")
		.def("num_qubits", &Instruction::num_qubits, 
						"Returns the number of instruction's qu(antum)-bits.")

		.def("clbits", static_cast<const Clbits & (Instruction::*)() const>(&Instruction::clbits),
			R"pbdoc(Returns a list of instruction's cl(assical)-bits.)pbdoc")
		.def("clbits", static_cast<void (Instruction::*)(const Clbits&)>(&Instruction::clbits),
			R"pbdoc(Sets a list of instruction's cl(assical)-bits.)pbdoc")
		.def("num_clbits", &Instruction::num_clbits,
			"Returns the number of instruction's cl(assical)-bits.")

		.def("append", &Instruction::append,
			R"pbdoc(appends the qu(antum)-bits to the existing list, and
					optionally appends the cl(assical)-bits to the existing
					list.)pbdoc")
		.def("__str__", [](Instruction& self) { return string(self); })
		.def("__repr__", [](Instruction& self) { return string(self); });

	py::class_<D5circuit>(m, "D5circuit",
		R"pbdoc(dann5 circuit is a custom defined circuit.)pbdoc")

		.def(py::init<>(), R"pbdoc(Default constructor.)pbdoc")
		.def(py::init<const D5circuit&>(), R"pbdoc( Copy constructor.)pbdoc")

		.def("instructions", static_cast<const Instructions & (D5circuit::*)() const>(&Circuit::instructions),
			R"pbdoc(returns reference to list of instructions of this circuit.)pbdoc")

		.def("inputs", static_cast<const QuRegMap& (D5circuit::*)() const>(&D5circuit::inputs),
			R"pbdoc(Returns a list of the circuit's input quantum registers.)pbdoc")
		.def("inputs", static_cast<void (D5circuit::*)(const QuRegMap&)>(&D5circuit::inputs),
			R"pbdoc(Sets a list of the circuit's input quantum registers.)pbdoc")


		.def("outputs", static_cast<const QuRegMap& (D5circuit::*)() const>(&D5circuit::outputs),
			R"pbdoc(Returns a list of the circuit's output quantum registers.)pbdoc")
		.def("outputs", static_cast<void (D5circuit::*)(const QuRegMap&)>(&D5circuit::outputs),
			R"pbdoc(Sets a list of the circuit's output quantum registers.)pbdoc")

		.def("operands", static_cast<const QuOperandsMap& (D5circuit::*)() const>(&Circuit::operands),
			R"pbdoc(Returns a list of the circuit's operands.)pbdoc")
		.def("operands", static_cast<void (D5circuit::*)(const QuOperandsMap&)>(&Circuit::operands),
			R"pbdoc(Sets a list of the circuit's operands.)pbdoc")

		.def("initOperands", static_cast<const QuOperandsMap& (D5circuit::*)() const>(&D5circuit::initOperands),
			R"pbdoc(Returns a list of the circuit's operands requiring initialization.)pbdoc")
		.def("initOperands", static_cast<void (D5circuit::*)(const QuOperandsMap&)>(&D5circuit::initOperands),
			R"pbdoc(Sets a list of the circuit's operands requiring initialization.)pbdoc")
			
		// REVIEW_START: comparisons with check bits
		.def("checks", &D5circuit::checks,
			R"pbdoc(Returns the circuit's check bits: a run satisfies the statement
					if all its check bits are 1.)pbdoc")
		// REVIEW_END
		// REVIEW_START: circuit paging
		.def("superposedNo", &D5circuit::superposedNo,
			R"pbdoc(The number of the circuit's qubits in superposition, i.e. of its free
					inputs: a solver runs the circuit once per value of all of them, so
					this and not nodesNo() is what a circuit costs to solve.)pbdoc")
		.def("variables", &D5circuit::variables,
			R"pbdoc(The names of the circuit's variables, i.e. of its operands but its
					helpers, as a solution's samples name them.)pbdoc")
		// REVIEW_END
		.def("nodesNo", &D5circuit::nodesNo,
			R"pbdoc(Number of logical quantum nodes required for this circuit.)pbdoc")
		.def("reset", &D5circuit::reset,
			R"pbdoc(Resets a circuit into initial state.)pbdoc")
		.def("draw", &D5circuit::draw,
			R"pbdoc(Draws a circuit using ASCII characters.)pbdoc");

	/*--- CircuitCompiler.h definitions ---*/
	py::class_<CircuitCompiler, Qcompiler>(m, "CircuitCompiler",
		R"pbdoc( A specialization of quantum operation compiler that translates the
			operation definition into Qiskit cicuit list of instructions.)pbdoc")

		.def(py::init<>(),
			R"pbdoc( Default constructor sets the Circuit compiler into compile stage.)pbdoc")

		.def("compile", static_cast<void (CircuitCompiler::*)(const Qop&)>(&CircuitCompiler::compile),
			R"pbdoc( Compiles a quantum into its Qiskit circuit transalation.)pbdoc")

		.def("circuit", static_cast<const D5circuit& (CircuitCompiler::*)() const>(&CircuitCompiler::circuit),
			R"pbdoc(Returns a constant reference to a circuit representation of last compiled quantum operation.)pbdoc")
		.def("circuit", static_cast<D5circuit& (CircuitCompiler::*)()>(&CircuitCompiler::circuit),
			R"pbdoc(Returns a reference to a circuit representation of last compiled quantum operation.)pbdoc")
		
		.def("reset", &CircuitCompiler::reset, "Resets the compiler into its initial state")

		.def("stage", static_cast<CircuitCompiler::Stage (CircuitCompiler::*)() const>(&CircuitCompiler::stage),
			"Returns finalized status mode")
		.def("stage", static_cast<void (CircuitCompiler::*)(CircuitCompiler::Stage)>(&CircuitCompiler::stage),
			"Changes finalized status mode and resets the compiler object");

	// REVIEW_START: circuit paging
	/*--- CircuitCompiler.h: CircuitsCompiler definitions ---*/
	py::class_<CircuitsCompiler, Qcompiler>(m, "CircuitsCompiler",
		R"pbdoc( A specialization of quantum operation compiler that splits a
				 statement into pages, i.e. dann5 circuits of no more than a
				 given number of qubits in superposition. A circuit of k of
				 them is run 2^k times, whatever else is in it, so that is
				 what a page costs.)pbdoc")

		.def(py::init<size_t>(), py::arg("maxSuperposed"))

		.def("compile", static_cast<void (CircuitsCompiler::*)(const Qop&)>
											(&CircuitsCompiler::compile),
			"Splits a quantum operation into circuit pages")
		.def("circuits", &CircuitsCompiler::circuits, "Returns the pages")
		.def("maxSuperposed", static_cast<size_t (CircuitsCompiler::*)() const>
											(&CircuitsCompiler::maxSuperposed),
			"Returns the maximal number of qubits in superposition per page")
		.def("maxSuperposed", static_cast<void (CircuitsCompiler::*)(size_t)>
											(&CircuitsCompiler::maxSuperposed),
			"Changes the maximal number of qubits in superposition per page")
		.def("largestAtom", &CircuitsCompiler::largestAtom,
			R"pbdoc(Returns the qubits in superposition of the biggest atom, i.e. the
					smallest page this statement can be split into.)pbdoc")
		.def("interfaces", &CircuitsCompiler::interfaces,
			"Returns, per page, the variables it shares with the pages before it")
		.def("pagesNodes", &CircuitsCompiler::pagesNodes,
			"Returns the variables of each page")
		.def("reset", &CircuitsCompiler::reset,
			"Resets the compiler into its initial state");

	/*--- D5circuitSolver.h definitions ---*/
	py::class_<D5circuitSolver, D5circuitSolver::Sp>(m, "D5circuitSolver",
		R"pbdoc( An interface of a solver of a dann5 circuit, i.e. of a
				 compiled quantum statement or of one page of it.
				 CircuitSolver and the QiskitSolver subclasses implement
				 it.)pbdoc");
	// REVIEW_END

	// REVIEW_START: local circuit solver
	/*--- CircuitSolver.h definitions ---*/
	// REVIEW: circuit paging - D5circuitSolver is a base, so that a circuit
	// solver can be given to CircuitPageSolver as the solver of its pages
	//py::class_<CircuitSolver, CircuitSolver::Sp, Qsolver> circuitSolver(m,
	py::class_<CircuitSolver, CircuitSolver::Sp, Qsolver, D5circuitSolver>
																circuitSolver(m,
		"CircuitSolver", R"pbdoc( A local solver of dann5 circuits. It runs the circuit's 2^k
							classical runs, one for each value of its k qubits in
							superposition: exact and complete results, in the same order
							every time. A circuit with an h after another gate on the same
							qubit needs a statevector simulation and raises an error.)pbdoc");

	py::enum_<CircuitSolver::Mode>(circuitSolver, "Mode",
		"How solve() reports the results of the 2^k runs")
		.value("distinct", CircuitSolver::cDistinct,
			"each distinct result once, like the counts of a Qiskit simulator (default)")
		.value("all", CircuitSolver::cAll,
			"one evaluation per run, a truth table in the order of the inputs' values")
		.export_values();

	circuitSolver
		.def(py::init<bool>(), py::arg("lowest") = true,
			R"pbdoc( Default constructor.)pbdoc")
		.def("solution", static_cast<Qevaluations(CircuitSolver::*)
			(const Qstatement&)>(&CircuitSolver::solution),
			R"pbdoc(Compiles a quantum statement into a dann5 circuit, solves it and
					returns its quantum evaluations.)pbdoc")
		.def("solution", static_cast<Qevaluations(CircuitSolver::*)
			(const D5circuit&)>(&CircuitSolver::solution),
			R"pbdoc(Solves a given dann5 circuit and returns its quantum evaluations.)pbdoc")
		.def("solution", static_cast<const Qevaluations & (CircuitSolver::*)
			() const>(&CircuitSolver::solution),
			"Returns quantum evaluations")
		.def("solution", static_cast<void (CircuitSolver::*)(const Qevaluations&)>
			(&CircuitSolver::solution),
			"Sets quantum evaluations")
		.def("circuit", &CircuitSolver::circuit,
			R"pbdoc(Returns the circuit being solved.)pbdoc")
		.def("mode", static_cast<CircuitSolver::Mode (CircuitSolver::*)() const>
			(&CircuitSolver::mode),
			"Returns how solve() reports the results of the runs")
		.def("mode", static_cast<void (CircuitSolver::*)(CircuitSolver::Mode)>
			(&CircuitSolver::mode),
			"Sets how solve() reports the results of the runs")
		.def("counts", &CircuitSolver::counts,
			R"pbdoc(For each evaluation of solution(), the number of runs with the same
					result; its probability is counts()[at] / runs().)pbdoc")
		.def("runs", &CircuitSolver::runs,
			R"pbdoc(The number of runs of the last local solve(): 2^k for k qubits in
					superposition.)pbdoc")
		// REVIEW_START: comparisons with check bits
		.def("passed", &CircuitSolver::passed,
			R"pbdoc(The number of runs of the last local solve() whose check bits were
					all 1, i.e. that satisfy the statement.)pbdoc")
		// REVIEW_END
		.def("reset", &CircuitSolver::reset,
			R"pbdoc(Resets evaluated solutions, counts and the corresponding circuit.)pbdoc")
		.def("solve", &CircuitSolver::solve,
			R"pbdoc(Runs the circuit's 2^k classical runs and sets solution() and
					counts().)pbdoc")
		// REVIEW_START: circuit paging
		.def_static("QubitsFor", &CircuitSolver::QubitsFor,
			py::arg("seconds"),
			"The qubits in superposition this solver gets through in the given time")
		.def("timeBudget", static_cast<double (CircuitSolver::*)() const>
											(&CircuitSolver::timeBudget),
			"Returns the time budget of a circuit, in seconds")
		.def("timeBudget", static_cast<void (CircuitSolver::*)(double)>
											(&CircuitSolver::timeBudget),
			"Sets the time budget of a circuit, in seconds")
		.def("capacity", static_cast<size_t (CircuitSolver::*)() const>
											(&CircuitSolver::capacity),
			R"pbdoc(The biggest circuit this solver takes, in qubits in superposition.)pbdoc")
		.def("capacity", static_cast<void (CircuitSolver::*)(size_t)>
											(&CircuitSolver::capacity),
			"Sets the biggest circuit this solver takes, in qubits in superposition")
		// REVIEW_END
		;
	// REVIEW_END

	// REVIEW_START: circuit paging
	/*--- CircuitPageSolver.h definitions ---*/
	py::class_<CircuitPageSolver, CircuitPageSolver::Sp, PageSolver,
			   D5circuitSolver>(m, "CircuitPageSolver",
		R"pbdoc( Solves a quantum statement whose circuit doesn't fit a
				 solver, by splitting the circuit into pages and joining the
				 solutions of the pages. The solver of the pages is given to
				 it, and says how big a page may be through its capacity()
				 and fits(). A page is measured by the qubits it puts in
				 superposition.)pbdoc")

		.def(py::init<D5circuitSolver::Sp, size_t>(),
			py::arg("pageSolver"),
			py::arg("capacity") = Qsolver::cNoLimit)

		.def("solution", static_cast<Qevaluations (CircuitPageSolver::*)
							(const Qstatement&)>(&CircuitPageSolver::solution),
			"Returns the solutions of a quantum statement, solved page by page")
		.def("solution", static_cast<Qevaluations (CircuitPageSolver::*)
							(const D5circuit&)>(&CircuitPageSolver::solution),
			R"pbdoc(Returns the solutions of a dann5 circuit. A circuit has no cells to
					split into pages, so it is solved as one page: compile a quantum
					statement to page it.)pbdoc")
		.def("pageCapacity", &CircuitPageSolver::pageCapacity,
			"Returns the biggest page this solver gives to the solver of its pages")
		.def("solver", &CircuitPageSolver::solver,
			"Returns the solver of the pages, so its own accessors stay reachable")
		.def("circuits", &CircuitPageSolver::circuits,
			"Returns the pages the last statement was split into");
	// REVIEW_END

	/*--- QiskitSolver.h definitions ---*/
	// REVIEW_START: QiskitSolver is a CircuitSolver
	// solution(...), circuit() and reset() are inherited from CircuitSolver
	//py::class_<QiskitSolver, QiskitSolver::Sp, Qsolver, PyQiskitSolver>(m,
	py::class_<QiskitSolver, QiskitSolver::Sp, CircuitSolver, PyQiskitSolver>(m,
	// REVIEW_END
		"QiskitSolver", R"pbdoc( Qiskit solver is an adapter-superclass of dann5 quantum solver
							(Qsolver) and all implementations of Qiskit quantum simulators and
							backends. It evaluates solutions for a given Circuit or a given
							Qstatement.)pbdoc")

		.def(py::init<>(), R"pbdoc( Defual construtor.)pbdoc")
/*
		.def("lowest", static_cast<bool (QiskitSolver::*)() const>
			(&QiskitSolver::lowest),
			"returns a lowest energy flag")
		.def("lowest", static_cast<void (QiskitSolver::*)(bool)>
			(&QiskitSolver::lowest),
			"sets a lowest energy flag")
*/
		// REVIEW_START: QiskitSolver is a CircuitSolver (inherited)
		//.def("solution", static_cast<Qevaluations(QiskitSolver::*)
		//	(const Qstatement&)>(&QiskitSolver::solution),
		//	R"pbdoc(Returns quantum evaluations for a given quantum statement.)pbdoc")
		//.def("solution", static_cast<Qevaluations(QiskitSolver::*)
		//	(const D5circuit&)>(&QiskitSolver::solution),
		//	R"pbdoc(Returns quantum evaluations for a given dann5 circuit.)pbdoc")
		//.def("solution", static_cast<const Qevaluations & (QiskitSolver::*)
		//	() const>(&QiskitSolver::solution),
		//	"Returns quantum evaluations")
		//.def("solution", static_cast<void (QiskitSolver::*)(const Qevaluations&)>
		//	(&QiskitSolver::solution),
		//	"Sets quantum evaluations")
		//
		//.def("circuit", &QiskitSolver::circuit,
		//	R"pbdoc(Resets evaluated solutions and the coresponding circuit.)pbdoc")
		//
		//.def("reset", &QiskitSolver::reset,
		//	R"pbdoc(Resets evaluated solutions and the coresponding circuit.)pbdoc")
		// REVIEW_END
		.def("solve", &QiskitSolver::solve,
			R"pbdoc(Override to run solve algorith on a coresponding Qiskit quantum
					simulator or backend.)pbdoc");
}
