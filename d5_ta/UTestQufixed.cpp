//
//  UTestQufixed.cpp
//  d5_ta
//
// REVIEW_START: fixed-point quantum types (new file)
// Unit tests of Qufixed, the quantum unsigned fixed-point number (Qufixed.h).
// Every example prints its statement, the size of its QUBO and its
// solutions, with an explanation, so the sections can be used as material
// for the Jupyter notebooks.

#include "UTestQufixed.hpp"

#include <Qufixed.h>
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

template<> void dann5test::InitUTest<Qufixed>::operator()(ostream& out)
{
    out << "A Q unsigned fixed-point number is a Q whole with an implicit binary"
        << endl << "point: its value is (the Q whole of its Q bits) / 2^fraction."
        << endl << "Fraction Q bits count halves, quarters, eighths, ..., and the Q"
        << endl << "bits are named through the binary point: x-1 is 1/2, x0 is 1."
        << endl << endl;

    Qufixed x(2, 3, "x");
    out << "Qufixed x(2, 3, \"x\") is unknown, with 2 integer and 3 fraction Q bits,"
        << endl << "so it holds 0.000 to 3.875 in steps of 0.125:" << endl
        << " toString() => " << x.toString() << endl
        << " toString(true) => " << x.toString(true) << endl
        << " fraction() => " << x.fraction() << ", noqbs() => " << x.noqbs()
        << endl << endl;

    Qufixed a("a", 2.5), q("q", 0.25), six("six", 6);
    out << "A known value gets the fewest Q bits that hold it exactly, as a"
        << endl << "known Qwhole does:" << endl
        << " Qufixed a(\"a\", 2.5) => " << a.toString() << " = "
        << a.toString(true) << " (10.1 in binary)" << endl
        << " Qufixed q(\"q\", 0.25) => " << q.toString() << " = "
        << q.toString(true) << endl
        << " Qufixed six(\"six\", 6) => " << six.toString() << " = "
        << six.toString(true) << endl << endl;

    out << "Binary can't hold 2.3 exactly: 2.3 is 10.0100110011... in binary,"
        << endl << "a fraction that never ends. A known value that would need"
        << endl << "rounding is an error, so the rounding is never silent:" << endl;
    try
    {
        Qufixed bad("b", 2.3);
        out << " no error for " << bad << endl;
    }
    catch (invalid_argument& e)
    {
        out << " Qufixed b(\"b\", 2.3) => " << e.what() << endl;
    }
    Qufixed b2("b", 2.3, 2), b4("b", 2.3, 4), b8("b", 2.3, 8);
    out << "With the fraction Q bits given, it holds the nearest value:" << endl
        << " Qufixed b(\"b\", 2.3, 2) => " << b2 << ", error "
        << 2.3 - double(b2) << endl
        << " Qufixed b(\"b\", 2.3, 4) => " << b4 << ", error "
        << 2.3 - double(b4) << endl
        << " Qufixed b(\"b\", 2.3, 8) => " << b8 << ", error "
        << 2.3 - double(b8) << endl << endl;

    Qwhole w("w", 5);
    Qufixed fw(w);
    out << "A Qwhole is a fixed-point number with 0 fraction Q bits:" << endl
        << " Qufixed(" << w << ") => " << fw << " = " << fw.toString(true)
        << endl;
}

template<> void dann5test::ArithmeticUTest<Qufixed>::operator()(ostream& out)
{
    Qufixed x(2, 2, "x"), y(2, 1, "y"), r("r", 4.5);
    out << "Addition aligns the binary points: y has 1 fraction Q bit and x"
        << endl << "has 2, so y gets a 0 Q bit below its binary point (y-2 = 0)."
        << endl << "That costs nothing: it is a known 0, not a new node. The sum"
        << endl << "has the finer fraction, 2 Q bits:" << endl;
    solveAndShow(out, x + y == r);
    out << endl;

    Qwhole w(2, "w");
    out << "A Qwhole mixes with fixed-point numbers as a fixed-point number"
        << endl << "with 0 fraction Q bits; the result is a Qufixed:" << endl;
    solveAndShow(out, x + w == r);
    out << endl;

    Qufixed d("d", 0.75);
    out << "Subtraction x - y = d means x == d + y, as for Qwhole:" << endl;
    solveAndShow(out, x - y == d);
    out << endl;

    Qufixed p("p", 4.5);
    out << "Multiplication is exact: the product of numbers with 2 and 1"
        << endl << "fraction Q bits has 3 fraction Q bits (0.25 * 0.5 = 0.125):"
        << endl;
    solveAndShow(out, x * y == p);
    out << endl;

    Qufixed n("n", 1.5), dv("dv", 0.5);
    Qufixed qt(2, 1, "qt");
    out << "Division n / dv = qt means n == qt * dv, exact in the declared"
        << endl << "precision; the quotient gets the finer fraction of n and dv:"
        << endl;
    solveAndShow(out, qt = n / dv);
    out << endl;

    // REVIEW_START: aligning an expression, three versions (Voya, 28 Dec)
    Qwhole u(2, "u"), v(1, "v");
    Qufixed s("s", 2.5);
    out << "Lesson: three formulations of u + v + y == 2.5 with the same"
        << endl << "solutions and different QUBOs. y has 1 fraction Q bit, u + v"
        << endl << "has 0, so u + v has to be shifted one place to line up with y."
        << endl << endl;

    out << "Version 1, as the programmer writes it. An expression's result is"
        << endl << "computed by gates, so a 0 Q bit can't simply be added below it;"
        << endl << "dann5 multiplies it by _2 (printed in the statement). A planned"
        << endl << "free shift for expressions would make this as cheap as version 2"
        << endl << "and change this block's printout and node count:" << endl;
    {
        Qexpr<Qufixed> uvy = (u + v) + y == s;
        QuboCompiler compiler;
        uvy.compile(compiler);
        QuboAnalyzer analyze(compiler.qubo());
        Qbinder results(uvy.compute());
        results = u, v, y;
        out << uvy << endl << "# of nodes: " << analyze.nodesNo()
            << "\t# of branches: " << analyze.branchesNo() << endl
            << " resulting in :" << endl << results << endl;
    }

    Qufixed t(3, 0, "t");
    out << "Version 2, through a variable: t = u + v is a variable, and a"
        << endl << "variable is shifted for free with a known 0 Q bit (t-1 = 0):"
        << endl;
    {
        Qblock tBlock;
        tBlock = t = u + v, t + y == s;
        QuboCompiler compiler;
        tBlock.compile(compiler);
        QuboAnalyzer analyze(compiler.qubo());
        Qevaluations evaluations = tBlock.compute();
        Qbinder results(evaluations);
        results = u, v, t, y;
        out << tBlock << endl << "# of nodes: " << analyze.nodesNo()
            << "\t# of branches: " << analyze.branchesNo() << endl
            << " resulting in :" << endl << results << endl;
    }

    Qufixed one("one", 1.0, 1);
    out << "Version 3, the shift written as a multiplication: one is 1.0 with"
        << endl << "1 fraction Q bit, so (u + v) * one has 1 fraction Q bit and the"
        << endl << "same value as u + v. This builds the multiplier explicitly,"
        << endl << "whatever dann5 does for version 1:" << endl;
    {
        Qexpr<Qufixed> uvOne = (u + v) * one + y == s;
        QuboCompiler compiler;
        uvOne.compile(compiler);
        QuboAnalyzer analyze(compiler.qubo());
        Qbinder results(uvOne.compute());
        results = u, v, y;
        out << uvOne << endl << "# of nodes: " << analyze.nodesNo()
            << "\t# of branches: " << analyze.branchesNo() << endl
            << " resulting in :" << endl << results << endl;
    }
    // REVIEW_END
}

template<> void dann5test::ArithmeticCompromiseUTest<Qufixed>::operator()(ostream& out)
{
    Qufixed x(1, 3, "x"), two("two", 2.0);
    out << "x * x == 2 has no exact solution: the square root of 2 has an"
        << endl << "endless binary fraction, so no x with 3 fraction Q bits squares"
        << endl << "to exactly 2. The solver returns its best compromise and valid()"
        << endl << "is false:" << endl;
    solveAndShow(out, x * x == two);
    out << UTestSection::Validity() << endl;
    out << "The exact formulation states the tolerance explicitly; see"
        << endl << "Comparison Expressions: 1.75 <= x * x <= 2.25." << endl;
}

template<> void dann5test::ComparisonUTest<Qufixed>::operator()(ostream& out)
{
    Qufixed x(2, 2, "x"), y(2, 1, "y");
    out << "Comparisons align the binary points like addition: x < y" << endl
        << "compares x with 2 fraction Q bits and y with 1 (y-2 = 0):" << endl;
    Qufixed limit("limit", 1.0);
    Qblock xy;
    xy = x < y, y < limit;
    solveAndShow(out, xy);
    out << endl;

    Qufixed s(1, 3, "s"), lo("lo", 1.75), hi("hi", 2.25);
    out << "The square root of 2 with a stated tolerance: the solutions are"
        << endl << "the values of s whose square is within 1.75 .. 2.25 (exact,"
        << endl << "unlike x * x == 2 in Arithmetic Expressions: compromise):"
        << endl;
    Qblock root;
    root = s * s >= lo, s * s <= hi;
    solveAndShow(out, root);
}

template<> void dann5test::AssignmentUTest<Qufixed>::operator()(ostream& out)
{
    Qufixed x(2, 2, "x"), y(2, 1, "y"), r(3, 2, "r"), m("m", 3.0);
    out << "An assignment keeps the assignee's declared widths. r has 2"
        << endl << "fraction Q bits, as x + y has:" << endl;
    Qblock sum;
    sum = r = x + y, r == m;
    solveAndShow(out, sum);
    out << endl;

    Qufixed r3(3, 3, "r3"), y15("y15", 1.5);
    out << "r3 has 3 fraction Q bits, more than x + y15. The sum is aligned to"
        << endl << "r3 by multiplying it by _2, which costs nodes:" << endl;
    solveAndShow(out, r3 = x + y15);
    out << endl;

    Qufixed r1(3, 1, "r1");
    out << "r1 has 1 fraction Q bit, fewer than x + y. Assigning would drop a"
        << endl << "fraction Q bit, so it is an error:" << endl;
    try
    {
        Qassign<Qufixed> dropped = r1 = x + y;
        out << " no error for " << dropped << endl;
    }
    catch (invalid_argument& e)
    {
        out << " r1 = x + y => " << e.what() << endl;
    }
}

// REVIEW_START: precision of fixed-point results (Voya, 28 Dec)
template<> void dann5test::PrecisionUTest<Qufixed>::operator()(ostream& out)
{
    Qufixed x(2, 2, "x"), y(2, 1, "y"), p("p", 3.0);
    out << "Multiplication is exact by default: the product of numbers with 2"
        << endl << "and 1 fraction Q bits has 3. x * y == 3 finds the products that"
        << endl << "are exactly 3:" << endl;
    solveAndShow(out, x * y == p);
    out << endl;

    out << "truncate(x * y, 2) keeps 2 fraction Q bits and drops the rest"
        << endl << "(rounds down), so it also finds 1.25 * 2.5 = 3.125. It is a"
        << endl << "subtraction x * y - _rest with a new unknown 0 <= _rest < 0.25;"
        << endl << "the truncated value's Q bits below 0.25 are known 0:" << endl;
    solveAndShow(out, truncate(x * y, 2) == p);
    out << endl;

    out << "round(x * y, 2) rounds half up: it adds 0.125 (_half3) and then"
        << endl << "truncates, so products from 2.875 up to (not including) 3.125"
        << endl << "round to 3:" << endl;
    solveAndShow(out, round(x * y, 2) == p);
    out << endl;

    Qufixed r(3, 2, "r");
    out << "Assigning x * y to r, which has 2 fraction Q bits, would drop a"
        << endl << "fraction Q bit, so it is an error; the message names the fix:"
        << endl;
    try
    {
        Qassign<Qufixed> dropped = r = x * y;
        out << " no error for " << dropped << endl;
    }
    catch (invalid_argument& e)
    {
        out << " r = x * y => " << e.what() << endl;
    }
    Qufixed three("three", 3.0);
    out << "r.rounding() = x * y assigns the product rounded to r's 2 fraction"
        << endl << "Q bits (r.truncating() = x * y truncates):" << endl;
    Qblock rounded;
    rounded = r.rounding() = x * y, r == three;
    solveAndShow(out, rounded);
    out << endl;

    Qufixed n(2, 2, "n"), d("d", 1.5), q(2, 1, "q");
    out << "An assigned quotient uses the assignee's fraction Q bits: q has 1,"
        << endl << "so q = n / 1.5 finds every n that 1.5 times a q with 1 fraction"
        << endl << "Q bit gives (n == q * 1.5):" << endl;
    solveAndShow(out, q = n / d);
}

template<> void dann5test::PrecisionCompromiseUTest<Qufixed>::operator()(ostream& out)
{
    Qufixed q0(2, 0, "q0"), n75("n", 0.75), d50("d", 0.5);
    out << "An assigned quotient uses the assignee's fraction Q bits. q0 is a"
        << endl << "whole number, so q0 = 0.75 / 0.5 = 1.5 has no exact solution;"
        << endl << "the solver returns its best compromise and valid() is false."
        << endl << "Declare q0 with a fraction Q bit, Qufixed(2, 1, \"q0\"), to get 1.5:"
        << endl;
    solveAndShow(out, q0 = n75 / d50);
    out << UTestSection::Validity() << endl;
}
// REVIEW_END

UTestQufixed::UTestQufixed()
{
    add(make_shared<InitUTest<Qufixed>>());
    add(make_shared<ArithmeticUTest<Qufixed>>());
    add(make_shared<ArithmeticCompromiseUTest<Qufixed>>());
    add(make_shared<ComparisonUTest<Qufixed>>());
    add(make_shared<AssignmentUTest<Qufixed>>());
    add(make_shared<PrecisionUTest<Qufixed>>()); // REVIEW: precision
    add(make_shared<PrecisionCompromiseUTest<Qufixed>>()); // REVIEW: precision
}
// REVIEW_END
