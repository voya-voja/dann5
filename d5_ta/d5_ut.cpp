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

#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include <D5QuboSolver.h>
#include "UTestQbit.h"
#include "UTestQbool.hpp"
#include "UTestQbin.hpp"
#include "UTestQwhole.hpp"
#include "UTestQint.hpp"

using namespace std;
using namespace dann5;
using namespace dann5::ocean;
using namespace dann5test;

int main(int argc, const char* argv[])
{
    // the unit tests solve statements with the local dann5 QUBO solver
    Qsolver::Active(D5QuboSolver::Sp(new D5QuboSolver()));

    // all unit test suites, identified by their baseline file prefix
    vector<pair<string, shared_ptr<UTest>>> suites = {
        { "qbit",   make_shared<UTestQbit>() },
        { "qbool",  make_shared<UTestQbool>() },
        { "qbin",   make_shared<UTestQbin>() },
        { "qwhole", make_shared<UTestQwhole>() },
        { "qint",   make_shared<UTestQint>() },
    };

    // no arguments: run all suites, otherwise only the named ones
    vector<string> selected(argv + 1, argv + argc);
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
        cout << suite.second->run() << endl;
        if (!suite.second->passed())
            failed++;
    }
    cout << run << " unit test(s) run, " << failed << " failed" << endl;
    return failed == 0 ? 0 : 1;
}
