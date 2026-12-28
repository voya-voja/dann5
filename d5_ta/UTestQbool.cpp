//
//  UTestQbool.cpp
//  d5o_ta_Xc
//
//  Created by Nebojsa Vojinovic on 2022-12-23.
//
#include "UTestQbool.hpp"

#include <Qbool.h>
#include <Qvalue.h>
#include <Qubo.h>
#include <QuboCompiler.h>
#include <QuboAnalyzer.h>
#include <Qbinder.h>

using namespace dann5test;

using namespace dann5;
using namespace dann5::ocean;
#include "UTestSection.h" // REVIEW: unit-test sections

// REVIEW_START: unit-test sections as function objects
// Each test method of this suite became the operator() of a section
// (see UTestSection.h); the bodies are unchanged. The constructor adds
// the sections in the order runAll() ran them.

template<> void dann5test::InitUTest<Qbool>::operator()(ostream& out)
{
    // Default constructor initializes Q bool with an empty id and
    // superposition value, plus initialize Q bool with a given id and
    // superposition value
    Qbool dcQbool, idQbool("id");
    out << "Qbool default constructor: " << dcQbool.toString()
        << ", creates an object with empty id, i.e. '',"
        << " which is set to superposition state, i.e. S" << endl
        << "Qbool with an id in quantum space as 'id' will be represented as " << idQbool.toString()
        << " is set to superposition state, too." << endl;
    

    // Initialize Q bool with a given id and value.
    // If value is different from 0 or 1, Qbool into superposition state
    Qbool aIsT("a", Qbool::cTrue), bIsS("b", 5), fIsF("f", false), tIs1("t", 1);
    out << "Qbool with an id 'a' is set to value 'Qbool::cTrue':" << endl;
    out << " toString() => " << aIsT.toString() << endl
        << " toString(false, 0) => " << aIsT.toString(false, 0) << endl
        << " toString(true) => " << aIsT.toString(true) << endl
        << " toString(true, 0) => " << aIsT.toString(true, 0) << endl;
    out << endl << "'f' was set using false, and it is "
        << fIsF.toString() << endl;
    out << endl << "'t' was set using 1, and it is " << tIs1.toString() << endl;
    out << endl << "'b' was set to 5, but it is " << bIsS.toString() << endl;

    Qbool cQbool(aIsT);
    out << "A copy of 'a' has id '" << cQbool.id() << "', value "
        << to_string(cQbool.value()) << " and representation " << cQbool << endl;
    cQbool.value(4);
    out << "After the copy of 'a' is set to 4 => " << cQbool.toString() << endl;
    
    cQbool.value(Qbool::cFalse);
    out << "After the copy of 'a' is set to 'Qbool::cFalse' => "
        << cQbool.toString() << endl;
    
    cQbool.value(cSuperposition);
    out << "After the copy of 'a' is set to S => " << cQbool.toString() << endl;
}

template<> void dann5test::LogicalUTest<Qbool>::operator()(ostream& out)
{
    Qbool x("x"), y("y", 5), _F("_F", false), _T("_1", 1);
    Qexpr<Qbool> xI = ~x;

    Qubo q;
    out << q;
    QuboCompiler compiler; xI.compile(compiler);
    out << "Expression '~x', NOT (invert) x is: " << xI << endl
        << " Dann5 virtual code: " << xI.toString(true) << endl
        << " It's Qubo is '" << compiler.qubo() << "'" << endl
        << " resulting in :" << endl << xI.solve() << endl;
    Qexpr<Qbool> qbExpr = x & y;
    compiler.reset(); qbExpr.compile(compiler);
    out << "Expression AND: " << qbExpr << endl
        << " Dann5 virtual code: " << qbExpr.toString(true) << endl
        << " It's Qubo is '" << compiler.qubo() << "'" << endl
        << " resulting in :" << endl << qbExpr.solve() << endl;

    qbExpr = x | y;
    compiler.reset(); qbExpr.compile(compiler);
    out << "Expression OR: " << qbExpr << endl
        << " Dann5 virtual code: " << qbExpr.toString(true) << endl
        << " It's Qubo is '" << compiler.qubo() << "'" << endl
        << " resulting in :" << endl << qbExpr.solve() << endl;
}

template<> void dann5test::ComparisonUTest<Qbool>::operator()(ostream& out)
{
    Qbool x("x"), y("y", 5), z("z"), _F("_F", false), _T("_1", 1);

    Qexpr<Qbool> xEq = (x == y), xNe = (x != z), xXnYeZ0 = x != y == z,
                    xXnYeZ1= (x != y) == z, xXnYeZ2 = x != (y == z);

    QuboCompiler compiler; xEq.compile(compiler);
    out << xEq.toString() << " decomposed: " << xEq.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xEq.solve() << endl;
    compiler.reset(); xNe.compile(compiler);
    out << xNe.toString() << " decomposed: " << xNe.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xNe.solve() << endl;
    compiler.reset(); xXnYeZ0.compile(compiler);
    out << "x != y == z decomposed: " << xXnYeZ0.toString(true) << endl
        << "Qubo: " << compiler.qubo() << endl << xXnYeZ0.solve() << endl;
    compiler.reset(); xXnYeZ1.compile(compiler);
    out << xXnYeZ1.toString() << " decomposed: " << xXnYeZ1.toString(true)
    << endl << "Qubo: " << compiler.qubo() << endl << xXnYeZ1.solve() << endl;
    compiler.reset(); xNe.compile(compiler);
    out << xXnYeZ2.toString() << " decomposed: " << xXnYeZ2.toString(true)
        << endl << "Qubo: " << compiler.qubo() << endl
        << xXnYeZ2.solve() << endl;

    Qexpr<Qbool> qbExpr = x ^ y;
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

    qbExpr = (_T & (x or y) ^ (_F.alike(y | x)));
    compiler.reset(); qbExpr.compile(compiler);
    QuboCompiler noFnlCmplr(false); qbExpr.compile(noFnlCmplr);
    out << "Complex Expression" << endl << qbExpr << endl
        << " Dann5 virtual code: " << qbExpr.toString(true) << endl
        << " It's generic Qubo is '" << noFnlCmplr.qubo() << "'" << endl
        << " & finalized Qubo is '" << compiler.qubo() << "'" << endl
        << " resulting in :" << endl << qbExpr.solve() << endl;
}

template<> void dann5test::AssignmentUTest<Qbool>::operator()(ostream& out)
{
    Qbool r("r"), x("x");
    Qassign<Qbool> qboolAssign = r = x;
    QuboCompiler compiler; qboolAssign.compile(compiler);
    out << "Assignment 'r = x' creats logic => " << qboolAssign << endl
        << " It's finalized (execution ready) Qubo is '"
        << compiler.qubo() << "'" << endl;
    out << "resulting in solutions:"<< endl;
    qboolAssign.solve();
    out << qboolAssign.solutions() << endl;

    qboolAssign = r &= x;
    compiler.reset(); qboolAssign.compile(compiler);
    out << endl << "Assignment 'r &= x' creats logic => " << qboolAssign << endl
        << " It's Qubo is '" << compiler.qubo() << "'" << endl;
    out << "resulting in solutions:"<< endl;
    qboolAssign.solve();
    out << qboolAssign.solutions() << endl;

    qboolAssign = r |= x;
    compiler.reset(); qboolAssign.compile(compiler);
    out << endl << "Assignment 'r |= x' creats logic => " << qboolAssign << endl
        << " It's Qubo is '" << compiler.qubo() << "'"
    << endl;
    out << "resulting in solutions:"<< endl << qboolAssign.solve() << endl;

    qboolAssign = r ^= x;
    compiler.reset(); qboolAssign.compile(compiler);
    out << endl << "Assignment 'r ^= x' creats logic => " << qboolAssign << endl
        << " It's Qubo is '" << compiler.qubo() << "'" << endl;
    out << "resulting in solutions:"<< endl << qboolAssign.solve() << endl;
    
    Qbool b0("b0"), b1("b1", 'F'), b2("b2", 33), b3("b3"), b4("b4"),
          br("br", Qbool::cTrue);
    qboolAssign = br = ((b3 != b4) & (b2 == b0)) | b1;
    compiler.reset(); qboolAssign.compile(compiler);
    QuboCompiler noFnlCmplr(false); qboolAssign.compile(noFnlCmplr);
    out << endl << "An assignment: " << qboolAssign << endl << " has logic => "
        << qboolAssign.toString(true) << endl;
    out << endl << "*** Generic Qubo ***" << endl << noFnlCmplr.qubo()
        << endl << "*** Finalized Qubo ***" << endl << compiler.qubo() << endl;
    QuboAnalyzer analyze(compiler.qubo());
    out << endl << "# of nodes: " << analyze.nodesNo() << "\t# of branches: "
        << analyze.branchesNo() << endl;
    out << endl << "Solutions: " << endl << qboolAssign.solve();
}

template<> void dann5test::FriendsEnemiesUTest<Qbool>::operator()(ostream& out)
{
    Qbool x("xaviar"), y("yolanda"), z("zeke"), w("wanda"),
          _T("_T", Qbool::cTrue);
    Qassign<Qbool> abFnEs = _T = x.alike(y) & (y.unlike(z) & z.alike(w));
    out << endl << "*** Dwave's friends & enemies problem equation:" << endl
        << abFnEs.toString() << endl;
    Qbinder fNe;
    fNe = x, y, z, w;
    fNe.add(abFnEs.compute());
    out << endl << "*** Dwave's friends & enemies problem solutions:" << endl
        << fNe << endl;
}

template<> void dann5test::VertexUTest<Qbool>::operator()(ostream& out)
{
    const size_t noVertices = 6;
    Qbool _T("_T", Qbool::cTrue), _F("_F", Qbool::cFalse), vertices[noVertices];
    Qbinder verticesBinder;
    for(int at = 0; at < noVertices; at++)
    {
        vertices[at].id(string(1, char('a' + at)));
        verticesBinder << vertices[at];
    }

    // sqare
    out << "==========================================================" << endl;
    out << "a --- d" << endl
        << "|     |" << endl
        << "|     |" << endl
        << "|     |" << endl
        << "b --- c" << endl;
    // REVIEW_START: the square with all 4 edges, then with 3 edges
    {
        Qexpr<Qbool> fullSV = (vertices[0] ^ vertices[1]) & (vertices[1] ^ vertices[2])
                          & (vertices[2] ^ vertices[3]) & (vertices[3] ^ vertices[0]);
        Qassign<Qbool> afullSV = _T = fullSV;
        QuboCompiler fullCompiler; afullSV.compile(fullCompiler);
        QuboAnalyzer fullAnalyzer(fullCompiler.qubo());
        out << endl << "---- Square a-b-c-d with all 4 edges, equation:" << endl
            << afullSV.toString() << endl << "     " << fullAnalyzer.nodesNo()
            << " nodes and " << fullAnalyzer.branchesNo() << " branches" << endl;
        verticesBinder.reset(); verticesBinder.add(afullSV.compute());
        out << "---- Square a-b-c-d with all 4 edges, solutions:" << endl
            << verticesBinder << endl;
        out << "The same square with 3 edges: c-d is left out. In the path" << endl
            << "d-a-b-c the values alternate, so c != d anyway: both" << endl
            << "descriptions have the same solutions, and the shorter one has" << endl
            << "a smaller QUBO, which matters for a solver's limits." << endl;
    }
    // REVIEW_END
    Qexpr<Qbool> xbSV = ((vertices[0] ^ vertices[1])
        & (vertices[0] ^ vertices[3])
        & (vertices[2] ^ vertices[1]));
    Qassign<Qbool> axbSV = _T = xbSV;
    QuboCompiler compiler; axbSV.compile(compiler);
    out << endl << "---- Square a-b-c-d equation:" << endl << axbSV.toString()
        << endl << "     QUBO: " << compiler.qubo() << endl;
    // REVIEW_START: node and branch counts, to compare with all 4 edges
    QuboAnalyzer squareAnalyzer(compiler.qubo());
    out << "     " << squareAnalyzer.nodesNo() << " nodes and "
        << squareAnalyzer.branchesNo() << " branches" << endl;
    // REVIEW_END
    verticesBinder.reset(); verticesBinder.add(axbSV.compute());
    out << "---- Square a-b-c-d solutions:" << endl << verticesBinder << endl;

    // triangle
    out << "==========================================================" << endl;
    out << "d" << endl
        << "|\\" << endl
        << "| e" << endl
        << "|/" << endl
        << "c" << endl;
    Qexpr<Qbool> xbTV = (((vertices[2] ^ vertices[3]) | (vertices[3] ^ vertices[4]))
                        & vertices[2].alike(vertices[3]).alike(vertices[4]));
    Qassign<Qbool> axbTV = _T = xbTV;
    compiler.reset(); axbTV.compile(compiler);
    out << endl << "---- Triangle c-d-e equation:" << endl << axbTV.toString()
        << endl << "     QUBO: " << compiler.qubo() << endl;
    verticesBinder.reset(); verticesBinder.add(axbTV.compute());
    out << "---- Triangle c-d-e solutions:" << endl << verticesBinder << endl;
    
    // squer & triangle
    out << "==========================================================" << endl;
    out << "a --- d" << endl
        << "|     |\\" << endl
        << "|     | e" << endl
        << "|     |/" << endl
        << "b --- c" << endl;
    Qexpr<Qbool> triangleXpr = (((vertices[2] ^ vertices[3]) | (vertices[3] ^ vertices[4]))
                            & vertices[2].alike(vertices[3]).alike(vertices[4]));
    Qexpr<Qbool> sqareXpr = ((vertices[0] ^ vertices[1])
                            & ((vertices[0] ^ vertices[3])
                                | (vertices[2] ^ vertices[1])));
    Qassign<Qbool> problemAssignment = _T = sqareXpr & triangleXpr;
    out << endl << "---- Square(a-b-c-d) "
        << "+ triangle (c-d-e) vertex problem equation:"
        << endl << problemAssignment.toString() << endl;
    compiler.reset(); problemAssignment.compile(compiler);
    out << endl << "     QUBO: " << compiler.qubo() << endl;
    QuboAnalyzer anlyze(compiler.qubo());
    out << endl << "---- Square(a-b-c-d) "
        << "+ triangle (c-d-e) vertex problem with ";
    out << anlyze.nodesNo() << " nodes and " << anlyze.branchesNo() 
        << " branches " << " solutions:" << endl;
    verticesBinder.reset(); verticesBinder.add(problemAssignment.compute());
    out << verticesBinder << endl;

    // REVIEW: the pentagon has no exact solution; it moved to
    // VertexCompromiseUTest<Qbool>

    // REVIEW_START: pentagon with exact solutions
    // A pentagon can't have every two neighbours different (see the
    // compromise section), but "exactly one pair of neighbours is equal" is
    // the best a 5-cycle can do, and that statement has exact solutions.
    // ^ gives a value (true when two vertices differ); it adds no constraint.
    {
        Qbinder pentagonBinder;
        for(int at = 0; at < 5; at++) pentagonBinder << vertices[at];
        Qexpr<Qbool> ab = vertices[0] ^ vertices[1], bc = vertices[1] ^ vertices[2],
                   ce = vertices[2] ^ vertices[4], ed = vertices[4] ^ vertices[3],
                   da = vertices[3] ^ vertices[0];
        out << "==========================================================" << endl;
        out << "a --- d" << endl
            << "|      \\" << endl
            << "|       e" << endl
            << "|      /" << endl
            << "b --- c" << endl;
        out << "A pentagon can't have all neighbours different: going around it" << endl
            << "the values alternate, and after 5 steps a would need the" << endl
            << "opposite of its own value. At best exactly one pair of" << endl
            << "neighbours is equal, which this statement requires." << endl;
        Qassign<Qbool> onePair = _T =
              (bc & ce & ed & da) | (ab & ce & ed & da) | (ab & bc & ed & da)
            | (ab & bc & ce & da) | (ab & bc & ce & ed);
        compiler.reset(); onePair.compile(compiler);
        QuboAnalyzer anlyzeP1(compiler.qubo());
        out << endl << "---- Pentagon a-b-c-e-d, exactly one equal pair, equation:"
            << endl << onePair.toString() << endl
            << "---- " << anlyzeP1.nodesNo() << " nodes and "
            << anlyzeP1.branchesNo() << " branches, 10 solutions:" << endl;
        pentagonBinder.reset(); pentagonBinder.add(onePair.compute());
        out << pentagonBinder << Validity() << endl;

        out << endl << "The same, with the equal pair F-F: 5 of the 10 solutions." << endl
            << "(v ^ _T) is true when v is F. Writing (v == _F) instead" << endl
            << "would add the constraint v == _F, and its value would be v (F)." << endl;
        Qassign<Qbool> onePairF = _T =
              (bc & ce & ed & da & (vertices[0] ^ _T))
            | (ab & ce & ed & da & (vertices[1] ^ _T))
            | (ab & bc & ed & da & (vertices[2] ^ _T))
            | (ab & bc & ce & da & (vertices[4] ^ _T))
            | (ab & bc & ce & ed & (vertices[3] ^ _T));
        compiler.reset(); onePairF.compile(compiler);
        QuboAnalyzer anlyzeP2(compiler.qubo());
        out << endl << "---- Pentagon a-b-c-e-d, exactly one equal pair, F-F, equation:"
            << endl << onePairF.toString() << endl
            << "---- " << anlyzeP2.nodesNo() << " nodes and "
            << anlyzeP2.branchesNo() << " branches, 5 solutions:" << endl;
        pentagonBinder.reset(); pentagonBinder.add(onePairF.compute());
        out << pentagonBinder << Validity() << endl;
    }
    // REVIEW_END

    // hexagon
    out << "==========================================================" << endl;
    out << "  d -- e" << endl
        << " /      \\" << endl
        << "a        f" << endl
        << " \\      / " << endl
        << "  b -- c " << endl;

    // REVIEW_START: the hexagon with all 6 edges, then with 5 edges
    {
        Qexpr<Qbool> fullHexagon = (vertices[0] ^ vertices[1]) & (vertices[1] ^ vertices[2])
                                 & (vertices[2] ^ vertices[5]) & (vertices[5] ^ vertices[4])
                                 & (vertices[4] ^ vertices[3]) & (vertices[3] ^ vertices[0]);
        Qassign<Qbool> afullHV = _T = fullHexagon;
        QuboCompiler fullCompiler; afullHV.compile(fullCompiler);
        QuboAnalyzer fullAnalyzer(fullCompiler.qubo());
        out << endl << "---- Hexagon a-b-c-f-e-d with all 6 edges, equation:" << endl
            << afullHV.toString() << endl << "     " << fullAnalyzer.nodesNo()
            << " nodes and " << fullAnalyzer.branchesNo() << " branches" << endl;
        verticesBinder.reset(); verticesBinder.add(afullHV.compute());
        out << "---- Hexagon with all 6 edges, solutions:" << endl
            << verticesBinder << endl;
        out << "The same hexagon with 5 edges: a-d is left out. In the path" << endl
            << "a-b-c-f-e-d the values alternate, so a != d anyway: both" << endl
            << "descriptions have the same solutions, and the shorter one has" << endl
            << "a smaller QUBO, which matters for a solver's limits." << endl;
    }
    // REVIEW_END
    Qexpr<Qbool> hexagonXpr = (vertices[0] ^ vertices[1]) & (vertices[1] ^ vertices[2]) 
                                & (vertices[2] ^ vertices[5]) & (vertices[5] ^ vertices[4]) 
                                & (vertices[4] ^ vertices[3]);
    Qassign<Qbool> axbHV = _T = hexagonXpr;
    compiler.reset(); axbHV.compile(compiler);
    out << endl << "---- Hexagon a-b-c-d-e-f equation:" << endl << axbHV.toString()
        << endl << "     QUBO: " << compiler.qubo() << endl;
    QuboAnalyzer anlyzeH(compiler.qubo());
    out << endl << "---- Hexagon a-b-c-d-e-f equation vertex problem with ";
    // REVIEW: the hexagon's own node and branch counts (it printed the square's)
    //out << anlyze.nodesNo() << " nodes and " << anlyze.branchesNo()
    out << anlyzeH.nodesNo() << " nodes and " << anlyzeH.branchesNo()
        << " branches " << " solutions:" << endl;
    verticesBinder.reset(); verticesBinder.add(axbHV.compute());
    out << endl << verticesBinder << endl;
}

// REVIEW_START: exact and compromise test sections
template<> void dann5test::VertexCompromiseUTest<Qbool>::operator()(ostream& out)
{
    const size_t noVertices = 6;
    Qbool _T("_T", Qbool::cTrue), _F("_F", Qbool::cFalse), vertices[noVertices];
    Qbinder verticesBinder;
    for(int at = 0; at < noVertices; at++)
    {
        vertices[at].id(string(1, char('a' + at)));
        verticesBinder << vertices[at];
    }
    QuboCompiler compiler;

    // pentagon
    // The samples are returned either way: dann5 relations such as
    // 'a != b' used inside a Qbool expression are compiled as soft
    // constraints, so problems like the pentagon in UTestQbool are solved
    // as optimizations, where the best answer doesn't satisfy every rule.
    // The caller decides with valid(): false means the returned samples are
    // the best compromise, not exact solutions (e.g. 13 % 0, or the modulo
    // results before the factor width fix).
    out << "==========================================================" << endl;
    // REVIEW_START: the picture shows the formula's edges (e-a, a-b, b-c,
    // c-d, d-e); it showed a different pentagon
    //out << "a --- d" << endl
    //    << "|      \\" << endl
    //    << "|       e" << endl
    //    << "|      /" << endl
    //    << "b --- c" << endl;
    out << "    a" << endl
        << "  /   \\" << endl
        << " e     b" << endl
        << " |     |" << endl
        << " d --- c" << endl;
    out << "Every relation != inside the expression is a constraint, so all 5" << endl
        << "pairs of neighbours must differ. A 5-cycle can't do that: going" << endl
        << "around it the values alternate, and after 5 steps a would need" << endl
        << "the opposite of its own value. No exact solution exists; the" << endl
        << "solver returns its best compromise (one pair is equal) and" << endl
        << "valid() is false. See the exact pentagon in Vertex problem." << endl;
    // REVIEW_END
    // initialize expression
    Qexpr<Qbool> pentagonXprNe = vertices[4] != vertices[0], pentagonXprSum = vertices[4] ^ vertices[0];
    for (size_t count = 0; count < 4; count++)
    {
        pentagonXprNe = pentagonXprNe | (vertices[count] != vertices[count + 1]);
        if(count != 0)
            pentagonXprSum = pentagonXprSum ^ vertices[count];
    }
            
    Qassign<Qbool> pentagonAssign = _T = pentagonXprNe.nand(pentagonXprSum);
    pentagonAssign.compile(compiler);
    out << endl << "---- Pentagon a-b-c-d-e equation:" << endl << pentagonAssign.toString()
        << endl << "     QUBO: " << compiler.qubo() << endl;
    QuboAnalyzer anlyzeP(compiler.qubo());
    out << endl << "---- Pentagon a-b-c-d-e equation vertex problem with ";
    // REVIEW: the pentagon's own node and branch counts (it printed the square's)
    out << anlyzeP.nodesNo() << " nodes and " << anlyzeP.branchesNo() 
        << " branches " << " solutions:" << endl;
    verticesBinder.reset(); verticesBinder.add(pentagonAssign.compute());
    out << verticesBinder << endl << Validity() << endl;


}
// REVIEW_END

UTestQbool::UTestQbool()
{
    add(make_shared<InitUTest<Qbool>>());
    add(make_shared<LogicalUTest<Qbool>>());
    add(make_shared<ComparisonUTest<Qbool>>());
    add(make_shared<AssignmentUTest<Qbool>>());
    add(make_shared<FriendsEnemiesUTest<Qbool>>());
    add(make_shared<VertexUTest<Qbool>>());
    add(make_shared<VertexCompromiseUTest<Qbool>>()); // REVIEW: compromise
}
// REVIEW_END
