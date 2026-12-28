//
//  UTestQfixed.cpp
//  d5_ta
//
// REVIEW_START: fixed-point quantum types (new file)
// Unit tests of Qfixed, the quantum signed fixed-point number (Qfixed.h).
// Every example prints its statement, the size of its QUBO and its
// solutions, with an explanation, so the sections can be used as material
// for the Jupyter notebooks.

#include "UTestQfixed.hpp"

#include <Qfixed.h>
#include <Qblock.h>
#include <Qbinder.h>
#include <QuboCompiler.h>
#include <QuboAnalyzer.h>

#include <stdexcept>

using namespace dann5test;
using namespace dann5;
using namespace dann5::ocean;

namespace
{
    // Prints a statement, the number of nodes and branches of its finalized
    // QUBO, and its solutions
    template<class Statement>
    void solveAndShow(ostream& out, Statement statement)
    {
        QuboCompiler compiler;
        statement.compile(compiler);
        QuboAnalyzer analyze(compiler.qubo());
        out << statement << endl << "# of nodes: " << analyze.nodesNo()
            << "\t# of branches: " << analyze.branchesNo() << endl
            << " resulting in :" << endl << statement.solve();
    }
}

template<> void dann5test::InitUTest<Qfixed>::operator()(ostream& out)
{
    out << "A Q fixed-point number is a Q integer (two's complement) with an"
        << endl << "implicit binary point: its value is (the Q integer of its Q"
        << endl << "bits) / 2^fraction. As for Qint, the integer Q bits printed"
        << endl << "include the sign Q bit." << endl << endl;

    Qfixed x(2, 2, "x");
    out << "Qfixed x(2, 2, \"x\") is unknown, with 2 integer Q bits, a sign Q bit"
        << endl << "and 2 fraction Q bits, so it holds -4.00 to 3.75 in steps of 0.25:"
        << endl << " toString() => " << x.toString() << endl
        << " toString(true) => " << x.toString(true) << endl
        << " fraction() => " << x.fraction() << ", noqbs() => " << x.noqbs()
        << endl << endl;

    Qfixed a("a", 2.5), n("n", -1.25), h("h", -0.5), z("z", 0.0);
    out << "A known value gets the fewest Q bits that hold it exactly, sign"
        << endl << "included:" << endl
        << " Qfixed a(\"a\", 2.5) => " << a.toString() << " = "
        << a.toString(true) << " (010.1)" << endl
        << " Qfixed n(\"n\", -1.25) => " << n.toString() << " = "
        << n.toString(true) << " (10.11: -2 + 0.5 + 0.25)" << endl
        << " Qfixed h(\"h\", -0.5) => " << h.toString() << " = "
        << h.toString(true) << endl
        << " Qfixed z(\"z\", 0.0) => " << z.toString() << " = "
        << z.toString(true) << endl << endl;

    out << "A value binary can't hold exactly is an error, unless the fraction"
        << endl << "Q bits are given:" << endl;
    try
    {
        Qfixed bad("b", -2.3);
        out << " no error for " << bad << endl;
    }
    catch (invalid_argument& e)
    {
        out << " Qfixed b(\"b\", -2.3) => " << e.what() << endl;
    }
    Qfixed b4("b", -2.3, 4);
    out << " Qfixed b(\"b\", -2.3, 4) => " << b4 << " = " << b4.toString(true)
        << endl << endl;

    Qint k("k", -3);
    Qfixed fk(k);
    out << "A Qint is a fixed-point number with 0 fraction Q bits:" << endl
        << " Qfixed(" << k << ") => " << fk << " = " << fk.toString(true)
        << endl;
}

template<> void dann5test::ArithmeticUTest<Qfixed>::operator()(ostream& out)
{
    Qfixed x(1, 2, "x"), y(1, 1, "y"), r("r", -1.25);
    out << "Signed addition aligns the binary points as Qufixed does (y-2 = 0)"
        << endl << "and sign extends the operands:" << endl;
    solveAndShow(out, x + y == r);
    out << endl;

    Qufixed u(1, 1, "u");
    out << "Any signed operand makes the result signed: the unsigned u gets a"
        << endl << "0 sign Q bit on top (u1 = 0) and the sum is a Qfixed:" << endl;
    solveAndShow(out, x + u == r);
    out << endl;

    Qint k(1, "k");
    Qfixed m("m", 0.75);
    out << "A Qint is a Qfixed with 0 fraction Q bits:" << endl;
    solveAndShow(out, x - k == m);
    out << endl;

    Qfixed p("p", -0.75);
    out << "Multiplication is exact, signed: x * y with 2 + 1 fraction Q bits:"
        << endl;
    solveAndShow(out, x * y == p);
    out << endl;

    Qfixed n("n", -1.5), dv("dv", 0.5);
    Qfixed qt(2, 1, "qt");
    out << "Division n / dv = qt means n == qt * dv:" << endl;
    solveAndShow(out, qt = n / dv);
}

template<> void dann5test::ArithmeticCompromiseUTest<Qfixed>::operator()(ostream& out)
{
    Qfixed x(1, 2, "x"), third("third", -1.0);
    Qint three("three", 3);
    out << "3 * x == -1 has no exact solution: -1/3 has an endless binary"
        << endl << "fraction (-0.010101...). The solver returns its best"
        << endl << "compromise and valid() is false:" << endl;
    solveAndShow(out, three * x == third);
    out << UTestSection::Validity() << endl;
    out << "The exact formulation states the tolerance; see Comparison"
        << endl << "Expressions: -1.25 <= 3 * x <= -0.75." << endl;
}

template<> void dann5test::ComparisonUTest<Qfixed>::operator()(ostream& out)
{
    Qfixed x(1, 1, "x"), y(1, 2, "y");
    out << "Signed comparison: negative values are smaller than positive ones"
        << endl << "(x and y are compared with the sign Q bit inverted):" << endl;
    Qfixed zero("zero", 0.0);
    Qblock xy;
    xy = x < y, y < zero;
    solveAndShow(out, xy);
    out << endl;

    Qfixed s(1, 2, "s"), lo("lo", -1.25), hi("hi", -0.75);
    Qint three("three", 3);
    out << "-1/3 with a stated tolerance: the values of s with 3 * s within"
        << endl << "-1.25 .. -0.75 (exact, unlike 3 * x == -1 in Arithmetic"
        << endl << "Expressions: compromise):" << endl;
    Qblock third;
    third = three * s >= lo, three * s <= hi;
    solveAndShow(out, third);
}

template<> void dann5test::AssignmentUTest<Qfixed>::operator()(ostream& out)
{
    Qfixed x(1, 2, "x"), y(1, 1, "y"), r(2, 2, "r"), m("m", -2.0);
    out << "An assignment keeps the assignee's declared widths:" << endl;
    Qblock sum;
    sum = r = x + y, r == m;
    solveAndShow(out, sum);
    out << endl;

    Qfixed r1(2, 1, "r1");
    out << "r1 has 1 fraction Q bit, fewer than x + y, so assigning is an"
        << endl << "error:" << endl;
    try
    {
        Qassign<Qfixed> dropped = r1 = x + y;
        out << " no error for " << dropped << endl;
    }
    catch (invalid_argument& e)
    {
        out << " r1 = x + y => " << e.what() << endl;
    }
}

// REVIEW_START: precision of fixed-point results (Voya, 28 Dec)
template<> void dann5test::PrecisionUTest<Qfixed>::operator()(ostream& out)
{
    Qfixed s(1, 2, "s"), t(1, 1, "t"), m("m", -1.0);
    out << "Truncation rounds down, towards -infinity for negative values:"
        << endl << "truncate(s * t, 1) == -1 finds the products from -1 up to (not"
        << endl << "including) -0.5, e.g. -0.875 = -1.75 * 0.5:" << endl;
    solveAndShow(out, truncate(s * t, 1) == m);
    out << endl;

    out << "round(s * t, 1) == -1 finds the products from -1.25 up to (not"
        << endl << "including) -0.75 (half up: -1.25 rounds to -1):" << endl;
    solveAndShow(out, round(s * t, 1) == m);
    out << endl;

    Qfixed r(2, 1, "r"), half("h", -0.5);
    out << "r.truncating() = s * t assigns the product truncated to r's 1"
        << endl << "fraction Q bit:" << endl;
    Qblock truncated;
    truncated = r.truncating() = s * t, r == half;
    solveAndShow(out, truncated);
}
// REVIEW_END

UTestQfixed::UTestQfixed()
{
    add(make_shared<InitUTest<Qfixed>>());
    add(make_shared<ArithmeticUTest<Qfixed>>());
    add(make_shared<ArithmeticCompromiseUTest<Qfixed>>());
    add(make_shared<ComparisonUTest<Qfixed>>());
    add(make_shared<AssignmentUTest<Qfixed>>());
    add(make_shared<PrecisionUTest<Qfixed>>()); // REVIEW: precision
}
// REVIEW_END
