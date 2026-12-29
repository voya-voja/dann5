//
// UTestPaging.hpp
// d5_ta
//
// REVIEW_START: paging, step 1 (new file)

#ifndef UTestPaging_hpp
#define UTestPaging_hpp

#include "UTest.h"
#include "UTestSection.h"

using namespace std;

namespace dann5test
{
    // Unit tests of QubosCompiler, which splits a quantum statement into
    // pages, i.e. sub-QUBOs of a limited number of nodes: a list of test
    // sections, added by the constructor and run by UTest::runAll()
    class UTestPaging : public UTest
    {
    public:
        // Adds the paging test sections
        UTestPaging();

    protected:
        // Provides a unique prefix of the test file name
        virtual string filePrefix() { return "paging"; };
    };
};
#endif /* UTestPaging_hpp */
// REVIEW_END
