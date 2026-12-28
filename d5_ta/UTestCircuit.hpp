//
// UTestCircuit.hpp
// d5_ta
//
// REVIEW_START: local circuit solver (new file)

#ifndef UTestCircuit_hpp
#define UTestCircuit_hpp

#include "UTest.h"
#include "UTestSection.h"

using namespace std;

namespace dann5test
{
    // Unit tests of CircuitSolver, the local solver of dann5 circuits: a list
    // of test sections, added by the constructor and run by UTest::runAll()
    class UTestCircuit : public UTest
    {
    public:
        // Adds the circuit solver test sections
        UTestCircuit();

    protected:
        // Provides a unique prefix of the test file name
        virtual string filePrefix() { return "circuit"; };
    };
};
#endif /* UTestCircuit_hpp */
// REVIEW_END
