// dllmain.cpp : Defines the entry point for the DLL application.

// pybind11 � Seamless operability between C++11 and Python
// https://pybind11.readthedocs.io/en/stable/index.html
//
#include <pybind11/pybind11.h>

#include <Qubo.h>

#include <D5QuboSolver.h>
#include <D5ElimSolver.h>
#include <QuboAnalyzer.h>
#include <QuboCompiler.h>
#include <QuboSolver.h>    // REVIEW: paging, step 3
#include <QuboPageSolver.h>// REVIEW: paging, step 3
#include <DwaveSolver.h>

#include <pybind11/stl.h>

#ifdef ABSTRACT_EXAMPLE
class Animal {
public:
	virtual ~Animal() { }
	virtual std::string go(int n_times) = 0;
};

class Dog : public Animal {
public:
	std::string go(int n_times) override {
		std::string result;
		for (int i = 0; i < n_times; ++i)
			result += "woof! ";
		return result;
	}
};

class PyAnimal : public Animal {
public:
	/* Inherit the constructors */
	using Animal::Animal;

	/* Trampoline (need one for each virtual function) */
	std::string go(int n_times) override {
		PYBIND11_OVERRIDE_PURE(
			std::string, /* Return type */
			Animal,      /* Parent class */
			go,          /* Name of function in C++ (must match Python name) */
			n_times      /* Argument(s) */
		);
	}
};

std::string call_go(Animal* animal) {
	return animal->go(3);
}

/* Python Abstract example code
* 
class Cat(Animal):
    def go(self, n_times):
        return "meow! " * n_times

def animal():
    d = Dog()
    print(call_go(d))
    c = Cat()
    print(call_go(c))
*/
#endif // ABSTRACT_EXAMPLE

using namespace dann5;
using namespace dann5::ocean;


#define VERSION_INFO "3.0.0"

namespace py = pybind11;

#ifdef _DEBUG
PYBIND11_MODULE(d5o_d, m) {
#else
PYBIND11_MODULE(d5o, m) {
#endif

	// REVIEW_START: no solver registered
	// Importing this module registers the solvers it holds, under the
	// names "exhaustive" and "elim", the way d5_ta/d5_ut.cpp does.
	// Nothing did it on the Python side, so Qsolver::Active() found no
	// solver and statement.solve() was a segmentation fault.
	RegisterSolvers();
	// REVIEW_END

#ifdef ABSTRACT_EXAMPLE
	py::class_<Animal, PyAnimal /* <--- trampoline*/>(m, "Animal")
		.def(py::init<>())
		.def("go", &Animal::go);

	py::class_<Dog, Animal>(m, "Dog")
		.def(py::init<>());

	m.def("call_go", &call_go);
#endif // ABSTRACT_EXAMPLE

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

/*--- Qubo.h definitions ---*/
	m.def("Qubo", []() { return Qubo(); }, 
		R"pbdoc( Qubo is a dictionary (map) of a solution graph for a binary objective
				 function where a node pair is a key (Qkey) mapped into its bias, which
				 corespondes to Quantum energy values for that node
				 Qubo corresponds to DWave's dimod.BinaryQuadraticModel class, represented
				 as an upper-diagonal matrix Q, where diagonal terms are the linear
				 coefficients (key pairs with the same Quantum node name) and the nonzero
				 off-diagonal terms the quadratic coefficients(graph branches, with
				 different mode names.)pbdoc");

/*--- QuboCompiler.h definitions ---*/
	py::class_<QuboCompiler, Qcompiler>(m, "QuboCompiler",
		R"pbdoc( Constructor sets the QUBO compiler mode. If finalized, compiles
				 an quantum operation into an executable qubo format with all
				 constant variables substituted by their values and recalcualtes
				 parameters of linear nodes. If not finalized, creates a full
				 qubo translation without substitutions.)pbdoc")

		.def(py::init<>())
		.def(py::init<bool>())

		.def("compile", static_cast<void (QuboCompiler::*)(const Qop&)>(&QuboCompiler::compile),
			R"pbdoc( Compiles an operation into its QUBO transalation. When the
					 compiler is in finalized mode, creates an executable qubo 
					 format with all constant variables substituted by their 
					 values and recalcualtes parameters of linear nodes. 
					 Otherwise, creates a full qubo translation without
					 substitutions.)pbdoc")
		.def("qubo", static_cast<const Qubo & (QuboCompiler::*)() const>(&QuboCompiler::qubo),
			R"pbdoc(Returns a qubo representation of last compiled quantum operation.)pbdoc")
		.def("reset", &QuboCompiler::reset, "Resets the compiler into its initial state")

		.def("finalized", static_cast<bool (QuboCompiler::*)() const>(&QuboCompiler::finalized),
								 "Returns finalized status mode")
		.def("finalized", static_cast<void (QuboCompiler::*)(bool)>(&QuboCompiler::finalized),
			"Changes finalized status mode and resets the compiler object")
		// "no valid solution" signal
		// the statement terminator ';' above moved after the new definitions
		//	"Changes finalized status mode and resets the compiler object");
		.def("groundEnergy", &QuboCompiler::groundEnergy,
			R"pbdoc(Returns the sum of ground energies of all compiled Qubo
					 tables, i.e. the full-qubo energy of a valid solution.)pbdoc")
		.def("constantEnergy", &QuboCompiler::constantEnergy,
			"Returns the constant energy removed from the qubo by finalization.")
		.def("validEnergy", &QuboCompiler::validEnergy,
			R"pbdoc(Returns the energy a valid solution must have when the
					 compiled qubo is solved.)pbdoc");

	// REVIEW_START: paging
	/*--- QuboCompiler.h: QubosCompiler definitions ---*/
	py::class_<QubosCompiler, Qcompiler> qubosCompiler(m, "QubosCompiler",
		R"pbdoc( Compiles a quantum statement into pages, i.e. sub-QUBOs of no
				 more than a given number of nodes, which can be solved one at
				 a time by a solver that the whole statement doesn't fit.)pbdoc");

	py::enum_<QubosCompiler::Granularity>(qubosCompiler, "Granularity",
		R"pbdoc( What the smallest part of a statement is, i.e. what a page is
				 made of and what cannot be split.)pbdoc")
		.value("cCell", QubosCompiler::cCell,
			R"pbdoc(a Q cell operation with the QUBO tables of its nested
					 operations, e.g. a column of a product, which has 6k+1
					 nodes for column k and so grows with the operands' width)pbdoc")
		.value("cTable", QubosCompiler::cTable,
			R"pbdoc(one QUBO table, i.e. one primitive operation, which is a
					 handful of nodes whatever the operands' width)pbdoc")
		.export_values();

	qubosCompiler
		.def(py::init<size_t, QubosCompiler::Granularity>(),
			py::arg("maxNoNodes"),
			py::arg("granularity") = QubosCompiler::cCell)

		.def("compile", static_cast<void (QubosCompiler::*)(const Qop&)>(&QubosCompiler::compile),
			"Compiles an operation into pages of no more than maxNoNodes nodes")
		.def("qubos", &QubosCompiler::qubos, "Returns the pages")
		.def("maxNoNodes", static_cast<size_t (QubosCompiler::*)() const>
											(&QubosCompiler::maxNoNodes),
			"Returns the maximal number of nodes per page")
		.def("maxNoNodes", static_cast<void (QubosCompiler::*)(size_t)>
											(&QubosCompiler::maxNoNodes),
			"Sets the maximal number of nodes per page")
		.def("largestAtom", &QubosCompiler::largestAtom,
			R"pbdoc(Returns the nodes of the biggest atom, i.e. the smallest
					 maximum that the compiled statement can be paged into. A
					 page is bigger than the maximum only when it is one atom.)pbdoc")
		.def("interfaces", &QubosCompiler::interfaces,
			"Returns, per page, the nodes it shares with the pages before it")
		.def("pagesNodes", &QubosCompiler::pagesNodes,
			"Returns the nodes of each page, e.g. for Qjoin.order(...)")
		.def("reset", &QubosCompiler::reset,
			"Resets the compiler into its initial state");

	/*--- QuboSolver.h definitions ---*/
	py::class_<QuboSolver, QuboSolver::Sp>(m, "QuboSolver",
		R"pbdoc( An interface of a solver of a QUBO, i.e. of a compiled
				 quantum statement or of one page of it. D5QuboSolver,
				 D5ElimSolver and DwaveSolver implement it.)pbdoc");

	/*--- QuboPageSolver.h definitions ---*/
	py::class_<QuboPageSolver, QuboPageSolver::Sp, PageSolver, QuboSolver>(m,
		"QuboPageSolver",
		R"pbdoc( Solves a quantum statement whose QUBO doesn't fit a solver,
				 by splitting the QUBO into pages and joining the solutions of
				 the pages. The solver of the pages is given to it, and says
				 how big a page may be through its capacity() and fits().)pbdoc")

		.def(py::init<QuboSolver::Sp, size_t, QubosCompiler::Granularity>(),
			py::arg("pageSolver"),
			py::arg("capacity") = Qsolver::cNoLimit,
			py::arg("granularity") = QubosCompiler::cCell)

		.def("solution", static_cast<Qevaluations (QuboPageSolver::*)
							(const Qstatement&)>(&QuboPageSolver::solution),
			"Returns the solutions of a quantum statement, solved page by page")
		.def("solution", static_cast<Qevaluations (QuboPageSolver::*)
							(const Qubo&)>(&QuboPageSolver::solution),
			R"pbdoc(Returns the solutions of a QUBO. A QUBO has no cells to
					 split into pages, so it is solved as one page: compile a
					 quantum statement to page it.)pbdoc")
		.def("pageCapacity", &QuboPageSolver::pageCapacity,
			"Returns the biggest page this solver gives to the solver of its pages")
		.def("solver", &QuboPageSolver::solver,
			"Returns the solver of the pages, so its own accessors stay reachable")
		.def("qubos", &QuboPageSolver::qubos,
			"Returns the pages the last statement was split into")
		.def("granularity", &QuboPageSolver::granularity,
			"Returns what a page is made of: a cell, or a single QUBO table");
	// REVIEW_END

/*--- QuboAnalyzer.h definitions ---*/
	py::class_<QuboAnalyzer, QuboAnalyzer::Sp>(m, "QuboAnalyzer",
		R"pbdoc( Qubo analyzer of a given qubo.)pbdoc")

		.def(py::init<const Qubo&>())

		.def("nodes", &QuboAnalyzer::nodes, "returns a list of linear nodes.")
		.def("branches", &QuboAnalyzer::branches, "returns a list of branches, i.e. binary lements")
		.def("branchesNo", &QuboAnalyzer::branchesNo, "returns a number of branches, i.e. binary QUBO elements")
		.def("nodesNo", &QuboAnalyzer::nodesNo, "returns a number of linear nodes in a given QUBO instance")
		.def("qubo", static_cast<const Qubo & (QuboAnalyzer::*)() const>(&QuboAnalyzer::qubo), "returns the given QUBO instance")
		.def("qubo", static_cast<void (QuboAnalyzer::*)(const Qubo&)>(&QuboAnalyzer::qubo), "set a new qubo")
		.def("chainStrength", &QuboAnalyzer::chainStrength, "returns suggested chain streinght for a given QUBO instance")
		.def("reset", &QuboAnalyzer::reset, "reset qubo, and nodes and branches analyses");

/*--- D5QuboSolver.h definitions ---*/
	py::class_<D5QuboSolver, D5QuboSolver::Sp, Qsolver, QuboAnalyzer,
			QuboSolver>(m, // REVIEW: paging, step 3
		
		"D5QuboSolver",
			R"pbdoc( Qubo solver ia a quantum annealing simulator
			and a specialization of a Quantum analyzer. It evaluates solutions
			for a given QUBO.)pbdoc")

		.def(py::init<>(), R"pbdoc( Defual construtor
			will process just evaluations with the lowest energy.)pbdoc")
		.def(py::init<bool>(), R"pbdoc( A construtor with an optinal flag
			to process just evaluations with the lowest energy. When the
			argument is 'false' the solver will process all the evaluation
			regardless of their evaluated energy)pbdoc")

		.def("solution", static_cast<Qevaluations (D5QuboSolver::*)
								(const Qstatement&)>(&D5QuboSolver::solution),
			R"pbdoc(Returns quantum evaluations for a given quantum statement,
					Depending on the solver initialization, the returned quantum
					evaluations can be just those with lowes assessed energy, or
					the full set of all evaluations.)pbdoc")
		.def("solution", static_cast<Qevaluations(D5QuboSolver::*)(const Qubo&)>
													(&D5QuboSolver::solution),
			R"pbdoc(Returns quantum evaluations for a given QUBO.
					Depending on the solver initialization, the returned quantum
					evaluations can be just those with lowes assessed energy, or
					the full set of all evaluations.s)pbdoc")
		.def("solution", static_cast<const Qevaluations & (D5QuboSolver::*)
											() const>(&D5QuboSolver::solution), 
			"Returns quantum evaluations")

		.def("minEnergy", &D5QuboSolver::minEnergy, 
			"returns minimal evaluated energy")
		// "no valid solution" signal
		.def("valid", &D5QuboSolver::valid,
			R"pbdoc(Returns False when the last solved statement has no valid
					 solution; the returned samples are then the lowest-energy
					 compromise, not exact solutions.)pbdoc")
		.def("validEnergy", &D5QuboSolver::validEnergy,
			"Returns the energy a valid solution of the last statement must have.")
		.def("reset", &D5QuboSolver::reset, 
			R"pbdoc( reset solutions, assessed minimum energy, qubo, and nodes
					 and branches of analyses)pbdoc");

/*--- D5ElimSolver.h definitions ---*/
	py::class_<D5ElimSolver, D5ElimSolver::Sp, Qsolver,
			QuboSolver>(m, // REVIEW: paging, step 3
		"D5ElimSolver",
			R"pbdoc( An exact local QUBO solver: returns all evaluations with
			the lowest energy, as D5QuboSolver does, by variable elimination
			instead of trying all 2^n samples. Much faster for gate-based
			statements; use Qsolver.Active(D5ElimSolver()) to switch.)pbdoc")

		.def(py::init<>(), "Default constructor")

		.def("solution", static_cast<Qevaluations (D5ElimSolver::*)
								(const Qstatement&)>(&D5ElimSolver::solution),
			"Returns the lowest-energy quantum evaluations of a quantum statement")
		.def("solution", static_cast<Qevaluations(D5ElimSolver::*)(const Qubo&)>
													(&D5ElimSolver::solution),
			"Returns the lowest-energy quantum evaluations of a QUBO")
		.def("solution", static_cast<const Qevaluations & (D5ElimSolver::*)
											() const>(&D5ElimSolver::solution),
			"Returns the last quantum evaluations")
		.def("minEnergy", &D5ElimSolver::minEnergy,
			"returns the lowest evaluated energy")
		.def("valid", &D5ElimSolver::valid,
			R"pbdoc(Returns False when the last solved statement has no valid
					 solution; the returned samples are then the lowest-energy
					 compromise, not exact solutions.)pbdoc")
		.def("validEnergy", &D5ElimSolver::validEnergy,
			"Returns the energy a valid solution of the last statement must have.")
		.def("width", &D5ElimSolver::width,
			"Returns the largest elimination width of the last solved QUBO")
		.def("reset", &D5ElimSolver::reset, "reset the last solution");

/*--- DwaveSolver.h definitions ---*/
	py::class_<DwaveSolver, DwaveSolver::Sp, Qsolver, QuboAnalyzer,
			QuboSolver, PyDwaveSolver>(m, // REVIEW: paging, step 3
		"DwaveSolver", R"pbdoc( D-Wave solver is an adapter-superclass
			of dann5 quantum solver (Qsolver) and all implementations of D-Wave
			quantum annealing simulator and samplers. It evaluates solutions for
			a given QUBO or given Qstatement..)pbdoc")

		.def(py::init<>(), R"pbdoc( Defual construtor
			will process just evaluations with the lowest energy.)pbdoc")
		.def(py::init<bool>(), R"pbdoc( A construtor with an optinal flag
			to process just evaluations with the lowest energy. When the
			argument is 'false' the solver will process all the evaluation
			regardless of their evaluated energy)pbdoc")

		.def("lowest", static_cast<bool (DwaveSolver::*)() const>
			(&DwaveSolver::lowest),
			"returns a lowest energy flag")
		.def("lowest", static_cast<void (DwaveSolver::*)(bool)>
			(&DwaveSolver::lowest),
			"sets a lowest energy flag")

		.def("solution", static_cast<Qevaluations(DwaveSolver::*)
								(const Qstatement&)>(&DwaveSolver::solution),
			R"pbdoc(Returns quantum evaluations for a given quantum statement.
					Depending on the solver initialization, the returned quantum
					evaluations can be just those with lowes assessed energy, or
					the full set of all evaluations.s)pbdoc")
		.def("solution", static_cast<Qevaluations(DwaveSolver::*)
			(const Qubo&)>(&DwaveSolver::solution),
			R"pbdoc(Returns quantum evaluations for a given QUBO.
					Depending on the solver initialization, the returned quantum
					evaluations can be just those with lowes assessed energy, or
					the full set of all evaluations.s)pbdoc")
		.def("solution", static_cast<const Qevaluations& (DwaveSolver::*)
											() const>(&DwaveSolver::solution), 
			"Returns quantum evaluations")
		.def("solution", static_cast<void (DwaveSolver::*)(const Qevaluations&)>
													(&DwaveSolver::solution),
			"Sets quantum evaluations")

		.def("minEnergy", static_cast<double (DwaveSolver::*)() const>
													(&DwaveSolver::minEnergy), 
			"returns a minimal evaluated energy")
		.def("minEnergy", static_cast<void (DwaveSolver::*)(double)>
													(&DwaveSolver::minEnergy), 
			"sets a minimal evaluated energy")

		.def("reset", &DwaveSolver::reset, 
			R"pbdoc( reset solutions, assessed minimum energy, qubo,
					 and nodes and branches of analyses)pbdoc")
		.def("solve", &DwaveSolver::solve, 
			R"pbdoc( Override to run solve algorith 
					 on a coresponding D-Wave quantum annealing simulator or sampler
					 Throws logic_error: 'implementation reired')pbdoc");
}
