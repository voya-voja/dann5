//
//  UTestQbin.cpp
//  d5o_ta_Xc
//
//  Created by Nebojsa Vojinovic on 2022-12-24.
//

#include "UTestQbin.hpp"

#include <Qbin.h>
#include <Qblock.h>
#include <Qbinder.h>
#include <Qubo.h>
#include <QuboCompiler.h>
#include <QuboAnalyzer.h>
#include <D5QuboSolver.h>

using namespace dann5test;

using namespace dann5;
using namespace dann5::ocean;
#include "UTestSection.h" // REVIEW: unit-test sections

// REVIEW_START: unit-test sections as function objects
// Each test method of this suite became the operator() of a section
// (see UTestSection.h); the bodies are unchanged. The constructor adds
// the sections in the order runAll() ran them.

template<> void dann5test::InitUTest<Qbin>::operator()(ostream& out)
{
    // Default constructor initializes Q bin with an empty id and superposition value
    // Initialize Q bin with a given id and superposition value
    Qbin dcQbin, idQbin("id");
    out << "Qbin default constructor: " << dcQbin.toString()
        << ", creates an object with empty id, i.e. '', 0 qbits, and value 0."
        << endl << "Qbin with an id in quantum space as 'id' will be represented as " << idQbin.toString()
        << ", i.e. it has 0 qbits and value 0, too." << endl;
    
    Qbin size3(3, "size3");
    out << "Qbin 'size3' is unknown and has 3 Qbits:" << endl;
    out << " toString() => " << size3.toString() << endl
        << " toString(false, 0) => " << size3.toString(false, 0) << endl
        << " toString(true) => " << size3.toString(true) << endl
        << " toString(true, 0) => " << size3.toString(true, 0) << endl;
        
    // Initialize Q bin with a given id and value.
    // If value is different from 0 or 1, Qbin into superposition state
    Qbin oct10("octal10", 010), dec5("dec5", 5), bin6("bin6", 0b110),
        hexA("hexA", 0xA);
    out << "For 'octal10' set to value 010:" << endl;
    out << " toString() => " << oct10.toString() << endl
        << " toString(true) => " << oct10.toString(true) << endl
        << " toString(true, 3) => " << oct10.toString(true, 3) << endl;
    out << "For 'dec5' set to value 5:" << endl;
    out << " toString() => " << dec5.toString() << endl
        << " toString(true) => " << dec5.toString(true)
        << endl << " toString(true, 1) => " << dec5.toString(true, 1) << endl;
    out << "For 'bin6' set to value 0b110:" << endl;
    out << " toString() => " << bin6.toString() << endl
        << " toString(true) => " << bin6.toString(true) << endl
        << " toString(true, 2) => " << bin6.toString(true, 2) << endl;
    out << "For 'hexA' set to value 0xA:" << endl;
    out << " toString() => " << hexA.toString() << endl
        << " toString(true) => " << hexA.toString(true) << endl
        << " toString(true, 3) => " << hexA.toString(true, 3) << endl;

    Qbin qBits("bin6qBits", Qbits(bin6));
    out << "Qbits of 'bin6' have been used to construct '"
        << qBits.toString() << endl;

    Qbin cQbin(hexA);
    out << "A copy of 'hexA' has id '" << cQbin.id() << "' and value "
        << Bits(cQbin) << endl;
}

template<> void dann5test::QnaryUTest<Qbin>::operator()(ostream& out)
{
    Qbin hexA("hexA", 0xA);
    hexA[1].value(4);
    out << "After 1st qbit of 'hexA' is set to 4 => " << hexA.toString()
        << endl << " decomposed: " << hexA.toString(true) << endl;
    
    hexA[1].value(0);
    out << "After 1st qbit of 'hexA' is set to 0 => " << hexA.toString()
        << endl;
    
    hexA[2].value(cSuperposition);
    out << "After 2nd qbit of 'hexA' is set to S => " << hexA.toString()
        << endl << " decomposed: " << hexA.toString(true) << endl;
    
    out << "All 'hexA' qbits are in superposition? "
        << (hexA.all() ? "true" : "false") << endl;
    out << "Any 'hexA' qbit is 0? "
        << (hexA.any(0) ? "true" : "false") << endl;
    out << "None of 'hexA' qbits is 1? "
        << (hexA.none(1) ? "true" : "false") << endl;
    out << "How many of 'hexA' qbits are 0? "
        << to_string(hexA.count(0)) << endl;
    
    out << "'hexA << size_t(2)', i.e. shift a copy of 'hexA' left for 2 positions: "
        << (hexA << size_t(2))->toString(true) << endl;
    out << "'hexA >> size_t(1)', i.e. shift a copy right for 1 position: "
        << (hexA >> size_t(1))->toString(true) << endl;
    
    hexA >>= size_t(2);
    out << "'hexA >>= size_t(2)', i.e. shift 'hexA' right for 2 positions: "
        << hexA.toString(true) << endl;
    
    hexA <<= size_t(1);
    out << "'hexA <<= size_t(1)', i.e. shift 'hexA' left for 1 position: "
        << hexA.toString(true) << endl;
    
    out << "1 shift left a copy with superposition: "
        << (hexA << cSuperposition)->toString(true) << endl;
    out << "1 shift right a copy with 1: "
        << (hexA >> Qvalue(1))->toString(true) << endl;
    
    hexA >>= Qvalue(0);
    out << "'hexA >>= Qvalue(0)', i.e. 1 shift right 'hexA' with 0: " << hexA.toString(true) << endl;
    
    hexA <<= cSuperposition;
    out << "'hexA <<= cSuperposition', i.e. 1 shift left 'hexA' with superposition: "
        << hexA.toString(true) << endl;
}

template<> void dann5test::AssignmentUTest<Qbin>::operator()(ostream& out)
{
    Qbin r(2, "r"), x(3, "x");
    Qassign<Qbin> qbinAssign = r = x;
    QuboCompiler compiler; qbinAssign.compile(compiler);
    out << "Assignment 'r/2b:U/ = x/3b:U/' creats logic => " << qbinAssign
        << endl << " It's finalized (execution ready) Qubo is '"
        << compiler.qubo() << "'" << endl;
    qbinAssign.solve();
    out << "resulting in solutions:"<< endl << qbinAssign.solutions() << endl;

    qbinAssign = r &= x;
    compiler.reset(); qbinAssign.compile(compiler);
    out << endl << "Assignment 'r &= x' creats logic => " << qbinAssign << endl
        << " It's Qubo is '" << compiler.qubo() << "'" << endl;
    qbinAssign.solve();
    out << "resulting in solutions:" << endl << qbinAssign.solutions() << endl;

    qbinAssign = r |= x;
    compiler.reset(); qbinAssign.compile(compiler);
    out << endl << "Assignment 'r |= x' creats logic => " << qbinAssign << endl
        << " It's Qubo is '" << compiler.qubo() << "'" << endl;
    out << "resulting in solutions:"<< endl << qbinAssign.solve();

    qbinAssign = r ^= x;
    compiler.reset(); qbinAssign.compile(compiler);
    out << endl << "Assignment 'r ^= x' creats logic => " << qbinAssign << endl
        << " It's Qubo is '" << compiler.qubo() << "'" << endl;
    out << "resulting in solutions:"<< endl << qbinAssign.solve();
    
    x.resize(1);
    out << "The order of operations is important in following 4 assignments:"
        << endl;
    Qbin a(1, "a"), b("b", 1), y(1, "y"), z(1, "z"), _0("_0", 0), _1("_1", 1);
    Qassign<Qbin> qbinAssign1 = _1 = (z != (b & x)) | (z != (y ^ _0));
    out << "Assignment 1" << endl << qbinAssign1 << endl
        << " Dann5 virtual code: " << qbinAssign1.toString(true) << endl;
    QuboCompiler noFnalCmplr(false); qbinAssign1.compile(noFnalCmplr);
    out << " It's generic Qubo is '" << noFnalCmplr.qubo() << "'" << endl;
    compiler.reset(); qbinAssign1.compile(compiler);
    qbinAssign1.solve();
    out << " & finalized Qubo is '" << compiler.qubo() << "'" << endl
        << " resulting in :" << endl << qbinAssign1.solutions() << endl;

    Qassign<Qbin> qbinAssign2 = _1 = ((b & x) != z) | (z != (y ^ _0));
    out << "Assignment 2" << endl << qbinAssign2 << endl
        << " Dann5 virtual code: " << qbinAssign2.toString(true) << endl
        << " resulting in :" << endl << qbinAssign2.solve() << endl;
    
    Qassign<Qbin> qbinAssign3 = _1 = ((b & x) != z) | ((y ^ _0) != z);
    out << "Assignment 3" << endl << qbinAssign3 << endl
        << " Dann5 virtual code: " << qbinAssign3.toString(true) << endl
        << " resulting in :" << endl << qbinAssign3.solve() << endl;

    Qassign<Qbin> qbinAssign4 = _1 = (z != (b & x)) | ((y ^ _0) != z);
    out << "Assignment 4" << endl << qbinAssign4 << endl
        << " Dann5 virtual code: " << qbinAssign4.toString(true) << endl
        << " resulting in :" << endl << qbinAssign4.solve() << endl;

    Qassign<Qbin> qbinA4 = _1 = (z.unlike(b & x) | z.unlike(y ^ _0));
    out << "Assignment 4 using unlike operation: " << endl << qbinA4 << endl
        << " decomposed: " << qbinA4.toString(true) << endl;
    compiler.reset(); qbinA4.compile(compiler);
    QuboAnalyzer anlyze(compiler.qubo());
    out << endl << " # of nodes: " << anlyze.nodesNo()  << " # of branches: "
        << anlyze.branchesNo() << endl << " resulting in :" << endl
        << qbinA4.solve();

    Qassign<Qbin> qbinA3 = _1 = ((b & x).unlike(z)) | ((y ^ _0).unlike(z));
    out << "Assignment 3 using unlike operation: " << endl << qbinA3 << endl
        << " decomposed: " << qbinA3.toString(true) << endl
        << qbinA3.solve();
}

template<> void dann5test::BitwiseUTest<Qbin>::operator()(ostream& out)
{
    Qbin x(3, "x"), y("y", 5), _0("_0", 0), _1("_1", 1);

    Qexpr<Qbin> xI = ~x;
    QuboCompiler compiler; xI.compile(compiler);
    out << "Expression '~x', INVERT (not) x is: " << xI << endl
        << " Dann5 virtual code: " << xI.toString(true) << endl
        << " It's Qubo is '" << compiler.qubo() << "'" << endl
        << " resulting in :" << endl << xI.solve() << endl;

    Qexpr<Qbin> qbExpr = x & y;
    compiler.reset(); qbExpr.compile(compiler);
    out << "Expression AND: " << qbExpr << endl
        << " Dann5 virtual code: " << qbExpr.toString(true) << endl
        << " It's Qubo is '" << compiler.qubo() << "'" << endl
        << " resulting in :" << endl << qbExpr.solve() << endl;
    
    qbExpr = x.nand(y);
    compiler.reset(); qbExpr.compile(compiler);
    out << "Expression NAND: " << qbExpr << endl
        << " Dann5 virtual code: " << qbExpr.toString(true) << endl
        << " It's Qubo is '" << compiler.qubo() << "'" << endl
        << " resulting in :" << endl << qbExpr.solve() << endl;

    x.resize(4);
    out << "**** x has been resized to 4 qbits ****" << endl
        << " decomposed: " << x.toString(true) << endl << endl;

    qbExpr = x | y;
    compiler.reset(); qbExpr.compile(compiler);
    out << "Expression OR: " << qbExpr << endl
        << " Dann5 virtual code: " << qbExpr.toString(true) << endl
        << " It's Qubo is '" << compiler.qubo() << "'" << endl
        << " resulting in :" << endl << qbExpr.solve() << endl;

    qbExpr = ~(x | y);
    compiler.reset(); qbExpr.compile(compiler);
    out << "Expression NOT (invert) OR: " << qbExpr << endl
        << " Dann5 virtual code: " << qbExpr.toString(true) << endl
        << " It's Qubo is '" << compiler.qubo() << "'" << endl
        << " resulting in :" << endl << qbExpr.solve() << endl;

    qbExpr = x.nor(y);
    compiler.reset(); qbExpr.compile(compiler);
    out << "Expression NOR: " << qbExpr << endl
        << " Dann5 virtual code: " << qbExpr.toString(true) << endl
        << " It's Qubo is '" << compiler.qubo() << "'" << endl
        << " resulting in :" << endl << qbExpr.solve() << endl;

    x[3].value(1);
    out << "**** x's 3rd qbit is set to 1 ****" << endl
        << " decomposed: " << x.toString(true) << endl << endl;

    qbExpr = x ^ y;
    compiler.reset(); qbExpr.compile(compiler);
    out << "Expression UNLIKE (XOR): " << qbExpr << endl
        << " Dann5 virtual code: " << qbExpr.toString(true) << endl
        << " It's Qubo is '" << compiler.qubo() << "'" << endl
        << " resulting in :" << endl << qbExpr.solve() << endl;

    qbExpr = x.alike(y);
    compiler.reset(); qbExpr.compile(compiler);
    out << "Expression ALIKE (NXOR): " << qbExpr << endl
        << " Dann5 virtual code: " << qbExpr.toString(true) << endl
        << " It's Qubo is '" << compiler.qubo() << "'" << endl
        << " resulting in :" << endl << qbExpr.solve() << endl;

    x.resize(2); y.resize(2);
    out << "**** x & y have been resized to 2 qbits ****" << endl
        << " decomposed: " << x.toString(true) << endl
        << " decomposed: " << y.toString(true) << endl << endl;

    qbExpr = (_1 & (x.nand(y))) ^ (_0.alike(y | x));
    compiler.reset(); qbExpr.compile(compiler);
    QuboCompiler noFnlCmplr(false); qbExpr.compile(noFnlCmplr);
    out << "Complex Expression" << endl << qbExpr << endl
        << " Dann5 virtual code: " << qbExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl
        << " & finalized Qubo is '" << compiler.qubo() << "'" << endl
        << " resulting in :" << endl << qbExpr.solve() << endl;
}

template<> void dann5test::ComparisonUTest<Qbin>::operator()(ostream& out)
{
    Qbin x(3, "x"), y("y", 5), z(3, "z");

    Qexpr<Qbin> xEq = (x == y), xNe = (x != z), xXnYeZ0 = x != y == z,
                    xXnYeZ1= (x != y) == z, xXnYeZ2 = x != (y == z);

    QuboCompiler compiler; xEq.compile(compiler);
    out << xEq.toString() << " decomposed: " << xEq.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl;
    try
    {
        out << xEq.solve() << endl;
    }
    catch (logic_error e)
    {
        out << endl << e.what() << endl;
    }
    compiler.reset(); xNe.compile(compiler);
    out << xNe.toString() << " decomposed: " << xNe.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xNe.solve() << endl;

    Qbinder vars; vars = x, y, z;
    compiler.reset(); xXnYeZ0.compile(compiler);
    // REVIEW_START: print the statement as dann5 built it, with a lesson
    //out << "x != y == z decomposed: " << xXnYeZ0.toString(true) << endl
    out << "x != y == z: C++ gives != and == the same precedence and reads"
        << endl << "them left to right, so x != y == z is (x != y) == z (see"
        << endl << "that example below). Write the parentheses you mean;"
        << endl << "x != (y == z) is the last example." << endl;
    out << xXnYeZ0.toString() << " decomposed: " << xXnYeZ0.toString(true) << endl
    // REVIEW_END
        << "Qubo: " << compiler.qubo() << endl;
    vars.add(xXnYeZ0.compute());
    out << vars << endl;
    vars.reset();
    
    Qexpr<Qbin> xpr((x == z) != y);
    out << xpr << endl << xpr.toString(true) << endl;
    out << xpr.solve() << endl;
    Qexpr<Qbin> xpr1(y != (x == z));
    out << xpr1 << endl << xpr1.toString(true) << endl;
    out << xpr1.solve() << endl << endl << endl;

    /*** CORECT End ***/

    compiler.reset(); xXnYeZ1.compile(compiler);
    out << xXnYeZ1.toString() << " decomposed: " << xXnYeZ1.toString(true)
        << endl << "Qubo: " << compiler.qubo() << endl;
    vars.add(xXnYeZ1.compute());
    out << vars << endl;
    vars.reset();
    compiler.reset(); xXnYeZ2.compile(compiler);
    out << xXnYeZ2.toString() << " decomposed: " << xXnYeZ2.toString(true)
        << endl << "Qubo: " << compiler.qubo() << endl;
    vars.add(xXnYeZ2.compute());
    out << vars << endl;
}

template<> void dann5test::EqAssignUTest<Qbin>::operator()(ostream& out)
{
    // REVIEW_START: Q binary operands are zero extended
    // A shorter Q binary operand is read as 0 beyond its Q bits. With
    // bn0 = 11 (2 Q bits) bit 2 of bnr = 0101 can't be 1: bn0 & bn1 has 0
    // there and (bn2 ^ bn3) == bn4 forces 0 there, as bn4 has 2 Q bits. That
    // version has no exact solution and is in EqAssignCompromiseUTest<Qbin>.
    // With bn0 = 111 there are 3 solutions:
    // (bn1, bn2, bn4) = (100, 0111, 01), (101, 0110, 00), (101, 0111, 01).
    // Incorect
    //Qbin bn0("bn0", 03), bn1(3, "bn1"), bn2(4,"bn2"), bn3("bn3", 0b110),
    //     bn4(2, "bn4"), bnr("bnr", 0x5);
    Qbin bn0("bn0", 0b111), bn1(3, "bn1"), bn2(4,"bn2"), bn3("bn3", 0b110),
         bn4(2, "bn4"), bnr("bnr", 0x5);
    // REVIEW_END
    Qexpr<Qbin> qbinXpr = bnr == ((bn0 & bn1) | ((bn2 ^ bn3) == bn4));
    // REVIEW_START: explanation for the notebooks
    out << "A Q binary operand is extended with 0 Q bits. bnr = 0101 needs" << endl
        << "bit 2 = 1. (bn2 ^ bn3) == bn4 is a constraint: with a 2-qubit bn4" << endl
        << "it forces bits 2 and 3 of bn2 ^ bn3 to 0, and its value is" << endl
        << "bn2 ^ bn3. So bit 2 must come from bn0 & bn1: with bn0 = 111" << endl
        << "(3 Q bits) it can, and there are 3 solutions. Compare bn0 = 11 in" << endl
        << "Equal Expressions vs. Assignments: compromise." << endl;
    // REVIEW_END

    QuboCompiler compiler; qbinXpr.compile(compiler);
    QuboCompiler noFnalCmplr(false); qbinXpr.compile(noFnalCmplr);
    out << endl << qbinXpr << endl << endl
        << qbinXpr.toString(true) << endl;
    out << endl << "*** Generic Qubo ***" << endl << noFnalCmplr.qubo() << endl
        << endl << "*** Finalized Qubo ***" << endl << compiler.qubo() << endl;
    QuboAnalyzer analyze(compiler.qubo());
    out << endl << "# of nodes: " << analyze.nodesNo() << "\t# of branches: "
        << analyze.branchesNo() << endl;
    out << " resulting in :" << endl << qbinXpr.solve() << endl;

    // Incorect
    Qassign<Qbin> qbinAssign = bnr = (bn0 & bn1) | ((bn2 ^ bn3) == bn4);
    
    compiler.reset(); qbinAssign.compile(compiler);
    noFnalCmplr.reset(); qbinAssign.compile(noFnalCmplr);
    out << endl << qbinAssign << endl << endl
        << qbinAssign.toString(true) << endl;
    out << endl << "*** Generic Qubo ***" << endl << noFnalCmplr.qubo() << endl
        << endl << "*** Finalized Qubo ***" << endl << compiler.qubo() << endl;
    QuboAnalyzer analyzeAss(compiler.qubo());
    out << endl << "# of nodes: " << analyzeAss.nodesNo()<< "\t# of branches: "
        << analyzeAss.branchesNo() << endl;
    out << " resulting in :" << endl << qbinAssign.solve() << endl;

    // REVIEW_START: enabled (Voya, 27 Dec 2026): with bn0 = 111 the block works
    // Incorect
    ////Qblock qbinBlck;
    ////{
    ////    qbinBlck = bnr = (bn0 & bn1) | (bn2 ^ bn3),
    ////               (bn2 ^ bn3) == bn4;
    ////}
    ////compiler.reset(); qbinBlck.compile(compiler);
    ////noFnalCmplr.reset(); qbinBlck.compile(noFnalCmplr);
    ////out << endl << qbinBlck << endl << endl
    ////    << qbinBlck.toString(true) << endl;
    ////out << endl << "*** Generic Qubo ***" << endl << noFnalCmplr.qubo() << endl
    ////    << endl << "*** Finalized Qubo ***" << endl << compiler.qubo() << endl;
    ////QuboAnalyzer analyzeBlck(compiler.qubo());
    ////out << endl << "# of nodes: " << analyzeBlck.nodesNo() << "\t# of branches: "
    ////    << analyzeBlck.branchesNo() << endl;
    ////out << " resulting in :" << endl << qbinBlck.solve() << endl;
    out << endl << "The same as a block of two statements: the assignment and the" << endl
        << "constraint (bn2 ^ bn3) == bn4. It gives the same 3 solutions." << endl;
    Qblock qbinBlck;
    {
        qbinBlck = bnr = (bn0 & bn1) | (bn2 ^ bn3),
                   (bn2 ^ bn3) == bn4;
    }
    compiler.reset(); qbinBlck.compile(compiler);
    noFnalCmplr.reset(); qbinBlck.compile(noFnalCmplr);
    out << endl << qbinBlck << endl << endl
        << qbinBlck.toString(true) << endl;
    out << endl << "*** Generic Qubo ***" << endl << noFnalCmplr.qubo() << endl
        << endl << "*** Finalized Qubo ***" << endl << compiler.qubo() << endl;
    QuboAnalyzer analyzeBlck(compiler.qubo());
    out << endl << "# of nodes: " << analyzeBlck.nodesNo() << "\t# of branches: "
        << analyzeBlck.branchesNo() << endl;
    out << " resulting in :" << endl << qbinBlck.solve() << endl;
    // REVIEW_END
}

// REVIEW_START: Q binary operands are zero extended
template<> void dann5test::EqAssignCompromiseUTest<Qbin>::operator()(ostream& out)
{
    // bn0 = 11 has 2 Q bits, so bit 2 of bnr = 0101 can't be 1 (see
    // EqAssignUTest<Qbin>): no exact solution, the solver's best compromise
    Qbin bn0("bn0", 03), bn1(3, "bn1"), bn2(4,"bn2"), bn3("bn3", 0b110),
         bn4(2, "bn4"), bnr("bnr", 0x5);
    out << "With bn0 = 11 (2 Q bits) bit 2 of bnr = 0101 can't be 1: bn0 is" << endl
        << "extended with 0 Q bits, so bn0 & bn1 has 0 there, and" << endl
        << "(bn2 ^ bn3) == bn4 forces 0 there, as bn4 has 2 Q bits. No exact" << endl
        << "solution exists; the solver returns its best compromise and" << endl
        << "valid() is false. Extending with free Q bits instead would make" << endl
        << "the known values bn0 = 11 and bn3 = 110 partly unknown. See" << endl
        << "bn0 = 111 in Equal Expressions vs. Assignments for 3 solutions." << endl;
    Qexpr<Qbin> qbinXpr = bnr == ((bn0 & bn1) | ((bn2 ^ bn3) == bn4));
    out << endl << qbinXpr << endl << endl
        << qbinXpr.toString(true) << endl;
    out << " resulting in :" << endl << qbinXpr.solve() << endl
        << Validity() << endl;

    Qassign<Qbin> qbinAssign = bnr = (bn0 & bn1) | ((bn2 ^ bn3) == bn4);
    out << endl << qbinAssign << endl << endl
        << qbinAssign.toString(true) << endl;
    out << " resulting in :" << endl << qbinAssign.solve() << endl
        << Validity() << endl;
}
// REVIEW_END

template<> void dann5test::FriendsEnemiesUTest<Qbin>::operator()(ostream& out)
{
    Qbin w(2, "wolf"), x(2, "xenia"), y(2, "yael"), z(2, "zeke"), s(2, "sean"),
         t(2, "tea"), u(2, "una"), v(2, "veda"), _3("_3", 0b11);
    Qassign<Qbin> aWXfYZe = _3 = w.alike(x) & x.unlike(y) & y.alike(z);
    out << endl << "*** Dwave's friends & enemies problem equation:" << endl
        << aWXfYZe.toString() << endl;
    out << endl << "*** Dwave's friends & enemies problem solutions:" << endl
        << aWXfYZe.solve() << endl;

    Qevaluations solutions = aWXfYZe.compute();
    Qbinder wxyzBinder(solutions);
    wxyzBinder = w, x, y, z;
    out << endl << wxyzBinder << endl;

    Qassign<Qbin> aWXfYe = _3 = w.alike(x) & (w ^ y);
    Qassign<Qbin> aSTf = _3 = s.alike(t);
    Qbit _1("_1", 1);
    Qassign<Qbit> aSorW = _1 = ((s[1] ^ w[1]) | (s[0] ^ w[0]));
    Qassign<Qbit> aSorY = _1 = ((s[1] ^ y[1]) | (s[0] ^ y[0]));
    Qblock prFnE;
    prFnE = aWXfYe, aSTf, aSorW, aSorY;
    out << endl << "*** Friends & enemies problem block:" << endl
        << prFnE.toString() << endl;
    QuboCompiler compiler; prFnE.compile(compiler);
    Qubo qPrFnE = compiler.qubo();
    out << endl << "*** Friends & enemies problem qubo:" << endl
        << qPrFnE << endl;
    QuboAnalyzer analysePrFnE(qPrFnE);
    out << endl << "*** Friends & enemies problem # of nodes: "
        << analysePrFnE.nodesNo() << " # of branches: "
        << analysePrFnE.branchesNo() << endl;
    Qevaluations prFnEsltns = prFnE.compute();
    Qbinder wxystBinder;
    wxystBinder = w, x, y, s, t;
    wxystBinder.add(prFnEsltns);
    out << endl << "*** Friends & enemies problem solutions:" << endl
        << wxystBinder << endl;

    Qassign<Qbin> aSTfUVe = _3 = s.alike(t) & (s ^ u) & u.alike(v);
    Qblock xPrFnE;
    xPrFnE = aWXfYZe, aSTfUVe, aSorW, aSorY;
    out << endl << "*** Extended friends & enemies problem block:" << endl
        << xPrFnE.toString() << endl;
    compiler.reset(); xPrFnE.compile(compiler);
    Qubo qXprFnE = compiler.qubo();
    out << endl << "*** Extended friends & enemies problem qubo:" << endl
        << qXprFnE << endl;
    QuboAnalyzer analyseXprFnE(qXprFnE);
    out << endl << "*** Extended friends & enemies problem # of nodes: "
        << analyseXprFnE.nodesNo() << ", # of branches: "
        << analyseXprFnE.branchesNo() << endl;
}

template<> void dann5test::VertexUTest<Qbin>::operator()(ostream& out)
{
    // REVIEW: unused variable
    // const size_t noVertices = 5;
    Qbit _1("_1", 1), _0("_0", 0);
    Qbin vertices(5, "a");

    // sqare
    out << "==========================================================" << endl;
    out << "a0 --- a3" << endl
        << "|      |" << endl
        << "|      |" << endl
        << "|      |" << endl
        << "a1 --- a2" << endl;
    // REVIEW_START: the square with all 4 edges, then with 3 edges
    {
        Qexpr<Qbit> fullSV = (vertices[0] ^ vertices[1]) & (vertices[1] ^ vertices[2])
                          & (vertices[2] ^ vertices[3]) & (vertices[3] ^ vertices[0]);
        Qassign<Qbit> afullSV = _1 = fullSV;
        QuboCompiler fullCompiler; afullSV.compile(fullCompiler);
        QuboAnalyzer fullAnalyzer(fullCompiler.qubo());
        out << endl << "---- Square a0-a3 with all 4 edges, equation:" << endl
            << afullSV.toString() << endl << "     " << fullAnalyzer.nodesNo()
            << " nodes and " << fullAnalyzer.branchesNo() << " branches" << endl;
        out << "---- Square a0-a3 with all 4 edges, solutions:" << endl
            << afullSV.solve() << endl;
        out << "The same square with 3 edges: a2-a3 is left out. In the path" << endl
            << "a3-a0-a1-a2 the values alternate, so a2 != a3 anyway: both" << endl
            << "descriptions have the same solutions, and the shorter one has" << endl
            << "a smaller QUBO, which matters for a solver's limits." << endl;
    }
    // REVIEW_END
    Qexpr<Qbit> xbSV = ((vertices[0] ^ vertices[1])
                        & (vertices[0] ^ vertices[3])
                        & (vertices[2] ^ vertices[1]));
    Qassign<Qbit> axbSV = _1 = xbSV;
    QuboCompiler compiler; axbSV.compile(compiler);
    out << endl << "---- Square a0-a3 equation:" << endl << axbSV.toString()
        << endl << "     QUBO: " << compiler.qubo() << endl;
    // REVIEW_START: node and branch counts, to compare with all 4 edges
    QuboAnalyzer squareAnalyzer(compiler.qubo());
    out << "     " << squareAnalyzer.nodesNo() << " nodes and "
        << squareAnalyzer.branchesNo() << " branches" << endl;
    // REVIEW_END
    out << "---- Square a0-a3 solutions:" << endl << axbSV.solve() << endl;

    // triangle
    out << "==========================================================" << endl;
    out << "a3" << endl
        << "| \\" << endl
        << "| a4" << endl
        << "| /" << endl
        << "a2" << endl;
    Qexpr<Qbit> xbTV = (((vertices[2] ^ vertices[3]) | (vertices[3] ^ vertices[4]))
                        & vertices[2].alike(vertices[3]).alike(vertices[4]));
    Qassign<Qbit> axbTV = _1 = xbTV;
    compiler.reset(); axbTV.compile(compiler);
    out << endl << "---- Triangle a2-a4 equation:" << endl << axbTV.toString()
        << endl << "     QUBO: " << compiler.qubo() << endl;
    out << "---- Triangle a2-a4 solutions:" << endl << axbTV.solve() << endl;

    // squer & triangle
    out << "==========================================================" << endl;
    out << "a0 --- a3" << endl
        << "|      | \\" << endl
        << "|      | a4" << endl
        << "|      | /" << endl
        << "a1 --- a2" << endl;
    Qexpr<Qbit> triangleXpr = (((vertices[2] ^ vertices[3]) | (vertices[3] ^ vertices[4]))
                                & vertices[2].alike(vertices[3]).alike(vertices[4]));
    Qexpr<Qbit> sqareXpr = ((vertices[0] ^ vertices[1])
        & ((vertices[0] ^ vertices[3])
            | (vertices[2] ^ vertices[1])));
    Qassign<Qbit> problemAssignment = _1 = sqareXpr & triangleXpr;
    out << endl << "---- Square (a0-a3) "
        << "+ triangle (a2-a4) vertex problem equation:"
        << endl << problemAssignment.toString() << endl;
    compiler.reset(); problemAssignment.compile(compiler);
    out << endl << "     QUBO: " << compiler.qubo() << endl;
    QuboAnalyzer anlyze(compiler.qubo());
    out << endl << "---- Square (a0-a3) "
        << "+ triangle (a2-a4) vertex problem with ";
    out << anlyze.nodesNo() << " nodes and " << anlyze.branchesNo()
        << " branches " << " solutions:" << endl;
    out << problemAssignment.solve() << endl;
}

UTestQbin::UTestQbin()
{
    add(make_shared<InitUTest<Qbin>>());
    add(make_shared<QnaryUTest<Qbin>>());
    add(make_shared<BitwiseUTest<Qbin>>());
    add(make_shared<ComparisonUTest<Qbin>>());
    add(make_shared<AssignmentUTest<Qbin>>());
    add(make_shared<EqAssignUTest<Qbin>>());
    add(make_shared<EqAssignCompromiseUTest<Qbin>>()); // REVIEW: compromise
    add(make_shared<FriendsEnemiesUTest<Qbin>>());
    add(make_shared<VertexUTest<Qbin>>());
}
// REVIEW_END
