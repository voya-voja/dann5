//
//  Qsolver.h
//  d5
//
//  Created by Nebojsa Vojinovic on 2023-11-12.
//

#ifndef Qsolver_h
#define Qsolver_h
#pragma once

#include <pybind11/pybind11.h>

#include <map>
#include <functional> // REVIEW: switching between solvers
#include <string>
#include <vector>
#include <cstdlib>
#include <cstdint> // REVIEW: paging, step 3 (SIZE_MAX)
#include <stdexcept> // REVIEW: no solver registered
#include <iostream>

#include <Qstatement.h>
#include <Qevaluation.h>

using namespace std;

namespace dann5 {
    // Quantum solver abstraction evaluates solutions for a compiled quantum
    // statement.
    class Qsolver
    {
    public:
        // Qsolver's shared pointer
        typedef shared_ptr<Qsolver> Sp;

        // REVIEW_START: paging, step 3
        // A solver without a limit on the size of the problems it takes.
        // Never add to it: it is the biggest size there is.
        constexpr static const size_t cNoLimit = SIZE_MAX;
        // REVIEW_END
        
        // REVIEW_START: switching between solvers
        // Returns an active quantum solver used as a default solver
        //static Qsolver::Sp Active() { return gpActive; };
        // Returns an active quantum solver used as a default solver. If none
        // was set, the default solver (see Default()) is created and made
        // active, if it is registered.
        // REVIEW_START: no solver registered
        // It never returns nullptr. It used to, when the default solver's
        // name was not in the registry, and every caller dereferenced it:
        // statement.solve() from Python was a segmentation fault, because
        // no Python module registered a solver. Saying what is wrong costs
        // nothing and a crash says nothing.
        //static Qsolver::Sp Active() {
        //    if (gpActive == nullptr) gpActive = Create(Default());
        //    return gpActive;
        //};
        static Qsolver::Sp Active() {
            if (gpActive != nullptr) return gpActive;
            gpActive = Create(Default());
            if (gpActive == nullptr)
            {
                string registered;
                for (const string& name : Names())
                    registered += (registered.empty() ? "" : ", ") + name;
                throw logic_error("ERROR @Qsolver: there is no solver named '"
                    + Default() + "' to solve this statement with. "
                    + (registered.empty()
                        ? string("No solver is registered: call "
                                 "dann5::ocean::RegisterSolvers(), or set one "
                                 "with Qsolver::Active(solver).")
                        : "Registered: " + registered
                          + ". Choose one with Qsolver::Active(name), or set "
                            "the DANN5_SOLVER environment variable."));
            }
            return gpActive;
        };
        // REVIEW_END

        // Sets an active quantum solver to be used as a default solver
        static void Active(Qsolver::Sp solver) { gpActive = solver; };

        // REVIEW_START: switching between solvers
        // The registry is inline (header only), so each module that includes
        // Qsolver.h has it without linking to another module.

        // A function that creates a quantum solver
        typedef std::function<Qsolver::Sp()> Creator;

        // Registers a solver by name, e.g. "exhaustive" or "elim" (see
        // dann5::ocean::RegisterSolvers()); a name registered again replaces
        // the earlier creator
        static void Register(const string& name, const Creator& create) {
            Registry()[name] = create;
        };

        // Returns a new solver registered by name, or nullptr if unknown
        static Qsolver::Sp Create(const string& name) {
            auto found = Registry().find(name);
            if (found == Registry().end()) return nullptr;
            return found->second();
        };

        // Returns the names of the registered solvers
        static vector<string> Names() {
            vector<string> names;
            for (const auto& entry : Registry()) names.push_back(entry.first);
            return names;
        };

        // Makes a new solver registered by name the active solver; returns
        // false (and keeps the active solver) if the name is unknown
        static bool Active(const string& name) {
            Qsolver::Sp pSolver = Create(name);
            if (pSolver == nullptr) return false;
            gpActive = pSolver;
            return true;
        };

        // Sets the name of the default solver
        static void Default(const string& name) { DefaultName() = name; };

        // Returns the name of the default solver: the name set by
        // Default(name), else the environment variable DANN5_SOLVER, else
        // "exhaustive"
        static string Default() {
            if (!DefaultName().empty()) return DefaultName();
            string fromEnv;
#ifdef _MSC_VER
            char* pEnv = nullptr;
            size_t length = 0;
            if (_dupenv_s(&pEnv, &length, "DANN5_SOLVER") == 0 && pEnv != nullptr)
            {
                fromEnv = pEnv;
                free(pEnv);
            }
#else
            const char* pEnv = std::getenv("DANN5_SOLVER");
            if (pEnv != nullptr) fromEnv = pEnv;
#endif
            return fromEnv.empty() ? string("exhaustive") : fromEnv;
        };
        // REVIEW_END

        // Default quantum solver constructor
        Qsolver() {};
        
        // destructor
        // REVIEW_START: virtual destructor
        // ~Qsolver() {};
        virtual ~Qsolver() {};
        // REVIEW_END

        // Override to return quantum evaluations for a compiled quantum statement
        virtual Qevaluations solution(const Qstatement&) = 0;

        // "no valid solution" signal
        // Returns false when the last solution() call found no assignment
        // that satisfies the statement. Solvers that can't tell, return true.
        // Usage: Qsolver::Active()->valid() after statement.compute()/solve()
        virtual bool valid() const { return true; };

        // REVIEW_START: paging, step 3
        // Returns the biggest quantum problem, in QUBO nodes or circuit
        // qubits, that this solver should be given. A paged solver asks its
        // page solver for it, so that a page always fits the solver it is
        // sent to: an exhaustive solver is limited by the time that 2^nodes
        // runs take, an elimination solver by its elimination width, and a
        // quantum processor by the qubits that its topology can embed.
        // cNoLimit, the default, means the solver takes any problem.
        virtual size_t capacity() const { return cNoLimit; };

        // Returns true when this solver can solve the given problem, which by
        // default is a problem within its capacity. A solver whose limit is
        // not a size overrides it, e.g. a quantum processor can only tell
        // whether a QUBO fits by embedding it into its topology, which the
        // Python D-Wave solver does with minorminer. A paged solver asks it
        // once per page, before the page is solved, and splits a page that
        // doesn't fit into smaller pages.
        virtual bool fits(size_t nodesNo) const
                                        { return nodesNo <= capacity(); };

        // Returns what this solver has to report about its last solution(),
        // e.g. the elimination width, the runs that passed, or the lowest
        // energy. A paged solver keeps it for each of its pages, as a solver
        // remembers only its last solution.
        virtual string report() const { return ""; };
        // REVIEW_END

    protected:

    private:
        static Qsolver::Sp  gpActive;   // Active instance of Qsolver

        // REVIEW_START: switching between solvers
        // registered solver creators, by name
        static map<string, Creator>& Registry() {
            static map<string, Creator> registry;
            return registry;
        };
        // the name set by Default(name), empty if none
        static string& DefaultName() {
            static string name;
            return name;
        };
        // REVIEW_END
    };
};

#endif /* Qsolver_h */
