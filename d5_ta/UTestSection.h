#pragma once
//
//  UTestSection.h
//  d5_ta
//
// REVIEW_START: unit-test sections as function objects (new file)
// A unit test (UTest) is a list of test sections. Each section is a function
// object: a class with a title and an operator() that writes the section's
// output. A kind of section is a class template over the quantum type, e.g.
// InitUTest<Qbin> or BitwiseUTest<Qwhole>:
//  - a body shared by several types is the template's generic operator(),
//    defined once (see UTestSection.cpp, BitwiseUTest for Qwhole and Qint);
//  - a type-specific body is an explicit specialization, defined in the
//    type's test file, e.g. template<> void InitUTest<Qbin>::operator()(...)
// To extend the tests of a type, write a new section and add it in the
// type's UTest constructor: add(make_shared<NewUTest<Qbin>>());
// Each group of operations has two sections: <Kind>UTest with statements that
// have exact solutions, and <Kind>CompromiseUTest with statements that cannot
// have one (the solver's best compromise, valid() false).
//

#ifndef UTestSection_h
#define UTestSection_h

#include <iostream>
#include <memory>
#include <string>

using namespace std;

namespace dann5 {
    class Qwhole;
    class Qint;
};

namespace dann5test
{
    // A unit-test section: a function object with a title
    class UTestSection
    {
    public:
        typedef shared_ptr<UTestSection> Sp;

        virtual ~UTestSection() {};

        // The section title, written in the " --- <title> ----" header line
        // and used to match the section with the baseline
        virtual string title() const = 0;

        // Runs the section, writing its output
        virtual void operator()(ostream& out) = 0;

        // Returns " valid: true" or " valid: false": whether the last solved
        // statement had an exact solution (Qsolver::Active()->valid()). A
        // compromise test writes it after its solutions; the baseline
        // compares it, not the solutions (they depend on the solver).
        static string Validity();
    };

    // Declares a kind of test section: a class template over the quantum type
    // with a fixed title. The body, operator(), is defined generically or as
    // an explicit specialization per type.
#define D5_UTEST_SECTION(Name, Title)                                      \
    template <typename Q_Type>                                             \
    class Name : public UTestSection                                       \
    {                                                                      \
    public:                                                                \
        virtual string title() const { return Title; };                    \
        virtual void operator()(ostream& out);                             \
    };

    // Declares the two test sections of a group of operations:
    //  - <Kind>UTest, titled Title: "exact" tests, statements that have exact
    //    solutions (including those that fail now and are meant to be fixed);
    //  - <Kind>CompromiseUTest, titled Title + ": compromise": statements that
    //    cannot have an exact solution; the solver returns its best compromise
    //    and valid() must be false (see UTestSection::Validity()).
#define D5_UTEST_SECTIONS(Kind, Title)                                     \
    D5_UTEST_SECTION(Kind##UTest, Title)                                   \
    D5_UTEST_SECTION(Kind##CompromiseUTest, Title ": compromise")

    D5_UTEST_SECTIONS(Init,            "Initializations")
    D5_UTEST_SECTIONS(Qnary,           "Test Qnary")
    D5_UTEST_SECTIONS(Bitwise,         "Bitwise Expressions")
    D5_UTEST_SECTIONS(Logical,         "Logical Expressions")
    D5_UTEST_SECTIONS(Arithmetic,      "Arithmetic Expressions")
    D5_UTEST_SECTIONS(Comparison,      "Comparison Expressions")
    D5_UTEST_SECTIONS(ComparisonLogic, "Comparison Logic")
    D5_UTEST_SECTIONS(Assignment,      "Assignments")
    D5_UTEST_SECTIONS(EqAssign,        "Equal Expressions vs. Assignments")
    D5_UTEST_SECTIONS(FriendsEnemies,  "Friends & enemies problem")
    D5_UTEST_SECTIONS(Vertex,          "Vertex problem")
    D5_UTEST_SECTIONS(Factorial,       "Factorial")
    // REVIEW: fixed-point precision: truncation, rounding, division
    D5_UTEST_SECTIONS(Precision,       "Precision: truncation, rounding, division")
    // REVIEW: modulo, moved from d5_ta.cpp (simpleModTest, modTest)
    D5_UTEST_SECTIONS(Modulo,          "Modulo")

#undef D5_UTEST_SECTIONS
#undef D5_UTEST_SECTION

    // The generic bodies are defined in UTestSection.cpp for these types
    extern template class BitwiseUTest<dann5::Qwhole>;
    extern template class BitwiseUTest<dann5::Qint>;
};

#endif // UTestSection_h
// REVIEW_END
