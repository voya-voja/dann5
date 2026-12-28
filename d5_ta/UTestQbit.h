//
//  UTestQbit.h
//  d5o_ta_Xc
//
//  Created by Nebojsa Vojinovic on 2022-12-13.
//

#ifndef UTestQbit_h
#define UTestQbit_h

#include "UTest.h"
#include "UTestSection.h" // REVIEW: unit-test sections

using namespace std;

namespace dann5test
{
    // Unit tests of Qbit operations
    // REVIEW_START: unit-test sections as function objects
    // Unit tests of Qbit: a list of test sections (see UTestSection.h),
    // added by the constructor and run by UTest::runAll()
    class UTestQbit : public UTest
    {
    public:
        // Adds the Qbit test sections
        UTestQbit();

    protected:
        // Provides a unique prefix of the test file name
        virtual string filePrefix() { return "qbit"; };
    };
    // REVIEW_END
};

#endif /* UTestQbit_h */
