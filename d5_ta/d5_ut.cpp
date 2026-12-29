//
//  d5_ut.cpp
//  d5_ta
//
//  Unit test runner for CTest and CI. Unlike d5_ta.cpp, which is used for
//  interactive experiments, this program only runs the UTest suites and
//  returns a non-zero exit code when any of them fails.
//
//  Usage (from the d5_ta folder, where 'test' baselines are):
//      d5_ut              runs all unit tests
//      d5_ut qbit qwhole  runs selected unit tests by their file prefix
//
//  Each module (and each section within it) starts its operation output ids
//  from 0, so the modules are independent and CTest runs each one as its own
//  test (ut_qbit, ut_qbool, ...).
//

#include <iostream>
#include <memory>
#include <string>
#include <vector>
// REVIEW_START: per-module messages
#include <chrono>
// REVIEW_END
#include <D5QuboSolver.h>
#include <D5ElimSolver.h> // REVIEW: switching between solvers
#include "UTestQbit.h"
#include "UTestQbool.hpp"
#include "UTestQbin.hpp"
#include "UTestQwhole.hpp"
#include "UTestQint.hpp"
#include "UTestQufixed.hpp" // REVIEW: fixed-point quantum types
#include "UTestQfixed.hpp"  // REVIEW: fixed-point quantum types
#include "UTestCircuit.hpp" // REVIEW: local circuit solver
#include "UTestPaging.hpp"  // REVIEW: paging, step 1

using namespace std;
using namespace dann5;
using namespace dann5::ocean;
using namespace dann5test;

int main(int argc, const char* argv[])
{
    // the unit tests solve statements with the local dann5 QUBO solver
    // REVIEW_START: switching between solvers
    // '--solver <name>' picks a registered local solver ("exhaustive" or
    // "elim"); without it the default is used: DANN5_SOLVER, else exhaustive
    //Qsolver::Active(D5QuboSolver::Sp(new D5QuboSolver()));
    RegisterSolvers();
    string solverName = Qsolver::Default();
    vector<string> args;
    for (int at = 1; at < argc; at++)
    {
        string arg(argv[at]);
        if (arg == "--solver" && at + 1 < argc)
            solverName = argv[++at];
        else
            args.push_back(arg);
    }
    if (!Qsolver::Active(solverName))
    {
        cerr << "Unknown solver '" << solverName << "'" << endl;
        return 2;
    }
    cout << "=== solver: " << solverName << endl;
    // REVIEW_END

    // all unit test suites, identified by their baseline file prefix
    vector<pair<string, shared_ptr<UTest>>> suites = {
        { "qbit",   make_shared<UTestQbit>() },
        { "qbool",  make_shared<UTestQbool>() },
        { "qbin",   make_shared<UTestQbin>() },
        { "qwhole", make_shared<UTestQwhole>() },
        { "qint",   make_shared<UTestQint>() },
        // REVIEW: fixed-point quantum types
        { "qufixed", make_shared<UTestQufixed>() },
        { "qfixed",  make_shared<UTestQfixed>() },
        // REVIEW: local circuit solver
        { "circuit", make_shared<UTestCircuit>() },
        // REVIEW: paging, step 1
        { "paging",  make_shared<UTestPaging>() },
    };

    // no arguments: run all suites, otherwise only the named ones
    //vector<string> selected(argv + 1, argv + argc);
    vector<string> selected(args); // REVIEW: switching between solvers
    size_t failed = 0, run = 0;
    for (const string& name : selected)
    {
        bool known = false;
        for (auto& suite : suites) known = known || suite.first == name;
        if (!known)
        {
            cerr << "Unknown unit test '" << name << "'" << endl;
            failed++;
        }
    }
    for (auto& suite : suites)
    {
        bool wanted = selected.empty();
        for (const string& name : selected) wanted = wanted || name == suite.first;
        if (!wanted) continue;
        run++;
        // REVIEW_START: per-module messages
        // announce each module before it runs (CI shows the output live) and
        // report its result, section by section, with its duration
        // cout << suite.second->run() << endl;
        cout << "=== " << suite.first << ": running ..." << endl << flush;
        auto start = chrono::steady_clock::now();
        string status = suite.second->run();
        auto seconds = chrono::duration_cast<chrono::seconds>(
                            chrono::steady_clock::now() - start).count();
        // REVIEW: differences in compromise sections are warnings, the suite
        // still passes
        bool warned = status.find("warning(s) in compromise sections") != string::npos;
        cout << status << endl
             << "=== " << suite.first << ": "
             << (suite.second->passed() ? (warned ? "PASSED with warnings" : "PASSED")
                                        : "FAILED")
             << " in " << seconds << " s" << endl << endl << flush;
        // REVIEW_END
        if (!suite.second->passed())
            failed++;
    }
    cout << run << " unit test(s) run, " << failed << " failed" << endl;
    return failed == 0 ? 0 : 1;
}
