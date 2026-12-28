// REVIEW_START: unit-test sections as function objects (new file)
#include "UTestSection.h"
#include <Qsolver.h>

#include <Qwhole.h>
#include <Qblock.h>
#include <Qroutine.h>
#include <Qbinder.h>
#include <Qubo.h>
#include <QuboCompiler.h>
#include <QuboAnalyzer.h>
#include <D5QuboSolver.h>
#include <Qint.h>

using namespace dann5test;
using namespace dann5;
using namespace dann5::ocean;

string UTestSection::Validity()
{
    Qsolver::Sp pSolver = Qsolver::Active();
    bool valid = (pSolver != nullptr) && pSolver->valid();
    return string(" valid: ") + (valid ? "true" : "false");
}

// The bitwise test shared by Q whole and Q integer (it was the same in
// UTestQwhole.cpp and UTestQint.cpp)
template <typename Q_Type>
void BitwiseUTest<Q_Type>::operator()(ostream& out)
{
    Q_Type x(3, "x"), y("y", 5), _0("_0", 0), _1("_1", 1);
    Qexpr<Qbin> xI = ~x;
 
    QuboCompiler compiler; xI.compile(compiler);
    out << "Expression '~x', INVERT (not) x is: " << xI << endl
        << " Dann5 virtual code: " << xI.toString(true) << endl;
    out << " It's Qubo is '" << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << xI.solve() << endl;

    Qexpr<Qbin> qbExpr = x & y;
    compiler.reset(); qbExpr.compile(compiler);
    out << "Expression AND: " << qbExpr << endl
        << " Dann5 virtual code: " << qbExpr.toString(true) << endl
        << " It's Qubo is '" << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << qbExpr.solve() << endl;

    qbExpr = x.nand(y);
    compiler.reset(); qbExpr.compile(compiler);
    out << "Expression NAND: " << qbExpr << endl
        << " Dann5 virtual code: " << qbExpr.toString(true) << endl
        << " It's Qubo is '" << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << qbExpr.solve() << endl;

    x.resize(4);
    out << "**** x has been resized to 4 qbits ****" << endl
        << " decomposed: " << x.toString(true) << endl << endl;

    qbExpr = x | y;
    compiler.reset(); qbExpr.compile(compiler);
    out << "Expression OR: " << qbExpr << endl
        << " Dann5 virtual code: " << qbExpr.toString(true) << endl
        << " It's Qubo is '" << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << qbExpr.solve() << endl;

    qbExpr = x.nor(y);
    compiler.reset(); qbExpr.compile(compiler);
    out << "Expression NOR: " << qbExpr << endl
        << " Dann5 virtual code: " << qbExpr.toString(true) << endl
        << " It's Qubo is '" << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << qbExpr.solve() << endl;

    x[2].value(0);
    out << "**** x's 2nd qbit is set to 0 ****" << endl
        << " decomposed: " << x.toString(true) << endl << endl;

    qbExpr = x ^ y;
    compiler.reset(); qbExpr.compile(compiler);
    out << "Expression UNLIKE (XOR): " << qbExpr << endl
        << " Dann5 virtual code: " << qbExpr.toString(true) << endl
        << " It's Qubo is '" << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << qbExpr.solve() << endl;

    qbExpr = x.nxor(y);
    compiler.reset(); qbExpr.compile(compiler);
    out << "Expression ALIKE (NXOR): " << qbExpr << endl
        << " Dann5 virtual code: " << qbExpr.toString(true) << endl
        << " It's Qubo is '" << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << qbExpr.solve() << endl;

    x.resize(2); y.resize(2);
    out << "**** x & y have been resized to 2 qbits ****" << endl
        << " decomposed: " << x.toString(true) << endl
        << " decomposed: " << y.toString(true) << endl << endl;

    qbExpr = (_1 & (x.nand(y))) ^ (Qbin(_0).alike(y | x));
    QuboCompiler noFnlCmplr(false); qbExpr.compile(noFnlCmplr);
    compiler.reset(); qbExpr.compile(compiler);
    out << "Complex Expression" << endl << qbExpr << endl
        << " Dann5 virtual code: " << qbExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl;
    out << endl << " & finalized Qubo is '"
        << compiler.qubo()<< "'" << endl;
    out << " resulting in :" << endl << qbExpr.solve() << endl;
}

// the types that use the generic body
template class dann5test::BitwiseUTest<Qwhole>;
template class dann5test::BitwiseUTest<Qint>;
// REVIEW_END
