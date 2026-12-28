//
//  UTestQwhole.cpp
//  d5o_ta
//
//  Created by Nebojsa Vojinovic on 2023-01-07.
//
#include "UTestQwhole.hpp"

#include <Qwhole.h>
#include <set> // REVIEW: prime candidates
#include <Qblock.h>
#include <Qroutine.h>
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

template<> void dann5test::InitUTest<Qwhole>::operator()(ostream& out)
{
    // Default constructor initializes Q whole with an empty id and
    // supperposition value, plus initialize Q whole with a given id and
    // supperposition value
    Qwhole dcQwhole, idQwhole("id");
    out << "Qwhole default constructor: " << dcQwhole.toString()
        << ", creates an object with empty id, i.e. '',"
        << " 0 qbits, and value 0." << endl << "Qwhole with an id only: "
        << idQwhole.toString() << " has 0 qbits and value 0, too." << endl;

    Qwhole size3(3, "size3");
    out << "Qwhole 'size3' is unknown and has 3 Qbits:" << endl;
    out << " toString() => " << size3.toString() << endl
        << " toString(false, 0) => " << size3.toString(false, 0) << endl
        << " toString(true) => " << size3.toString(true) << endl
        << " toString(true, 0) => " << size3.toString(true, 0) << endl;

    // Initialize Q whole with a given id and value.
    // If value is different from 0 or 1, Qwhole into superposition state
    Qwhole oct10("octal10", 010), dec5("dec5", 5), bin6("bin6", 0b110),
           hexA("hexA", 0xA);
    out << "For 'octal10' set to value 010:" << endl;
    out << " toString() => " << oct10.toString() << endl
        << " toString(true) => " << oct10.toString(true) << endl
        << " toString(true, 3) => " << oct10.toString(true, 3) << endl;
    out << "For 'dec5' set to value 5:" << endl;
    out << " toString() => " << dec5.toString() << endl
        << " toString(true) => " << dec5.toString(true) << endl
        << " toString(true, 1) => " << dec5.toString(true, 1) << endl;
    out << "For 'bin6' set to value 0b110:" << endl;
    out << " toString() => " << bin6.toString() << endl
        << " toString(true) => " << bin6.toString(true) << endl
        << " toString(true, 2) => " << bin6.toString(true, 2) << endl;
    out << "For 'hexA' set to value 0xA:" << endl;
    out << " toString() => " << hexA.toString() << endl
        << " toString(true) => " << hexA.toString(true) << endl
        << " toString(true, 3) => " << hexA.toString(true, 3) << endl;

    Qwhole qBits("bin6qBits", Qbits(Qbin(bin6)));
    out << "Qbits of 'bin6' have been used to construct '"
        << qBits.toString() << endl;

    Qwhole cQwhole(hexA);
    out << "A copy of 'hexA' has id '" << cQwhole.id() << "' and value "
        << Bits(Qbin(cQwhole)) << endl;
}

template<> void dann5test::ArithmeticUTest<Qwhole>::operator()(ostream& out)
{
    Qwhole x(2, "x"), y("y", 5), z(1, "z"), _3("_3", 3);
    Qexpr<Qwhole> qwExpr = x + y;
    QuboCompiler noFnlCmplr(false); qwExpr.compile(noFnlCmplr);
    QuboCompiler compiler; qwExpr.compile(compiler);
    out << "Addition Expression" << endl << qwExpr << endl
        << " Dann5 virtual code: " << qwExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << qwExpr.solve() << endl;

    qwExpr.reset();  qwExpr = y + x;
    noFnlCmplr.reset(); qwExpr.compile(noFnlCmplr);
    compiler.reset(); qwExpr.compile(compiler);
    out << "Addition Expression" << endl << qwExpr << endl
        << " Dann5 virtual code: " << qwExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << qwExpr.solve() << endl;

    Qexpr<Qwhole> qwwExpr = x + y + z + _3;// +qwExpr;
    noFnlCmplr.reset(); qwwExpr.compile(noFnlCmplr);
    compiler.reset(); qwwExpr.compile(compiler);
    out << "Addition Expression" << endl << qwwExpr << endl
        << " Dann5 virtual code: " << qwwExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << qwwExpr.solve() << endl;

    qwExpr.reset();
    Qexpr<Qwhole> qxwExpr = qwExpr + z + _3;
    noFnlCmplr.reset(); qxwExpr.compile(noFnlCmplr);
    compiler.reset(); qxwExpr.compile(compiler);
    out << "Addition Expression" << endl << qxwExpr << endl
        << " Dann5 virtual code: " << qxwExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << endl << " resulting in :" << endl << qxwExpr.solve() << endl;

    qwExpr.reset(); qwExpr = x + y;
    qxwExpr.reset(); qxwExpr = z + qwExpr + _3;
    noFnlCmplr.reset(); qxwExpr.compile(noFnlCmplr);
    compiler.reset(); qxwExpr.compile(compiler);
    out << "Addition Expression" << endl << qxwExpr << endl
        << " Dann5 virtual code: " << qxwExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << qxwExpr.solve() << endl;

    Qexpr<Qwhole> z_3Expr = z + _3;
    Qexpr<Qwhole> qwxExpr = x + y + z_3Expr;
    noFnlCmplr.reset(); qwxExpr.compile(noFnlCmplr);
    compiler.reset(); qwxExpr.compile(compiler);
    out << "Addition Expression" << endl << qwxExpr << endl
        << " Dann5 virtual code: " << qwxExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << qwxExpr.solve() << endl;

    qwExpr.reset(); qwExpr = x + y;
    z_3Expr.reset(); z_3Expr = z + _3;
    Qexpr<Qwhole> qxxExpr = qwExpr + z_3Expr;
    noFnlCmplr.reset(); qxxExpr.compile(noFnlCmplr);
    compiler.reset(); qxxExpr.compile(compiler);
    out << "Addition Expression" << endl << qxxExpr << endl
        << " Dann5 virtual code: " << qxxExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << qxxExpr.solve() << endl;

    qwExpr.reset(); z_3Expr.reset(); qxxExpr.reset();
    qwExpr = x + y;
    z_3Expr = z + _3;
    qxxExpr = z_3Expr + qwExpr;
    noFnlCmplr.reset(); qxxExpr.compile(noFnlCmplr);
    compiler.reset(); qxxExpr.compile(compiler);
    out << "Addition Expression" << endl << qxxExpr << endl
        << " Dann5 virtual code: " << qxxExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << qxxExpr.solve() << endl;

    qwExpr.reset();
    qwExpr = y - x;
    noFnlCmplr.reset(); qwExpr.compile(noFnlCmplr);
    compiler.reset(); qwExpr.compile(compiler);
    out << "Subtraction Expression" << endl << qwExpr << endl
        << " Dann5 virtual code: " << qwExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << qwExpr.solve() << endl;
/* Issue #6 */
    // REVIEW_START: exact and compromise test sections
    // with the 1-qubit z, z - (5 - x) has no exact solution: that version is
    // in ArithmeticCompromiseUTest<Qwhole>; a 3-qubit z has 8 solutions
    //qwxExpr.reset();
    //qwxExpr = z - qwExpr;
    Qwhole z3(3, "z");
    qwxExpr.reset();
    qwxExpr = z3 - qwExpr;
    // REVIEW_END
    noFnlCmplr.reset(); qwxExpr.compile(noFnlCmplr);
    compiler.reset(); qwxExpr.compile(compiler);
    // REVIEW_START: explanation for the notebooks
    out << "z - (5 - x) with a 3-qubit z: x has 2 Q bits, so 5 - x is 2..5." << endl
        << "A Q whole result can't be negative, so z must be at least 5 - x;"
        << endl << "with a 2-qubit result (0..3) z is 2..6 and needs 3 Q bits."
        << endl << "Compare the 1-qubit z in Arithmetic Expressions: compromise."
        << endl;
    // REVIEW_END
    out << "Subtraction Expression" << endl << qwxExpr << endl
        << " Dann5 virtual code: " << qwxExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << qwxExpr.solve() << endl;
// Issue #13
    /*qwExpr.reset(); qxwExpr.reset();
    qxwExpr = qwExpr - x;
    noFnlCmplr.reset(); qxwExpr.compile(noFnlCmplr);
    compiler.reset(); qxwExpr.compile(compiler);
    out << "Subtraction Expression" << endl << qxwExpr << endl
        << " Dann5 virtual code: " << qxwExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << qxwExpr.solve() << endl << "WRONG!!!"
        << endl << endl;*/
    
    Qwhole w(3, "w");
    Qblock blckSub; blckSub = z = w - x, w = y - x;
    noFnlCmplr.reset(); blckSub.compile(noFnlCmplr);
    compiler.reset(); blckSub.compile(compiler);
    out << "Subtraction Expression" << endl << blckSub << endl
        << " Dann5 virtual code: " << blckSub.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << blckSub.solve() << endl;
/* Issue #13  */
    /*qwExpr.reset(); z_3Expr.reset(); qxxExpr.reset();
    qxxExpr = z_3Expr - qwExpr;
    noFnlCmplr.reset(); qxxExpr.compile(noFnlCmplr);
    compiler.reset(); qxxExpr.compile(compiler);
    out << "Subtraction Expression" << endl << qxxExpr << endl
        << " Dann5 virtual code: " << qxxExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << qxxExpr.solve() << endl;*/

    qwExpr.reset(); qwExpr = x * y;
    noFnlCmplr.reset(); qwExpr.compile(noFnlCmplr);
    compiler.reset(); qwExpr.compile(compiler);
    out << "Multiplication Expression" << endl << qwExpr << endl
        << " Dann5 virtual code: " << qwExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << qwExpr.solve() << endl;

    qwExpr.reset();
    qwxExpr.reset();
    qwxExpr = z * qwExpr;
    noFnlCmplr.reset(); qwxExpr.compile(noFnlCmplr);
    compiler.reset(); qwxExpr.compile(compiler);
    out << "Multiplication Expression" << endl << qwxExpr << endl
        << " Dann5 virtual code: " << qwxExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << endl << " resulting in :" << endl << qwxExpr.solve() << endl;

    qxwExpr.reset(); qwExpr.reset();
    qxwExpr = qwExpr * z;
    noFnlCmplr.reset(); qxwExpr.compile(noFnlCmplr);
    compiler.reset(); qxwExpr.compile(compiler);
    out << "Multiplication Expression" << endl << qxwExpr << endl
        << " Dann5 virtual code: " << qxwExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << endl << " resulting in :" << endl << qxwExpr.solve() << endl;

    qwExpr.reset();  qwExpr = x * y;
    z_3Expr.reset();  z_3Expr = _3 * z;
    qxxExpr.reset();  qxxExpr = qwExpr * z_3Expr;
    noFnlCmplr.reset(); qxxExpr.compile(noFnlCmplr);
    compiler.reset(); qxxExpr.compile(compiler);
    out << "Multiplication Expression" << endl << qxxExpr << endl
        << " Dann5 virtual code: " << qxxExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    QuboAnalyzer anlyze(compiler.qubo());
    out << endl << " # of nodes: " << anlyze.nodesNo()
        << " # of branches: " << anlyze.branchesNo() << endl << endl;

    qwExpr.reset();
    Qwhole d("d", 3);
    qwExpr = d / x;
    noFnlCmplr.reset(); qwExpr.compile(noFnlCmplr);
    compiler.reset(); qwExpr.compile(compiler);
    out << "Division Expression" << endl << qwExpr << endl
        << " Dann5 virtual code: " << qwExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    QuboAnalyzer anlyzeD(compiler.qubo());
    out << endl << " # of nodes: " << anlyzeD.nodesNo()
        << " # of branches: " << anlyzeD.branchesNo() << endl << endl;
    out << " resulting in :" << endl << qwExpr.solve() << endl;
    
    qwExpr.reset();
    Qblock byDx; byDx = qwExpr, x != Qwhole::_0;
    noFnlCmplr.reset(); byDx.compile(noFnlCmplr);
    compiler.reset(); byDx.compile(compiler);
    out << "Division Expression" << endl << byDx << endl
        << " Dann5 virtual code: " << byDx.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    QuboAnalyzer anlyzeDne(compiler.qubo());
    out << endl << " # of nodes: " << anlyzeDne.nodesNo()
        << " # of branches: " << anlyzeDne.branchesNo() << endl << endl;
    out << " resulting in :" << endl << byDx.solve() << endl;
// Issue #13
    /*qwExpr.reset();
    qxwExpr.reset();
    qxwExpr = qwExpr / z;
    noFnlCmplr.reset(); qxwExpr.compile(noFnlCmplr);
    compiler.reset(); qxwExpr.compile(compiler);
    out << "Division Expression" << endl << qxwExpr << endl
        << " Dann5 virtual code: " << qxwExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << endl << " resulting in :" << endl << qxwExpr.solve() << endl;*/

    qwExpr.reset();  qwExpr = x + z;
    qwxExpr.reset();  qwxExpr = y / qwExpr;
    noFnlCmplr.reset(); qwxExpr.compile(noFnlCmplr);
    compiler.reset(); qwxExpr.compile(compiler);
    out << "Division Expression" << endl << qwxExpr << endl
        << " Dann5 virtual code: " << qwxExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << qwxExpr.solve() << endl;

// Issue #13
    /*qxxExpr.reset();  qxxExpr = z_3Expr / qwExpr;
    noFnlCmplr.reset(); qxxExpr.compile(noFnlCmplr);
    compiler.reset(); qxxExpr.compile(compiler);
    out << "Division Expression" << endl << qxxExpr << endl
        << " Dann5 virtual code: " << qxxExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    QuboAnalyzer anlyzeD2(compiler.qubo());
    out << endl << " # of nodes: " << anlyzeD2.nodesNo()
        << " # of branches: " << anlyzeD2.branchesNo() << endl << endl;*/
//    out << " resulting in :" << endl << qxxExpr.solve() << endl;

    Qwhole  r("r", 6), k(2, "k");
    Qexpr<Qwhole> e1 = r - x, e2 = x / k;
    Qblock blck;
    blck = e1, e2;
    noFnlCmplr.reset(); blck.compile(noFnlCmplr);
    compiler.reset(); blck.compile(compiler);
    out << "Subtraction Expression" << endl << blck << endl
        << " Dann5 virtual code: " << blck.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << blck.solve() << endl;
}

template<> void dann5test::ComparisonLogicUTest<Qwhole>::operator()(ostream& out)
{
    Qbit _1("_1", 1), _0("_0", 0);
    Qwhole  y(4, "y"), r(4, "r"), x(5, "x");
    Qblock neBlck;
    {
        Qexpr<Qbit> expr;
        expr = r[1] | r[0];
        for (size_t at = 2; at < r.noqbs(); at++)
            expr = r[at] | expr;
        neBlck = y = r + x,
            _1 = expr;
    }
    Qroutine notEqual("ne", neBlck);

    QuboCompiler noFnlCmplr(false); neBlck.compile(noFnlCmplr);
    QuboCompiler compiler; neBlck.compile(compiler);
    out << "Qwhole x != y " << endl << neBlck << endl
        << " Dann5 virtual code: " << neBlck.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << neBlck.solve() << endl;

    Qevaluations solutions = neBlck.compute();
    Qbinder xyBinder(solutions);
    xyBinder = x, y;
    out << endl << xyBinder << endl;

    Qwhole  y2(4, "y"), r2(4, "r"), x2(5, "x");
    Qassign<Qwhole> a5 = x2 = r2 + y2;
    Qexpr<Qbit> a6 = _0 != x2[4];
    Qblock blck2;
    blck2 = a5, a6;
    noFnlCmplr.reset(); blck2.compile(noFnlCmplr);
    compiler.reset(); blck2.compile(compiler);
    out << "Qwhole x < y " << endl << blck2 << endl
        << " Dann5 virtual code: " << blck2.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << blck2.solve() << endl;

    Qevaluations solutions2 = blck2.compute();
    Qbinder xyBinder2(solutions2);
    xyBinder2 = x2, y2;
    out << endl << xyBinder2 << endl;

    Qwhole  y3(3, "y"), r3(3, "_>=0"), x3(3, "x");
    Qassign<Qwhole> a7 = x3 = r3 + y3;
    Qexpr<Qbit> a8 = _0 == x3[3];
    Qblock blck3;
    blck3 = a7, a8;
    noFnlCmplr.reset(); blck3.compile(noFnlCmplr);
    compiler.reset(); blck3.compile(compiler);
    out << "Qwhole x >= y " << endl << blck3 << endl
        << " Dann5 virtual code: " << blck3.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << blck3.solve() << endl;

    Qevaluations solutions3 = blck3.compute();
    Qbinder xyBinder3(solutions3);
    xyBinder3 = x3, y3;
    out << endl << xyBinder3 << endl;

    Qwhole  y1(5, "y"), r1(4, "r"), x1(4, "x");
    Qassign<Qwhole> a3 = y1 = r1 + x1;
    Qexpr<Qbit> a4 = _0 == y1[4];
    Qblock blck1;
    blck1 = a3, a4;
    noFnlCmplr.reset(); blck1.compile(noFnlCmplr);
    compiler.reset(); blck1.compile(compiler);
    out << "Qwhole x <= y " << endl << blck1 << endl
        << " Dann5 virtual code: " << blck1.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << blck1.solve() << endl;

    Qevaluations solutions1 = blck1.compute();
    Qbinder xyBinder1(solutions1);
    xyBinder1 = x1, y1;
    out << endl << xyBinder1 << endl;

    Qwhole  y4(5, "y"), r4(4, "r"), x4(4, "x");
    Qassign<Qwhole> a9 = y4 = r4 + x4;
    Qexpr<Qbit> a10 = _0 != y4[4];
    Qblock blck4;
    blck4 = a9, a10;
    noFnlCmplr.reset(); blck4.compile(noFnlCmplr);
    compiler.reset(); blck4.compile(compiler);
    out << "Qwhole x > y " << endl << blck4 << endl
        << " Dann5 virtual code: " << blck4.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << blck4.solve() << endl;

    Qevaluations solutions4 = blck4.compute();
    Qbinder xyBinder4(solutions4);
    xyBinder4 = x4, y4;
    out << endl << xyBinder4 << endl;
}

template<> void dann5test::ComparisonUTest<Qwhole>::operator()(ostream& out)
{
    QuboCompiler compiler;
    Qwhole x(3, "x"), y("y", 5), z(3, "z"), w(3, "w");

    Qexpr<Qwhole>   xGt = x > z,
                    xGe = x >= z,
                    xLt = x < z,
                    xLe = x <= z,
                    xNeq = x != z,
                    xEq = x == z;
    compiler.reset(); xEq.compile(compiler);
    out << xEq.toString() << endl << " decomposed: " << endl
        << xEq.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xEq.solve() << endl;

    compiler.reset(); xNeq.compile(compiler);
    out << xNeq.toString() << endl << " decomposed: " << endl
        << xNeq.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xNeq.solve() << endl;

    compiler.reset(); xGt.compile(compiler);
    out << xGt.toString() << endl << " decomposed: " << endl
        << xGt.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xGt.solve() << endl;

    compiler.reset(); xGe.compile(compiler);
    out << xGe.toString() << endl << " decomposed: " << endl
        << xGe.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xGe.solve() << endl;

    compiler.reset(); xLt.compile(compiler);
    out << xLt.toString() << endl << " decomposed: " << endl
        << xLt.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xLt.solve() << endl;

    compiler.reset(); xLe.compile(compiler);
    out << xLe.toString() << endl << " decomposed: " << endl
        << xLe.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xLe.solve() << endl;

    xGt.reset(); xGe.reset(); xLt.reset(); xLe.reset(); xNeq.reset(); xEq.reset();
    Qexpr<Qwhole>   xGtEq = xGt == y,
                    xGeEq = xGe == y,
                    xLtEq = xLt == y,
                    xLeEq = xLe == y,
                    xNeqEq = xNeq == y,
                    xEqEq = xEq == y;
    
    compiler.reset(); xEqEq.compile(compiler);
    xEqEq.reset();
    out << xEqEq << endl << " decomposed: " << endl
        << xEqEq.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xEqEq.solve() << endl;
    
    compiler.reset(); xNeqEq.compile(compiler);
    out << xNeqEq << endl << " decomposed: " << endl
        << xNeqEq.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xNeqEq.solve() << endl << endl;

    /*** CORECT Begin ***/
    Qblock bNeqEq; bNeqEq = x != z, x == y;
    compiler.reset(); bNeqEq.compile(compiler);
    out << bNeqEq << endl
        << bNeqEq.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << bNeqEq.solve() << endl;
    Qubo qubo = compiler.qubo();
    Qbit x3("x3"), y3("y3", 0); // x3 == y3 is a problem!!!!
    compiler.reset(); (x3 == y3).compile(compiler);
    out << endl << "Problem is: " << (x3 == y3) << " Qubo: " << compiler.qubo()
            << endl << endl;
    /*** CORECT End ***/

    compiler.reset(); xGtEq.compile(compiler);
    out << xGtEq << endl << " decomposed: " << endl
        << xGtEq.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xGtEq.solve() << endl;

    compiler.reset(); xGeEq.compile(compiler);
    out << xGeEq << endl << " decomposed: " << endl
        << xGeEq.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xGeEq.solve() << endl;

    compiler.reset(); xLtEq.compile(compiler);
    out << xLtEq.toString() << endl << " decomposed: " << endl
        << xLtEq.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xLtEq.solve() << endl;

    /*** CORECT Begin ***/
    Qblock bLtEq; bLtEq = x < z, x == y;
    compiler.reset(); bLtEq.compile(compiler);
    out << bLtEq << endl
        << bLtEq.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << bLtEq.solve() << endl;
    qubo = compiler.qubo();
    compiler.reset(); (x3 == y3).compile(compiler);
    out << endl << "Problem is: " << (x3 == y3) << " Qubo: " << compiler.qubo()
            << endl << endl;
    /*** CORECT End ***/

    compiler.reset(); xLeEq.compile(compiler);
    out << xLeEq << endl << " decomposed: " << endl
        << xLeEq.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xLeEq.solve() << endl;

    xGt.reset(); xGe.reset(); xLt.reset(); xLe.reset(); xNeq.reset(); xEq.reset();
    Qexpr<Qwhole>   xEqGt = y == xGt,
                    xEqGe = y == xGe,
                    xEqLt = y == xLt,
                    xEqLe = y == xLe,
                    xEqNeq = y == xNeq,
                    xEEq = y == xEq;
    
    compiler.reset(); xEEq.compile(compiler);
    xEEq.reset();
    out << xEEq << endl << " decomposed: " << endl
        << xEEq.toString(true) << endl
    << "Qubo: " << compiler.qubo() << endl << xEEq.solve() << endl;
    
    compiler.reset(); xEqNeq.compile(compiler);
    out << xEqNeq << endl << " decomposed: " << endl
        << xEqNeq.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xEqNeq.solve() << endl << endl;;

    compiler.reset(); xEqGt.compile(compiler);
    out << xEqGt << endl << " decomposed: " << endl
        << xEqGt.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xEqGt.solve() << endl;

    compiler.reset(); xEqGe.compile(compiler);
    out << xEqGe << endl << " decomposed: " << endl
        << xEqGe.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xEqGe.solve() << endl;

    compiler.reset(); xEqLt.compile(compiler);
    out << xEqLt.toString() << endl << " decomposed: " << endl
        << xEqLt.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xEqLt.solve() << endl << endl;;

    compiler.reset(); xEqLe.compile(compiler);
    out << xEqLe << endl << " decomposed: " << endl
        << xEqLe.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xEqLe.solve() << endl;
    
    Qexpr<Qwhole> xxEyAz(x == y + z);
    compiler.reset(); xxEyAz.compile(compiler);
    out << xxEyAz << endl << " decomposed: " << endl
        << xxEyAz.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xxEyAz.solve() << endl;

    Qexpr<Qwhole> xxNEyAz(x != y + z);
    compiler.reset(); xxNEyAz.compile(compiler);
    out << xxNEyAz.toString() << endl << " decomposed: " << endl
        << xxNEyAz.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xxNEyAz.solve() << endl << endl;

    Qexpr<Qwhole> xxGTyAz(x > y + z);
    compiler.reset(); xxGTyAz.compile(compiler);
    out << xxGTyAz.toString() << endl << " decomposed: " << endl
        << xxGTyAz.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xxGTyAz.solve() << endl << endl;

    Qexpr<Qwhole> xxGEyAz(x >= y + z);
    compiler.reset(); xxGEyAz.compile(compiler);
    out << xxGEyAz.toString() << endl << " decomposed: " << endl
        << xxGEyAz.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xxGEyAz.solve() << endl;

    Qexpr<Qwhole> xxLTyAz(x < y + z);
    compiler.reset(); xxLTyAz.compile(compiler);
    out << xxLTyAz.toString() << endl << " decomposed: " << endl
        << xxLTyAz.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xxLTyAz.solve() << endl;

    Qexpr<Qwhole> xxLEyAz(x <= y + z);
    compiler.reset(); xxLEyAz.compile(compiler);
    out << xxLEyAz.toString() << endl << " decomposed: " << endl
        << xxLEyAz.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xxLEyAz.solve() << endl << endl;
    
    Qexpr<Qwhole> xyAzEx(y + z == x);
    compiler.reset(); xyAzEx.compile(compiler);
    out << xyAzEx << endl << " decomposed: " << endl
        << xyAzEx.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xyAzEx.solve() << endl;

    Qexpr<Qwhole> xyAzNEx(y + z != x);
    compiler.reset(); xyAzNEx.compile(compiler);
    out << xyAzNEx.toString() << endl << " decomposed: " << endl
        << xyAzNEx.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xyAzNEx.solve() << endl << endl;

    Qexpr<Qwhole> xyAzGTx(y + z > x);
    compiler.reset(); xyAzGTx.compile(compiler);
    out << xyAzGTx.toString() << endl << " decomposed: " << endl
        << xyAzGTx.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xyAzGTx.solve() << endl;

    Qexpr<Qwhole> xyAzGEx(y + z >= x);
    compiler.reset(); xyAzGEx.compile(compiler);
    out << xyAzGEx.toString() << endl << " decomposed: " << endl
        << xyAzGEx.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xyAzGEx.solve() << endl << endl;

    Qexpr<Qwhole> xyAzLTx(y + z < x);
    compiler.reset(); xyAzLTx.compile(compiler);
    out << xyAzLTx.toString() << endl << " decomposed: " << endl
        << xyAzLTx.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xyAzLTx.solve() << endl << endl;

    Qexpr<Qwhole> xyAzLEx(y + z <= x);
    compiler.reset(); xyAzLEx.compile(compiler);
    out << xyAzLEx.toString() << endl << " decomposed: " << endl
        << xyAzLEx.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xyAzLEx.solve() << endl;
}

template<> void dann5test::AssignmentUTest<Qwhole>::operator()(ostream& out)
{
    Qwhole r(2, "r"), x(3, "x");
    Qassign<Qwhole> qwholeAssign = r = x;

    QuboCompiler compiler; qwholeAssign.compile(compiler);
    out << "Assignment 'r = x' creats logic => " << qwholeAssign << endl
        << " It's finalized (execution ready) Qubo is '"
        << compiler.qubo() << "'" << endl;
    out << "resulting in solutions:" << endl;
    qwholeAssign.solve();
    out << qwholeAssign.solutions() << endl;

    qwholeAssign = r += x;
    compiler.reset(); qwholeAssign.compile(compiler);
    out << endl << "Assignment 'r += x' creats logic => " << qwholeAssign
        << endl << " It's Qubo is '" << compiler.qubo() << "'" << endl;
    out << "resulting in solutions:" << endl;
    qwholeAssign.solve();
    out << qwholeAssign.solutions() << endl;

    qwholeAssign = r -= x;
    compiler.reset(); qwholeAssign.compile(compiler);
    out << endl << "Assignment 'r -= x' creats logic => " << qwholeAssign
        << endl << " It's Qubo is '" << compiler.qubo() << "'" << endl;
    out << "resulting in solutions:" << endl << qwholeAssign.solve() << endl;

    qwholeAssign = r *= x;
    compiler.reset(); qwholeAssign.compile(compiler);
    out << endl << "Assignment 'r *= x' creats logic => " << qwholeAssign
        << endl << " It's Qubo is '" << compiler.qubo() << "'" << endl;
    out << "resulting in solutions:" << endl << qwholeAssign.solve();

    qwholeAssign = r /= x;
    compiler.reset(); qwholeAssign.compile(compiler);
    out << endl << "Assignment 'r /= x' creats logic => " << qwholeAssign
        << endl << " It's Qubo is '" << compiler.qubo() << "'" << endl;
    QuboAnalyzer analyzeAd(compiler.qubo());
    out << endl << "# of nodes: " << analyzeAd.nodesNo()
        << "\t# of branches: " << analyzeAd.branchesNo() << endl;
//    out << "resulting in solutions:" << endl << qwholeAssign.solve()<< "WRONG!!!"
//    << endl << endl;

    // REVIEW_START: exact and compromise test sections
    // with y = 6 and a 2-qubit r, y = r - x has no exact solution: that
    // version is in AssignmentCompromiseUTest<Qwhole>; y = 2 has 6 solutions
    //Qwhole y("y", 6), z(2, "z"), k(2, "k");
    Qwhole y("y", 2), z(2, "z"), k(2, "k");
    // REVIEW_END
    Qassign<Qwhole> a1 = y = r - x, a2 = k = y - z;
    Qblock blck;
    blck = a1, a2;
    QuboCompiler noFnlCmplr(false); blck.compile(noFnlCmplr);
    compiler.reset(); blck.compile(compiler);
    // REVIEW_START: explanation for the notebooks
    out << "{ y = 2 = r - x; k = y - z } with a 2-qubit r (0..3) and a" << endl
        << "3-qubit x: r - x = 2 means r = x + 2, so x is 0 or 1 and r is 2" << endl
        << "or 3; k = 2 - z can't be negative, so z is 0, 1 or 2: 6 solutions." << endl
        << "Compare y = 6 in Assignments: compromise." << endl;
    // REVIEW_END
    out << "Subtraction Expression" << endl << blck << endl
        << " Dann5 virtual code: " << blck.toString(true) << endl;
    out << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl
        << " & finalized Qubo is '" << compiler.qubo() << "'" << endl;
    out  << " resulting in :" << endl << blck.solve() << endl;

    out << "dann5 tests Qwhole addition!\n";
    Qwhole a(4, "a"), b(2, "b"), c(2, "c"), d(1, "d"), A("A", 21), _1("1_", 1);
    Qassign<Qwhole> aA = A = a + b + c + d + _1;
    noFnlCmplr.reset(); aA.compile(noFnlCmplr);
    compiler.reset(); aA.compile(compiler);
    out << endl << aA << endl << endl << aA.toString(true) << endl;
    out << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl
        << " & finalized Qubo is '" << compiler.qubo() << "'" << endl;
    QuboAnalyzer analyzeA(compiler.qubo());
    out << endl << "# of nodes: " << analyzeA.nodesNo() << "\t# of branches: "
        << analyzeA.branchesNo() << endl;
    out << " resulting in :" << endl << aA.solve();

    out << endl << "--- Quantum assignment vs. equal expression";
    Qwhole ax(3, "a"), b1(2, "b"), A1("A", 7), c1(3, "c"), d1(2, "d"),
            Ae1("Ae", 7);
    Qassign<Qwhole> aA1 = A1 = ax + b1;
    compiler.reset(); aA1.compile(compiler);
    out << endl << aA1.toString() << endl << aA1.solve() << endl;
    QuboAnalyzer analyzeA1(compiler.qubo());
    out << "Assignment # of nodes: " << analyzeA1.nodesNo()
        << "\t# of branches: " << analyzeA1.branchesNo() << endl;
    
    Qexpr<Qwhole> eA1 = Ae1 == c1 + d1;
    compiler.reset(); eA1.compile(compiler);
    out << endl << eA1.toString() << endl << eA1.solve() << endl;
    QuboAnalyzer analyzeE1(compiler.qubo());
    out << "Equal expression # of nodes: " << analyzeE1.nodesNo()
        << "\t# of branches: " << analyzeE1.branchesNo() << endl;

}

template<> void dann5test::FactorialUTest<Qwhole>::operator()(ostream& out)
{
    Qwhole M("M", 42), p(3, "p"), q(2, "q"), r(2, "r");
    Qassign<Qwhole> mM = M = p * q * r;
    QuboCompiler noFnlCmplr(false); mM.compile(noFnlCmplr);
    QuboCompiler compiler; mM.compile(compiler);
    out << endl << mM << endl << endl << mM.toString(true) << endl;
    out << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl
        << " & finalized Qubo is '" << compiler.qubo() << "'" << endl;
    QuboAnalyzer analyzeM(compiler.qubo());
    out << endl << "# of nodes: " << analyzeM.nodesNo() << "\t# of branches: "
        << analyzeM.branchesNo() << endl;
    const clock_t begin_time = clock();
    mM.solve();
    clock_t end_time = clock();
    out << endl << "Running time: "
        << to_string(float(end_time - begin_time) / CLOCKS_PER_SEC) << "s";
    out << endl << mM.solutions();

    out << endl << "--- Large number factorial:";
    const clock_t begin_time2 = clock();
    Qwhole M1("M", 132560640), p1(8, "p"), q1(8, "q"), r1(8, "r");
    Qassign<Qwhole> mM1 = M1 = p1 * q1 * r1;
    clock_t end_time2 = clock();
    out << endl << "Preparation time: "
        << to_string(float(end_time2 - begin_time2) / CLOCKS_PER_SEC) << "s";
    out << endl << mM1 << endl;
    compiler.reset(); mM1.compile(compiler);
    QuboAnalyzer analyzeM1(compiler.qubo());
    out << endl << "# of nodes: " << analyzeM1.nodesNo() << "\t# of branches: "
        << analyzeM1.branchesNo() << endl;

}

// REVIEW_START: prime candidates and a factoring check
namespace
{
    // For every candidate value of p, the first element of the binder, solve pId = a * b with a > 1 and b > 1. An exact solution is
    // a factorization (the candidate is composite); no exact solution, with
    // an exact solver, proves that the candidate is prime.
    void factorCandidates(ostream& out, const Qbinder& solutions,
                          size_t noSolutions)
    {
        // the binder's first element is the candidate p; the binder knows
        // its values, including Q bits with a known value (e.g. p0 = 1 in
        // p = 6s + 1), which are not in the samples
        Qwhole::Sp pP = dynamic_pointer_cast<Qwhole>(solutions.elements()[0]);
        const string& pId = pP->id();
        size_t pWidth = pP->noqbs();
        set<unsigned long long> candidates;
        for (size_t at = 0; at < noSolutions; at++)
            candidates.insert(stoull(pP->solutionValue(at).toString()));
        for (unsigned long long candidate : candidates)
        {
            Qwhole pc(pId, candidate), a(pWidth - 1, "a"), b(pWidth - 1, "b");
            Qassign<Qwhole> factors = pc = a * b;
            Qblock factoring;
            factoring = factors, a > Qwhole::_1, b > Qwhole::_1;
            Qevaluations evaluations = factoring.compute();
            out << " " << candidate << " = a * b, a > 1, b > 1: ";
            if (!Qsolver::Active()->valid())
            {
                out << "no exact solution, " << candidate << " is prime"
                    << endl;
                continue;
            }
            Qbinder ab(evaluations);
            ab = a, b;
            out << "composite" << endl << ab;
        }
        out << endl;
    }

    // The natural-looking "p is not a product" statement, and why it finds
    // every p: the unknowns of a block mean "there exist values", so
    // p != a * b, a > 1, b > 1 holds whenever some a, b > 1 have a product
    // other than p. "p is prime" (no a, b > 1 with a * b == p) is a "for
    // all" condition, which one statement can't express.
    void notAProduct(ostream& out)
    {
        Qwhole p(3, "p"), a(2, "a"), b(2, "b");
        Qblock notProduct;
        notProduct = p != a * b, (a > Qwhole::_1 & b > Qwhole::_1);
        out << "*** Not a product: p != a * b with a > 1 and b > 1" << endl
            << notProduct << endl;
        Qevaluations solution = notProduct.compute();
        Qbinder pab(solution);
        pab = p, a, b;
        out << " resulting in :" << endl << pab << UTestSection::Validity()
            << endl;
        out << "Every p from 0 to 7 appears, also 4 = 2 * 2 and 6 = 2 * 3: the" << endl
            << "block means 'there exist a, b > 1 whose product isn't p', which" << endl
            << "is true for almost every p. In ((a > 1) & (b > 1)) each > adds its" << endl
            << "constraint; the value a & b is not required to be anything. 'p is" << endl
            << "prime' means no a, b > 1 have a * b == p, a 'for all' condition;" << endl
            << "solve p == a * b, a > 1, b > 1 instead: an exact solution means" << endl
            << "composite, valid() false means prime (see the factoring above)." << endl;
    }

    // REVIEW_START: prime numbers in four steps (Voya, 27 Dec 2026)
    // 1. find the prime candidates p = 6s + 1 (or 6s - 1), s > 0,
    // 2. find the non-primes among them in one run: the same block with
    //    p == a * b, a > 1, b > 1 added,
    // 3. remove the non-primes from the candidates,
    // 4. the rest are the primes.
    set<unsigned long long> values(const Qevaluations& solutions, Qwhole& p)
    {
        Qbinder binder(solutions);
        binder = p;
        Qwhole::Sp pP = dynamic_pointer_cast<Qwhole>(binder.elements()[0]);
        set<unsigned long long> found;
        for (size_t at = 0; at < solutions.size(); at++)
            found.insert(stoull(pP->solutionValue(at).toString()));
        return found;
    }

    void printSet(ostream& out, const string& title,
                  const set<unsigned long long>& numbers)
    {
        out << title << ":";
        for (unsigned long long number : numbers) out << " " << number;
        out << endl;
    }

    void primes6s(ostream& out, bool plus)
    {
        string form = plus ? "6s + 1" : "6s - 1";
        Qwhole prime(6, "p"), s(3, "s"), a(4, "a"), b(4, "b"), _6("6_", 6);
        Qassign<Qwhole> candidate = plus ? (prime = _6 * s + Qwhole::_1)
                                         : (prime = _6 * s - Qwhole::_1);
        out << "*** Primes p = " << form << ", s > 0, with a 6-qubit p and a"
            << " 3-qubit s" << endl;
        // 1. prime candidates
        Qblock candidates;
        candidates = candidate, s > Qwhole::_0;
        out << "1. Prime candidates:" << endl << candidates << endl;
        set<unsigned long long> all = values(candidates.compute(), prime);
        printSet(out, "   p", all);
        // 2. non-primes among the candidates, in one run
        Qblock nonPrimes;
        nonPrimes = candidate, s > Qwhole::_0, prime == a * b,
                    a > Qwhole::_1, b > Qwhole::_1;
        out << "2. Non-primes among them:" << endl << nonPrimes << endl;
        Qevaluations composite = nonPrimes.compute();
        Qbinder pab(composite);
        pab = prime, a, b;
        out << pab;
        set<unsigned long long> nonPrime = values(composite, prime);
        printSet(out, "   p", nonPrime);
        // 3. and 4. remove the non-primes: the rest are primes
        set<unsigned long long> primes;
        for (unsigned long long candidateValue : all)
            if (nonPrime.find(candidateValue) == nonPrime.end())
                primes.insert(candidateValue);
        printSet(out, "3. and 4. Primes (candidates without the non-primes)",
                 primes);
        out << endl;
    }
    // REVIEW_END

    // Prime candidates p = s^2 + k t^2 with p mod 8 = 1, filtered by trial
    // division: for p <= 31 (5 Q bits) a composite odd p has a factor 3 or 5
    // (a factor <= sqrt(31)). With a constant divisor, "p isn't divisible by
    // 3" is a statement whose unknowns exist (the quotient and remainder of
    // p % 3), so it can be part of the block.
    void trialDivision(ostream& out, unsigned long long k)
    {
        Qwhole prime(5, "p"), s(2, "s"), t(1, "t"), K(to_string(k) + "_", k),
               _3("3_", 3), _5("5_", 5), _0("0_", 0);
        Qbin _7("7_", 7);
        Qassign<Qwhole> form = prime = s * s + K * t * t;
        Qassign<Qbin> p1mod8 = Qbin::_1 = prime & _7;
        Qassign<Qbin> s1mod2 = Qbin::_1 = s & Qwhole::_1;
        Qassign<Qbin> t1mod2 = Qbin::_1 = t & Qwhole::_1;
        Qblock primeNo;
        primeNo = form, p1mod8, s1mod2, t1mod2,
                  (prime % _3) != _0, (prime % _5) != _0;
        out << "*** Prime candidates p = s^2 + " << k << "t^2, p mod 8 = 1, "
            << "p % 3 != 0, p % 5 != 0:" << endl << primeNo << endl;
        Qevaluations solution = primeNo.compute();
        Qbinder pst(solution);
        pst = prime, s, t;
        out << " resulting in :" << endl << pst << UTestSection::Validity() << endl;
    }
}
// REVIEW_END

void dann5test::QwholePrimeUTest::operator()(ostream& out)
{
    // REVIEW_START: prime candidates
    out << "Each block finds the numbers p of a form, e.g. s^2 + 8t^2 with" << endl
        << "p mod 8 = 1. Every prime with p mod 8 = 1 has that form, but not" << endl
        << "every number of that form is prime, so the results are prime" << endl
        << "candidates. Each candidate is then factored: p = a * b with" << endl
        << "a > 1 and b > 1. A factorization exists for a composite number;" << endl
        << "for a prime there is no exact solution. A solver finds values" << endl
        << "that exist (a factorization), so 'p is prime' (no a, b exist)" << endl
        << "can't be one statement; it is shown by valid() being false." << endl;
    // REVIEW_END
    p3_s2t(out);
    p5_s4t(out);
    p1_s8t(out);
    p1_s16t(out);
    p1_s8st8t(out);
    p7_s4st2t(out);
    // REVIEW_START: trial division
    out << "Trial division: for p <= 31 an odd composite p has a factor 3 or" << endl
        << "5, so adding p % 3 != 0 and p % 5 != 0 to the block leaves only" << endl
        << "primes (9 and 25 above are removed). This works because the" << endl
        << "divisors are constants; it needed carries of two additions into" << endl
        << "the same variable p to have their own names (fixed 27 Dec 2026)." << endl;
    trialDivision(out, 8);
    trialDivision(out, 16);
    notAProduct(out);
    // REVIEW_END
}

void dann5test::QwholePrimeUTest::p3_s2t(ostream& out)
{
    Qwhole prime(5, "p"), s(2, "s"), t(1, "t"), _2("2_", 2);
    Qblock primeNo;
    {
        Qbin _3("3_", 3), _7("7_", 7);
        Qassign<Qwhole> p_s2_2t2 = prime = s * s + _2 * t * t;
        Qassign<Qbin> p3mod8 = _3 = prime & _7;
        Qassign<Qbin> s1mod2 = Qbin::_1 = s & Qwhole::_1;
        Qassign<Qbin> t1mod2 = Qbin::_1 = t & Qwhole::_1;
        Qblock gcd1;
        {
            Qwhole d(1, "d");
            gcd1 = s = s * d,
                t = t * d,
                d == Qwhole::_1;
        }
        primeNo = p_s2_2t2, p3mod8, s1mod2, t1mod2, gcd1;
    }
    QuboCompiler noFnlCmplr(false); primeNo.compile(noFnlCmplr);
    QuboCompiler compiler; primeNo.compile(compiler);
    out << "Prime Number\n Code" << endl << primeNo << endl
        << " Logic: " << primeNo.toString(true) << endl;
    out << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl
            << " & finalized Qubo is '" << compiler.qubo() << "'" << endl;
    QuboAnalyzer analyse(compiler.qubo());
    out << endl
        << "*** Prime candidates p = s^2 + 2t^2, p mod 8 = 3, gcd(s,t) = 1 has: "
        << analyse.nodesNo() << " # of node and # of branches: "
        << analyse.branchesNo() << endl;
    Qevaluations solution = primeNo.compute();
    Qbinder pst(solution);
    pst = prime, s, t;
    out << " resulting in :" << endl << pst << endl;
    factorCandidates(out, pst, solution.size()); // REVIEW: factoring check
}

void dann5test::QwholePrimeUTest::p5_s4t(ostream& out)
{
    Qwhole prime(5, "p"), s(2, "s"), t(1, "t"), _4("4_", 4);
    Qblock primeNo;
    {
        Qbin _5("5_", 5), _7("7_", 7);
        Qassign<Qwhole> p_s2_4t2 = prime = s * s + _4 * t * t;
        Qassign<Qbin> p5mod8 = _5 = prime & _7;
        Qassign<Qbin> s1mod2 = Qbin::_1 = s & Qwhole::_1;
        Qassign<Qbin> t1mod2 = Qbin::_1 = t & Qwhole::_1;
        Qblock gcd1;
        {
            Qwhole d(1, "d");
            gcd1 = s = s * d,
                t = t * d,
                d == Qwhole::_1;
        }
        primeNo = p_s2_4t2, p5mod8, s1mod2, t1mod2, gcd1;
    }
    QuboCompiler noFnlCmplr(false); primeNo.compile(noFnlCmplr);
    QuboCompiler compiler; primeNo.compile(compiler);
    out << "Prime Number\n Code" << endl << primeNo << endl
        << " Logic: " << primeNo.toString(true) << endl;
    out << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl
            << " & finalized Qubo is '" << compiler.qubo() << "'" << endl;
    QuboAnalyzer analyse(compiler.qubo());
    out << endl
        << "*** Prime candidates p = s^2 + 4t^2, p mod 8 = 5, gcd(s,t) = 1 has: "
        << analyse.nodesNo() << " # of node and # of branches: "
        << analyse.branchesNo() << endl;
    Qevaluations solution = primeNo.compute();
    Qbinder pst(solution);
    pst = prime, s, t;
    out << " resulting in :" << endl << pst << endl;
    factorCandidates(out, pst, solution.size()); // REVIEW: factoring check
}

void dann5test::QwholePrimeUTest::p1_s8t(ostream& out)
{
    Qwhole prime(5, "p"), s(2, "s"), t(1, "t"), _8("8_", 8);
    Qblock primeNo;
    {
        Qbin _7("7_", 7);
        Qassign<Qwhole> p_s2_8t2 = prime = s * s + _8 * t * t;
        Qassign<Qbin> p1mod8 = Qbin::_1 = prime & _7;
        Qassign<Qbin> s1mod2 = Qbin::_1 = s & Qwhole::_1;
        Qassign<Qbin> t1mod2 = Qbin::_1 = t & Qwhole::_1;
        Qblock gcd1;
        {
            Qwhole d(1, "d");
            gcd1 = s = s * d,
                t = t * d,
                d == Qwhole::_1;
        }
        primeNo = p_s2_8t2, p1mod8, s1mod2, t1mod2, gcd1;
    }
    QuboCompiler noFnlCmplr(false); primeNo.compile(noFnlCmplr);
    QuboCompiler compiler; primeNo.compile(compiler);
    out << "Prime Number\n Code" << endl << primeNo << endl
        << " Logic: " << primeNo.toString(true) << endl;
    out << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl
            << " & finalized Qubo is '" << compiler.qubo() << "'" << endl;
    QuboAnalyzer analyse(compiler.qubo());
    out << endl
        << "*** Prime candidates p = s^2 + 8t^2, p mod 8 = 1, gcd(s,t) = 1 has: "
        << analyse.nodesNo() << " # of node and # of branches: "
        << analyse.branchesNo() << endl;

    Qevaluations solution = primeNo.compute();
    Qbinder pst(solution);
    pst = prime, s, t;
    out << " resulting in :" << endl << pst << endl;
    factorCandidates(out, pst, solution.size()); // REVIEW: factoring check
}

void dann5test::QwholePrimeUTest::p1_s16t(ostream& out)
{
    Qwhole prime(5, "p"), s(2, "s"), t(1, "t"), _16("16_", 16);
    Qroutine primeNo("prime");
    {
        Qbin _7("7_", 7);
        Qassign<Qwhole> p_s2_16t2 = prime = s * s + _16 * t * t;
        Qassign<Qbin> p1mod8 = Qbin::_1 = prime & _7;
        Qassign<Qbin> s1mod2 = Qbin::_1 = s & Qwhole::_1;
        Qassign<Qbin> t1mod2 = Qbin::_1 = t & Qwhole::_1;
        Qblock gcd1;
        {
            Qwhole d(1, "d");
            gcd1 = s = s * d,
                t = t * d,
                d == Qwhole::_1;
        }
        primeNo = p_s2_16t2, p1mod8, s1mod2, t1mod2, gcd1;
    }
    QuboCompiler noFnlCmplr(false); primeNo.compile(noFnlCmplr);
    QuboCompiler compiler; primeNo.compile(compiler);
    out << "Prime Number\n Code" << endl << primeNo << endl
        << " Logic: " << primeNo.toString(true) << endl;
    out << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl
            << " & finalized Qubo is '" << compiler.qubo() << "'" << endl;
    QuboAnalyzer analyse(compiler.qubo());
    out << endl
        << "*** Prime candidates p = s^2 + 16t^2, p mod 8 = 1, gcd(s,t) = 1 has: "
        << analyse.nodesNo() << " # of node and # of branches: "
        << analyse.branchesNo() << endl;

    Qevaluations solution = primeNo.compute();
    Qbinder pst(solution);
    pst = prime, s, t;
    out << " resulting in :" << endl << pst << endl;
    factorCandidates(out, pst, solution.size()); // REVIEW: factoring check
}

void dann5test::QwholePrimeUTest::p1_s8st8t(ostream& out)
{
    Qwhole prime(5, "p"), s(2, "s"), t(1, "t"), _8("8_", 8);
    Qblock primeNo;
    {
        Qbin _7("7_", 7);
        Qassign<Qwhole> p_s2_8st_8t2 = prime = s * s + _8 * s * t + _8 * t * t;
        Qassign<Qbin> p1mod8 = Qbin::_1 = prime & _7;
        Qassign<Qbin> s1mod2 = Qbin::_1 = s & Qwhole::_1;
        Qassign<Qbin> t1mod2 = Qbin::_1 = t & Qwhole::_1;
        Qblock gcd1;
        {
            Qwhole d(1, "d");
            gcd1 = s = s * d,
                t = t * d,
                d == Qwhole::_1;
        }
        primeNo = p_s2_8st_8t2, p1mod8, s1mod2, t1mod2, gcd1;
    }
    QuboCompiler noFnlCmplr(false); primeNo.compile(noFnlCmplr);
    QuboCompiler compiler; primeNo.compile(compiler);
    out << "Prime Number\n Code" << endl << primeNo << endl
        << " Logic: " << primeNo.toString(true) << endl;
    out << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl
        << " & finalized Qubo is '" << compiler.qubo() << "'" << endl;
    QuboAnalyzer analyse(compiler.qubo());
    out << endl
        << "*** Prime candidates p = s2 + 8st + 8t2, p mod 8 = 1, gcd(s,t) = 1 has: "
        << analyse.nodesNo() << " # of node and # of branches: "
        << analyse.branchesNo() << endl;

    // REVIEW_START: solved with the elimination solver (it was too big
    // for the exhaustive solver)
    ///*  Commente out due to a high # of nodes
    //Qevaluations solution = primeNo.compute();
    //Qbinder pst(solution);
    //pst = prime, s, t;
    //out << " resulting in :" << endl << pst << endl;
    //*/
    Qevaluations solution = primeNo.compute();
    Qbinder pst(solution);
    pst = prime, s, t;
    out << " resulting in :" << endl << pst << endl;
    factorCandidates(out, pst, solution.size());
    // REVIEW_END
}

void dann5test::QwholePrimeUTest::p7_s4st2t(ostream& out)
{
    Qwhole prime(5, "p"), s(2, "s"), t(1, "t"), _2("2_", 2), _4("4_", 4);
    Qblock primeNo;
    {
        Qbin _7("7_", 7);
        Qassign<Qwhole> p_s2_4st_2t2 = prime = s * s + _4 * s * t + _2 * t * t;
        Qassign<Qbin> p7mod8 = _7 = prime & _7;
        Qassign<Qbin> s1mod2 = Qbin::_1 = s & Qwhole::_1;
        Qassign<Qbin> t1mod2 = Qbin::_1 = t & Qwhole::_1;
        Qblock gcd1;
        {
            Qwhole d(1, "d");
            gcd1 = s = s * d,
                t = t * d,
                d == Qwhole::_1;
        }
        primeNo = p_s2_4st_2t2, p7mod8, s1mod2, t1mod2, gcd1;
    }
    QuboCompiler noFnlCmplr(false); primeNo.compile(noFnlCmplr);
    QuboCompiler compiler; primeNo.compile(compiler);
    out << "Prime Number\n Code" << endl << primeNo << endl
        << " Logic: " << primeNo.toString(true) << endl;
    out << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl
            << " & finalized Qubo is '" << compiler.qubo() << "'" << endl;
    QuboAnalyzer analyse(compiler.qubo());
    out << endl
        << "*** Prime candidates p = s2 + 4st + 2t2, p mod 8 = 7, gcd(s,t) = 1 has: "
        << analyse.nodesNo() << " # of node and # of branches: "
        << analyse.branchesNo() << endl;

    // REVIEW_START: solved with the elimination solver (it was too big
    // for the exhaustive solver)
    ///*  Commente out due to a high # of nodes
    //Qevaluations solution = primeNo.compute();
    //Qbinder pst(solution);
    //pst = prime, s, t;
    //out << " resulting in :" << endl << pst << endl;
    //*/
    Qevaluations solution = primeNo.compute();
    Qbinder pst(solution);
    pst = prime, s, t;
    out << " resulting in :" << endl << pst << endl;
    factorCandidates(out, pst, solution.size());
    // REVIEW_END
}

void dann5test::QwholePrime6UTest::operator()(ostream& out)
{
    // REVIEW_START: prime candidates
    out << "Every prime above 3 has the form 6s - 1 or 6s + 1, but not every" << endl
        << "number of that form is prime (e.g. 25 = 6 * 4 + 1), so the results" << endl
        << "are prime candidates; each is factored as in Prime numbers." << endl;
    // REVIEW_END
    p6sm1(out);
    pp1e6s(out);
    p6sp1(out);
    // REVIEW_START: prime numbers in four steps
    out << "Prime numbers in four steps: 1. the solver finds the prime" << endl
        << "candidates; 2. in one more run it finds the non-primes among them" << endl
        << "(the same block with p == a * b, a > 1, b > 1); 3. the non-primes" << endl
        << "are removed from the candidates; 4. the rest are the primes. Step 2" << endl
        << "finds all non-primes at once; checking each candidate on its own" << endl
        << "(as above) needs one run per candidate. 'p is prime' itself can't be" << endl
        << "one statement: it says no a, b exist, and a solver finds values" << endl
        << "that exist." << endl;
    primes6s(out, true);
    primes6s(out, false);
    // REVIEW_END
}

void dann5test::QwholePrime6UTest::p6sm1(ostream& out)
{
    Qwhole prime(4, "p"), s(2, "s"), _6("6_", 6);
    Qblock prime6m1;
    {
        prime6m1 = prime = _6 * s - Qwhole::_1;
    }
    QuboCompiler noFnlCmplr(false); prime6m1.compile(noFnlCmplr);
    QuboCompiler compiler; prime6m1.compile(compiler);
    out << "Prime Number\n Code" << endl << prime6m1 << endl
        << " Logic: " << prime6m1.toString(true) << endl;
    out << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl
        << " & finalized Qubo is '" << compiler.qubo() << "'" << endl;
    QuboAnalyzer analyse(compiler.qubo());
    //out << endl << "*** Prime number p = 6s - 1 has: " << analyse.nodesNo()
    out << endl << "*** Prime candidates p = 6s - 1 has: " << analyse.nodesNo() // REVIEW
        << " # of node and # of branches: " << analyse.branchesNo() << endl;
    Qevaluations solution = prime6m1.compute();
    Qbinder pst(solution);
    pst = prime, s;
    out << " resulting in :" << endl << pst << endl;
    // REVIEW_START: why s = 3 is missing
    out << "s = 0 would give -1 (a Q whole can't be negative) and s = 3 would" << endl
        << "give 17, which doesn't fit in the 4-qubit p (0..15), so neither is" << endl
        << "a solution. p = 6s + 1 below declares a 5-qubit p (0..31)." << endl;
    // REVIEW_END
    factorCandidates(out, pst, solution.size()); // REVIEW: factoring check
}

void dann5test::QwholePrime6UTest::pp1e6s(ostream& out)
{
    Qwhole prime(4, "p"), s(2, "s"), _6("6_", 6);
    Qexpr<Qwhole> prmXpr(_6 * s == prime + Qwhole::_1);
    QuboCompiler noFnlCmplr(false); prmXpr.compile(noFnlCmplr);
    QuboCompiler compiler; prmXpr.compile(compiler);
    out << "Prime Number\n Code" << endl << prmXpr << endl
        << " Logic: " << prmXpr.toString(true) << endl;
    out << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl
        << " & finalized Qubo is '" << compiler.qubo() << "'" << endl;
    QuboAnalyzer analyseX(compiler.qubo());
    // REVIEW_START: the equation form of 6s - 1
    //out << endl << "*** Prime number p = 6s - 1 has: " << analyseX.nodesNo()
    out << endl << "The same candidates written as an equation: the subtraction" << endl
        << "p = 6s - 1 and the equation 6s == p + 1 must give the same results."
        << endl;
    out << endl << "*** Prime candidates 6s == p + 1 (p = 6s - 1 written as an "
        << "equation) has: " << analyseX.nodesNo()
    // REVIEW_END
        << " # of node and # of branches: " << analyseX.branchesNo() << endl;
    Qevaluations solutionX = prmXpr.compute();
    Qbinder pstX(solutionX);
    pstX = prime, s;
    out << " resulting in :" << endl << pstX << endl;
    factorCandidates(out, pstX, solutionX.size()); // REVIEW: factoring check
}

void dann5test::QwholePrime6UTest::p6sp1(ostream& out)
{
    Qwhole prime(5, "p"), s(2, "s"), _6("6_", 6);
    Qblock prime6p1;
    {
        // REVIEW_START: s = 0 gives p = 1, which is not prime (and has no
        // factorization a * b with a, b > 1 either), so s > 0
        //prime6p1 = prime = _6 * s + Qwhole::_1;
        prime6p1 = prime = _6 * s + Qwhole::_1, s > Qwhole::_0;
        // REVIEW_END
    }
    QuboCompiler noFnlCmplr(false); prime6p1.compile(noFnlCmplr);
    QuboCompiler compiler; prime6p1.compile(compiler);
    out << "Prime Number\n Code" << endl << prime6p1 << endl
        << " Logic: " << prime6p1.toString(true) << endl;
    out << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl
        << " & finalized Qubo is '" << compiler.qubo() << "'" << endl;
    QuboAnalyzer analyse2(compiler.qubo());
    //out << endl << "*** Prime number p = 6s + 1 has: "
    out << endl << "*** Prime candidates p = 6s + 1, s > 0 has: " // REVIEW
        << analyse2.nodesNo() << " # of node and # of branches: " << analyse2.branchesNo() << endl;
    Qevaluations solution2 = prime6p1.compute();
    Qbinder pst2(solution2);
    pst2 = prime, s;
    out << " resulting in :" << endl << pst2 << endl;
    factorCandidates(out, pst2, solution2.size()); // REVIEW: factoring check
}

// REVIEW_START: exact and compromise test sections
template<> void dann5test::ArithmeticCompromiseUTest<Qwhole>::operator()(ostream& out)
{
    // z - (5 - x) with a 1-qubit z: 5 - x is 2..5, so z can't be big enough
    Qwhole x(2, "x"), y("y", 5), z(1, "z");
    Qexpr<Qwhole> qwExpr = y - x;
    Qexpr<Qwhole> qwxExpr = z - qwExpr;
    QuboCompiler noFnlCmplr(false); qwxExpr.compile(noFnlCmplr);
    QuboCompiler compiler; qwxExpr.compile(compiler);
    out << "z - (5 - x) with a 1-qubit z: z is declared as 0 or 1, but 5 - x" << endl
        << "is 2..5 and a Q whole result can't be negative. A Q whole is" << endl
        << "extended with 0 Q bits, so the declared width is kept and no" << endl
        << "exact solution exists; the solver returns its best compromise" << endl
        << "and valid() is false. To get solutions, declare z wider (see the" << endl
        << "3-qubit z in Arithmetic Expressions). Extending z with free Q bits" << endl
        << "would silently make z wider, and the printed 1-qubit z would not" << endl
        << "be the value used." << endl;
    out << "Subtraction Expression" << endl << qwxExpr << endl
        << " Dann5 virtual code: " << qwxExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << qwxExpr.solve() << endl
        << Validity() << endl;
}

template<> void dann5test::AssignmentCompromiseUTest<Qwhole>::operator()(ostream& out)
{
    // y = 6 = r - x with a 2-qubit r: r would have to be at least 6
    Qwhole r(2, "r"), x(3, "x");
    Qwhole y("y", 6), z(2, "z"), k(2, "k");
    Qassign<Qwhole> a1 = y = r - x, a2 = k = y - z;
    Qblock blck;
    blck = a1, a2;
    QuboCompiler noFnlCmplr(false); blck.compile(noFnlCmplr);
    QuboCompiler compiler; blck.compile(compiler);
    out << "{ y = 6 = r - x; k = y - z } with a 2-qubit r: r - x = 6 means" << endl
        << "r = x + 6, so r would have to be at least 6, but r is declared" << endl
        << "as 0..3. The declared width is kept (a Q whole is extended with" << endl
        << "0 Q bits), so no exact solution exists; the solver returns its" << endl
        << "best compromise and valid() is false. With a 3-qubit r (0..7)" << endl
        << "there are solutions; see y = 2 in Assignments for an exact one." << endl;
    out << "Subtraction Expression" << endl << blck << endl
        << " Dann5 virtual code: " << blck.toString(true) << endl;
    out << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl
        << " & finalized Qubo is '" << compiler.qubo() << "'" << endl;
    out  << " resulting in :" << endl << blck.solve() << endl
        << Validity() << endl;
}
// REVIEW_END

// REVIEW_START: modulo, moved from d5_ta.cpp (simpleModTest, runModCase and
// modTest), where they were run by hand. The run times they printed are left
// out: a baseline can't hold them.
namespace
{
    // Prints r = n % d, the number of nodes and branches of its finalized
    // QUBO, and its solutions (runModCase in d5_ta.cpp)
    void showModulo(ostream& out, Qwhole& r, Qwhole& n, Qwhole& d)
    {
        Qassign<Qwhole> modAssign = r = n % d;
        QuboCompiler compiler;
        modAssign.compile(compiler);
        QuboAnalyzer analyzer(compiler.qubo());
        out << modAssign << endl << analyzer.nodesNo() << " nodes & "
            << analyzer.branchesNo() << " branches" << endl
            << modAssign.solve();
    }
}

template<> void dann5test::ModuloUTest<Qwhole>::operator()(ostream& out)
{
    out << "r = n % d means n == q * d + r with 0 <= r < d, for some quotient q."
        << endl << "r has the same width as d." << endl << endl;
    {
        Qwhole r(2, "r"), n("n", 13), d("d", 3);
        out << "Both values known, 13 % 3:" << endl;
        showModulo(out, r, n, d);
        out << endl;
    }
    {
        Qwhole r(2, "r"), n(3, "n"), d(2, "d");
        out << "Both unknown: every n and d but d = 0, which has no remainder:"
            << endl;
        showModulo(out, r, n, d);
        out << endl;
    }
    {
        Qwhole r(2, "r"), n(4, "n"), d("d", 3);
        out << "An unknown 4 Q bit number, known divisor 3:" << endl;
        showModulo(out, r, n, d);
        out << endl;
    }
    {
        Qwhole r(2, "r"), n(4, "n"), d(2, "d"), f(2, "f");
        out << "The same relation written as a routine, n = r + f * d, r < d,"
            << endl << "0 < n, with a binder to show r, n, d and the quotient f"
            << endl << "(modTest in d5_ta.cpp):" << endl;
        Qbinder modBinder;
        modBinder << r << n << d << f;
        Qroutine mod("r = n % d");
        mod = n = r + f * d, (r < d), (Qwhole::_0 < n);
        QuboCompiler compiler;
        mod.compile(compiler);
        QuboAnalyzer analyzer(compiler.qubo());
        out << mod << endl << analyzer.nodesNo() << " nodes & "
            << analyzer.branchesNo() << " branches" << endl;
        modBinder.add(mod.compute());
        out << modBinder << endl;
    }
}

template<> void dann5test::ModuloCompromiseUTest<Qwhole>::operator()(ostream& out)
{
    Qwhole r(2, "r"), n("n", 7), d("d", 0);
    out << "7 % 0 has no remainder (division by 0). The solver returns its"
        << endl << "best compromise and valid() is false:" << endl;
    showModulo(out, r, n, d);
    out << UTestSection::Validity() << endl;
}
// REVIEW_END

UTestQwhole::UTestQwhole()
{
    add(make_shared<InitUTest<Qwhole>>());
    add(make_shared<BitwiseUTest<Qwhole>>());
    add(make_shared<ArithmeticUTest<Qwhole>>());
    add(make_shared<ArithmeticCompromiseUTest<Qwhole>>()); // REVIEW: compromise
    add(make_shared<ComparisonUTest<Qwhole>>());
    add(make_shared<AssignmentUTest<Qwhole>>());
    add(make_shared<AssignmentCompromiseUTest<Qwhole>>()); // REVIEW: compromise
    add(make_shared<FactorialUTest<Qwhole>>());
    // REVIEW: modulo, moved from d5_ta.cpp
    add(make_shared<ModuloUTest<Qwhole>>());
    add(make_shared<ModuloCompromiseUTest<Qwhole>>());
    add(make_shared<QwholePrimeUTest>());
    add(make_shared<QwholePrime6UTest>());
    // ComparisonLogicUTest<Qwhole> is defined above but was not run
    // by runAll() before either:
    // add(make_shared<ComparisonLogicUTest<Qwhole>>());
}
// REVIEW_END
