//
// UTestQwhole.hpp
// d5o_ta
//

#ifndef UTestQwhole_hpp
#define UTestQwhole_hpp

#include "UTest.h"
#include "UTestSection.h" // REVIEW: unit-test sections

using namespace std;

namespace dann5test
{
    // Unit tests of Qwhole operations
    // REVIEW_START: unit-test sections as function objects
    // Unit tests of Qwhole: a list of test sections (see UTestSection.h),
    // added by the constructor and run by UTest::runAll()
    class UTestQwhole : public UTest
    {
    public:
        // Adds the Qwhole test sections
        UTestQwhole();

    protected:
        // Provides a unique prefix of the test file name
        virtual string filePrefix() { return "qwhole"; };
    };

    // Qwhole test section 'Prime numbers'
    class QwholePrimeUTest : public UTestSection
    {
    public:
        virtual string title() const { return "Prime numbers"; };
        virtual void operator()(ostream& out);
    private:
        void p3_s2t(ostream& out);
        void p5_s4t(ostream& out);
        void p1_s8t(ostream& out);
        void p1_s16t(ostream& out);
        void p1_s8st8t(ostream& out);
        void p7_s4st2t(ostream& out);
    };

    // Qwhole test section 'Prime numbers (6 * Qwhole +/- 1) algorithm'
    class QwholePrime6UTest : public UTestSection
    {
    public:
        virtual string title() const { return "Prime numbers (6 * Qwhole +/- 1) algorithm"; };
        virtual void operator()(ostream& out);
    private:
        void p6sm1(ostream& out);
        void pp1e6s(ostream& out);
        void p6sp1(ostream& out);
    };
    // REVIEW_END
};
#endif /* UTestQwhole_hpp */
