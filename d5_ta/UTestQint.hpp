//
// UTestQint.hpp
// d5o_ta
//

#ifndef UTestQint_hpp
#define UTestQint_hpp

#include "UTest.h"
#include "UTestSection.h" // REVIEW: unit-test sections

using namespace std;

namespace dann5test
{
    // Unit tests of Qint operations
    // REVIEW_START: unit-test sections as function objects
    // Unit tests of Qint: a list of test sections (see UTestSection.h),
    // added by the constructor and run by UTest::runAll()
    class UTestQint : public UTest
    {
    public:
        // Adds the Qint test sections
        UTestQint();

    protected:
        // Provides a unique prefix of the test file name
        virtual string filePrefix() { return "qint"; };
    };
    // REVIEW_END
};
#endif /* UTestQint_hpp */
