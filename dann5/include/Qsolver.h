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
        
        // REVIEW_START: switching between solvers
        // Returns an active quantum solver used as a default solver
        //static Qsolver::Sp Active() { return gpActive; };
        // Returns an active quantum solver used as a default solver. If none
        // was set, the default solver (see Default()) is created and made
        // active, if it is registered.
        static Qsolver::Sp Active() {
            if (gpActive == nullptr) gpActive = Create(Default());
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
