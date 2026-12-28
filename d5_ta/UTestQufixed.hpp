//
// UTestQufixed.hpp
// d5_ta
//
// REVIEW_START: fixed-point quantum types (new file)

#ifndef UTestQufixed_hpp
#define UTestQufixed_hpp

#include "UTest.h"
#include "UTestSection.h"

using namespace std;

namespace dann5test
{
    // Unit tests of Qufixed: a list of test sections (see UTestSection.h),
    // added by the constructor and run by UTest::runAll()
    class UTestQufixed : public UTest
    {
    public:
        // Adds the Qufixed test sections
        UTestQufixed();

    protected:
        // Provides a unique prefix of the test file name
        virtual string filePrefix() { return "qufixed"; };
    };
};
#endif /* UTestQufixed_hpp */
// REVIEW_END
