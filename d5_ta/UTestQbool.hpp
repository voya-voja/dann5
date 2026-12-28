//
//  UTestQbool.hpp
//  d5o_ta_Xc
//
//  Created by Nebojsa Vojinovic on 2022-12-23.
//

#ifndef UTestQbool_hpp
#define UTestQbool_hpp

#include "UTest.h"
#include "UTestSection.h" // REVIEW: unit-test sections

using namespace std;

namespace dann5test
{
    // Unit tests of Qbit operations
    // REVIEW_START: unit-test sections as function objects
    // Unit tests of Qbool: a list of test sections (see UTestSection.h),
    // added by the constructor and run by UTest::runAll()
    class UTestQbool : public UTest
    {
    public:
        // Adds the Qbool test sections
        UTestQbool();

    protected:
        // Provides a unique prefix of the test file name
        virtual string filePrefix() { return "qbool"; };
    };
    // REVIEW_END
};

#endif /* UTestQbool_hpp */
