//
//  UTestQbin.hpp
//  d5o_ta
//
//  Created by Nebojsa Vojinovic on 2022-12-24.
//

#ifndef UTestQbin_hpp
#define UTestQbin_hpp

#include "UTest.h"
#include "UTestSection.h" // REVIEW: unit-test sections

using namespace std;

namespace dann5test
{
    // Unit tests of Qbin operations
    // REVIEW_START: unit-test sections as function objects
    // Unit tests of Qbin: a list of test sections (see UTestSection.h),
    // added by the constructor and run by UTest::runAll()
    class UTestQbin : public UTest
    {
    public:
        // Adds the Qbin test sections
        UTestQbin();

    protected:
        // Provides a unique prefix of the test file name
        virtual string filePrefix() { return "qbin"; };
    };
    // REVIEW_END
};

#endif /* UTestQbin_hpp */
