// d5_ta.cpp : the d5_ta test application. It runs all unit-test suites with
// the exact elimination solver (D5ElimSolver) and prints each suite's
// section-by-section report: the way to run the tests in Visual Studio and
// Xcode, which don't run CTest (d5_ut runs the same suites, one per test).
//
// REVIEW_START: d5_ta.cpp cleaned up
// The early tests that used to be here were removed: they are covered by the
// unit-test suites, or were moved into them:
//  - simpleModTest(), runModCase() and modTest(): UTestQwhole, "Modulo" and
//    "Modulo: compromise";
//  - qiskitPNs(): UTestCircuit, "Circuit solver vs. dann5 solver";
//  - basicQint(): UTestQint, "Initializations" and "Arithmetic Expressions";
//  - neTest(): the "Comparison Expressions" sections;
//  - testQbitQiskit(), testQbinQiskit(), testQwholeQiskit(): UTestCircuit;
//  - pymain() (embedded Python demo) and testPNcandidates() (sieved ULint
//    primes from files of the old d5o2 project): not dann5 tests.
// REVIEW_END

#include <iostream>

#include <Logger.h>
#include <Qsolver.h>
#include <D5ElimSolver.h>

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

void unitTests()
{
    UTestQbit utQbit;
    cout << utQbit.run() << endl;
    UTestQbool utQbool;
    cout << utQbool.run() << endl;
    UTestQbin utQbin;
    cout << utQbin.run() << endl;
    UTestQwhole utQwhole;
    cout << utQwhole.run() << endl;
    UTestQint utQint;
    cout << utQint.run() << endl;
    // REVIEW_START: fixed-point quantum types
    UTestQufixed utQufixed;
    cout << utQufixed.run() << endl;
    UTestQfixed utQfixed;
    cout << utQfixed.run() << endl;
    // REVIEW_END
    // REVIEW_START: local circuit solver
    UTestCircuit utCircuit;
    cout << utCircuit.run() << endl;
    // REVIEW_END
    // REVIEW_START: paging, step 1
    UTestPaging utPaging;
    cout << utPaging.run() << endl;
    // REVIEW_END
}

int main(int argc, const char * argv[])
{
    _lf("main");
    Qsolver::Active(D5ElimSolver::Sp(new D5ElimSolver()));

    unitTests();

    _lft("main", "*** END ***");
    return 0;
}
