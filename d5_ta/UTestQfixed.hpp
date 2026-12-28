//
// UTestQfixed.hpp
// d5_ta
//
// REVIEW_START: fixed-point quantum types (new file)

#ifndef UTestQfixed_hpp
#define UTestQfixed_hpp

#include "UTest.h"
#include "UTestSection.h"

using namespace std;

namespace dann5test
{
    // Unit tests of Qfixed: a list of test sections (see UTestSection.h),
    // added by the constructor and run by UTest::runAll()
    class UTestQfixed : public UTest
    {
    public:
        // Adds the Qfixed test sections
        UTestQfixed();

    protected:
        // Provides a unique prefix of the test file name
        virtual string filePrefix() { return "qfixed"; };
    };
};
#endif /* UTestQfixed_hpp */
// REVIEW_END
