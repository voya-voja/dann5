//
//  CircuitCompiler.cpp
//  d5s
//
//  Created by Nebojsa Vojinovic on 2023-12-30.
//

#include <CircuitCompiler.h>

#include <Qdef.h>
#include <Qop.h>
#include <Qcell.h>
#include <Qnary.h>
#include <QnaryOp.h>
#include <QcellOps.h> // REVIEW: comparisons with check bits

using namespace dann5;
using namespace dann5::qiskit;

/**** Circuit Compiler ****/
void CircuitCompiler::compile(const Qop& op)
{
    const QcellOp* pCellOp = dynamic_cast<const QcellOp*>(&op);
    if (pCellOp != nullptr)
        parse(pCellOp);
    else
    {
        const QnaryOp* pNaryOp = dynamic_cast<const QnaryOp*>(&op);
        if (pNaryOp != nullptr)
            compile(pNaryOp);
        else
            throw logic_error(string("ERROR @CircuitCompiler: '")
                + typeid(op).name() + "' unknown operation to be compiled!");
    }
}

void CircuitCompiler::parse(const QcellOp* pCellOp)
{
//    qbitsCount()++;
    mStackedOpsCount++;
    mCircuit.declare(*pCellOp);
    parseInstructions(pCellOp);
    mStackedOpsCount--;
    // REVIEW_START: finalize the circuit when it is asked for
    // Counting the cells to find the end of a statement failed: for a single
    // Q cell operation the count was never set and wrapped around, so the
    // circuit got no h or measure instructions; for a comparison of Q whole
    // numbers it reached 0 before the last cells, which came after the
    // measurements. circuit() now adds the initialization and measurements.
    //if(mStackedOpsCount == 0) qbitsCount()--;
    //mStage = cInitialize;
    //if (mStackedOpsCount == 0 && qbitsCount() == 0 && mStage != cCompile)
    //{
    //    mCircuit.initialize();
    //    mCircuit.measure();
    //    mStage = cCompile;
    //}
    // REVIEW_END
}

void CircuitCompiler::parseInstructions(const QcellOp* pCellOp)
{
    const QnullCellOp* pNullOp = dynamic_cast<
                                            const QnullCellOp*>(pCellOp);
    if(pNullOp != nullptr) return;

    const Qaddition::Carry* pCarry = dynamic_cast<
                                        const Qaddition::Carry*>(pCellOp);
    if(pCarry != nullptr) return;
    
    const Qdefs& ins = pCellOp->Qop::inputs();
    size_t iSize = ins.size();
    Qubits arguments;
    // REVIEW_START: comparisons with check bits
    // A comparison (==, !=, <, <=, >, >=) is a relation between its output,
    // the left operand, and its input, the right one. A cell whose output
    // already has a value (known, or already in the circuit) is a relation,
    // too: it computes into a helper qubit and checks it against that value.
    const string& mark = pCellOp->identifier();
    // (~, invert, is a Qoperator too, but it computes its output)
    bool comparison = mark == Qeq::cMark() || mark == Qneq::cMark()
        || mark == Qlt::cMark() || mark == Qle::cMark()
        || mark == Qgt::cMark() || mark == Qge::cMark();
    Qcell::Sp pLeft = nullptr;              // a comparison's left operand
    vector<pair<Qubit, Qubit>> toCheck;     // defined output, its helper
    // REVIEW_END
    // process input ports
    for (size_t at = 0; at < iSize; at++)
    {
        // use names of argument and this operands as
        // unique string describing inputs
        Qdef::Sp pIn = ins[at];
        Qcell::Sp pOprnd = dynamic_pointer_cast<Qcell>(pIn);
        if (pOprnd == nullptr)
            throw logic_error("ERROR @CircuitCompiler: Input '" + pIn->id()
                                                        + "' is not a Qcell.");
        QcellOp::Sp pOp = dynamic_pointer_cast<QcellOp>(pOprnd);
        if (pOp != nullptr)
            pOprnd = compile(pOp);
        arguments.push_back(mCircuit.input(pOprnd));
    }
    // process output ports
    const Qdefs& outs = pCellOp->outputs();
    size_t oSize = outs.size();
    for (size_t at = 0; at < oSize; at++)
    {
        Qdef::Sp pOut = outs[at];
        Qcell::Sp pOprnd = dynamic_pointer_cast<Qcell>(pOut);
        if (pOprnd == nullptr)
            throw logic_error("ERROR @CircuitCompiler: Output '" + pOut->id()
                                                        + "' is not a Qcell.");
        QcellOp::Sp pOp = dynamic_pointer_cast<QcellOp>(pOprnd);
        if (pOp != nullptr)
            pOprnd = compile(pOp);
        // REVIEW_START: comparisons with check bits
        //arguments.push_back(mCircuit.output(pOprnd));
        if (comparison)
            pLeft = pOprnd;
        else if (mCircuit.defined(pOprnd))
        {   // compute into a helper and check it against the defined value
            Qubit target = mCircuit.existing(pOprnd);
            Qubit helper = mCircuit.helper(pOprnd->id());
            arguments.push_back(helper);
            toCheck.push_back(make_pair(target, helper));
        }
        else
            arguments.push_back(mCircuit.output(pOprnd));
        // REVIEW_END
    }
    // REVIEW_START: comparisons with check bits
    if (comparison && pLeft != nullptr)
    {
        bool copy = !mCircuit.defined(pLeft)
            && (mark == Qeq::cMark() || mark == Qneq::cMark());
        if (copy)   // an undefined left operand of == or != is computed:
            arguments.push_back(mCircuit.output(pLeft));    // left = (!)right
        else
        {   // a check bit for left mark right
            Qubit left = mCircuit.defined(pLeft) ? Qubit(mCircuit.existing(pLeft))
                                                 : Qubit(mCircuit.free(pLeft));
            Qubit check = mCircuit.helper("check");
            mCircuit.Circuit::instructions() +=
                OperatorCircuit::Check(mark, left, arguments[0], check);
            mCircuit.check(check);
            return;
        }
    }
    // REVIEW_END
    if ((iSize + oSize) > arguments.size())
        return;
    // create Circuit rule object for this operand
    Circuit::Sp pCircuit = CircuitFactory::Instance().create(pCellOp->identifier());
    mCircuit.Circuit::instructions() += pCircuit->instructions(arguments);
    mCircuit.Circuit::operands() += pCircuit->operands();
    // REVIEW_START: comparisons with check bits
    for (auto& checked : toCheck)
    {
        Qubit check = mCircuit.helper("check");
        mCircuit.Circuit::instructions() += OperatorCircuit::Check(
            Qeq::cMark(), checked.first, checked.second, check);
        mCircuit.check(check);
    }
    // REVIEW_END
}

Qcell::Sp CircuitCompiler::compile(const QcellOp::Sp& pCellOp)
{
    QcellOp::Sp pOp = pCellOp;
    // compile a sub-operation(s) that is (are) an input argument
    pOp->compile(*this);
    Qcell::Sp pOut = nullptr;
    do { // parse through all compiled operations until finding the
         // operation output that is not another operation
        pOut = dynamic_pointer_cast<Qcell>(pOp->Qop::output());
        pOp = dynamic_pointer_cast<QcellOp>(pOut);
    } while(pOp != nullptr);
    if(pOut == nullptr)
        throw logic_error("ERROR @CircuitCompiler: output argument is null poiner!");
    return pOut;
}


void CircuitCompiler::compile(const QnaryOp* pOp)
{
    const Qcells& logic = pOp->cells();
    size_t size = pOp->noqbs();
    // REVIEW: finalize the circuit when it is asked for (no cell count)
    //if(qbitsCount() == 0)
    //    qbitsCount(size - 1);
    for (size_t atCell = 0; atCell < size; atCell++)
    {
//        mStackedOpsCount = size - atCell - 1;
        QcellOp::Sp pCellOp = dynamic_pointer_cast<QcellOp>(logic[atCell]);
        if (pCellOp != nullptr)
            pCellOp->compile(*this);
        else
            throw logic_error("Error@QnaryOp: The cell is not an operation");
    }
}

/**** Circuits Compiler ****/
// REVIEW_START: circuit paging
// The compiled operation is split into pages, i.e. sub-circuits, of no more
// than maxNoNodes() nodes. An atom, i.e. a Q cell operation with the
// circuits of its nested operations, is never split.
//
// A page is compiled by one CircuitCompiler, which is given the page's cells
// one after another: a circuit is an ordered list of instructions on its own
// qubit registers, so the circuits of two cells cannot be added together the
// way the QUBOs of two cells can. The page is finalized, i.e. gets its
// initialization and its measurements, when it is added to the list.
//
// The earlier version compiled every cell into a circuit of its own, kept
// only the last of them, and pushed that one circuit whenever the running
// node count passed the maximum: the pages were single cells, most of the
// statement was lost, and a statement that is a single Q cell operation
// threw a bad_cast.
//void CircuitsCompiler::compile(const Qop& op)
//{
//    const QnaryOp& naryOp = dynamic_cast<const QnaryOp&>(op);
//    size_t size = op.noqbs();
//    size_t nodeCnt = 0;
//    Circuit::Sp pCircuit;
//    for (size_t at = 0; at < size; at++)
//    {
//        CircuitCompiler compiler;
//        compiler.compile(*dynamic_pointer_cast<QcellOp>(naryOp[at]));
//        D5circuit& circuit = compiler.circuit();
//        size_t ndsNo = circuit.nodesNo();
//        nodeCnt += ndsNo;
//        pCircuit = Circuit::Sp(new D5circuit(circuit));
//        if (nodeCnt > mMaxNoNodes)
//        {
//            mCircuits.push_back(pCircuit);
//            nodeCnt = ndsNo;
//        }
//
//    }
//    mCircuits.push_back(pCircuit);
//}
void CircuitsCompiler::compile(const Qop& op)
{
    const QcellOp* pCellOp = dynamic_cast<const QcellOp*>(&op);
    if (pCellOp != nullptr)
    {   // a single Q cell operation is one atom, i.e. one page
        add(*pCellOp);
        flush();
        return;
    }
    const QnaryOp* pNaryOp = dynamic_cast<const QnaryOp*>(&op);
    if (pNaryOp == nullptr)
        throw logic_error(string("ERROR @CircuitsCompiler: '")
                + typeid(op).name() + "' unknown operation to be compiled!");
    const Qcells& logic = pNaryOp->cells();
    size_t size = pNaryOp->noqbs();
    if (size > logic.size()) size = logic.size();
    for (size_t at = 0; at < size; at++)
    {
        QcellOp::Sp pCellOp = dynamic_pointer_cast<QcellOp>(logic[at]);
        if (pCellOp == nullptr)
            continue;   // a cell without an operation has nothing to compile
        add(*pCellOp);
    }
    flush();
}

void CircuitsCompiler::add(const QcellOp& cellOp)
{
    CircuitCompiler atom;           // the cell on its own: the atom's size
    cellOp.compile(atom);
    // a null operation and a carry declare their registers but add no
    // instruction of their own: they are not an atom, and a page of them
    // alone would be a circuit with nothing to run
    if (atom.compiled().instructions().size() == 0)
        return;
    size_t atomSuperposed = atom.compiled().superposedNo();
    if (atomSuperposed > mLargestAtom)
        mLargestAtom = atomSuperposed;
    if (!mPageEmpty)
    {   // the page's free inputs and the atom's free inputs overlap, so the
        // qubits in superposition of the page with the atom in it decide
        // whether the atom still fits
        CircuitCompiler merged(mPage);
        cellOp.compile(merged);
        if (merged.compiled().superposedNo() <= mMaxSuperposed)
        {
            mPage = merged;
            return;
        }
        flush();
    }
    cellOp.compile(mPage);
    mPageEmpty = false;
}

void CircuitsCompiler::flush()
{
    if (mPageEmpty)
        return;     // nothing has been added since the last page
    Qnames pageNodes = mPage.compiled().variables();
    // circuit() finalizes the page: its inputs in superposition get an h,
    // its known 1s an x, and all its operands a measurement
    mCircuits.push_back(Circuit::Sp(new D5circuit(mPage.circuit())));
    mPagesNodes.push_back(pageNodes);
    Qnames shared;
    for (auto& node : pageNodes)
        if (mSeenNodes.find(node) != mSeenNodes.end())
            shared.insert(node);
    mInterfaces.push_back(shared);
    mSeenNodes.insert(pageNodes.begin(), pageNodes.end());
    mPage = CircuitCompiler();
    mPageEmpty = true;
}
// REVIEW_END
