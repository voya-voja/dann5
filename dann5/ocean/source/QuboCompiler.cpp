//
//  QuboCompiler.cpp
//  d5o_Xc
//
//  Created by Nebojsa Vojinovic on 2023-11-12.
//

#include <QuboCompiler.h>

#include <Qdef.h>
#include <Qop.h>
#include <Qcell.h>
#include <Qnary.h>
#include <QnaryOp.h>
#include <QuboAnalyzer.h>

using namespace dann5;
using namespace dann5::ocean;

/**** Qubo Compiler ****/
void QuboCompiler::compile(const Qop& op)
{
    parse(op);
}

void QuboCompiler::parse(const Qop& op)
{
    const QcellOp* pCellOp = dynamic_cast<const QcellOp*>(&op);
    if(pCellOp != nullptr)
        parse(pCellOp);
    else
    {
        const QnaryOp* pNaryOp = dynamic_cast<const QnaryOp*>(&op);
        if(pNaryOp != nullptr)
            compile(pNaryOp);
        else
            throw logic_error(string("ERROR @QuboCompiler: '")
                  + typeid(op).name() + "' unknown operation to be compiled!");
    }
}

void QuboCompiler::parse(const QcellOp* pCellOp)
{
    const QnullCellOp* pNullOp = dynamic_cast<
                                            const QnullCellOp*>(pCellOp);
    if(pNullOp != nullptr) return;
    const Qaddition::Carry* pCarry = dynamic_cast<
                                        const Qaddition::Carry*>(pCellOp);
    if(pCarry != nullptr) return;
    
    qubo(pCellOp);
}

void QuboCompiler::qubo(const QcellOp* pCellOp)
{
    const Qdefs& ins = pCellOp->Qop::inputs();
    size_t iSize = ins.size();
    QuboTable::IoPorts ports;
    // process input ports
    for (size_t at = 0; at < iSize; at++)
    {
        // use names of argument and this operands as
        // unique string describing inputs
        Qdef::Sp pIn = ins[at];
        Qcell::Sp pOprnd = dynamic_pointer_cast<Qcell>(pIn);
        if (pOprnd == nullptr)
            throw logic_error("ERROR @QuboCompiler: Input '" + pIn->id()
                                                        + "' is not a Qcell.");
        QcellOp::Sp pOp = dynamic_pointer_cast<QcellOp>(pOprnd);
        if (pOp != nullptr)
            ports.push_back(compile(pOp));
        else
            ports.push_back(QuboTable::IoPort(pOprnd->id(), pOprnd->value()));
    }
    // process output ports
    const Qdefs& outs = pCellOp->outputs();
    size_t oSize = outs.size();
    for (size_t at = 0; at < oSize; at++)
    {
        Qdef::Sp pOut = outs[at];
        Qcell::Sp pOprnd = dynamic_pointer_cast<Qcell>(pOut);
        if (pOprnd == nullptr)
            throw logic_error("ERROR @QuboCompiler: Output '" + pOut->id()
                                                        + "' is not a Qcell.");
        QcellOp::Sp pOp = dynamic_pointer_cast<QcellOp>(pOprnd);
        if (pOp != nullptr)
                ports.push_back(compile(pOp));
        else
            ports.push_back(QuboTable::IoPort(pOprnd->id(), pOprnd->value()));
    }
    if ((iSize + oSize) > ports.size())
        return;
    // REVIEW_START: known nodes
    if (mFinalized)
    {
        for (QuboTable::IoPort& port : ports)
        {
            auto known = mKnown.find(port.name);
            if (port.value == cSuperposition)
            {
                if (known != mKnown.end())
                    port.value = known->second;
            }
            else if (known == mKnown.end())
            {
                mKnown[port.name] = port.value;
                substitute(port.name, port.value);
            }
            else if (known->second != port.value)
            {   // the same node is 0 in one statement and 1 in another: no
                // assignment satisfies both, so no solution can be valid
                mGroundEnergy -= 1e9;
            }
        }
    }
    // REVIEW_END
    // create QuboTable rule object for this operand
    QuboTable::Sp pQubo = QTfactory::Instance().create(pCellOp->identifier());
    // REVIEW_START: paging, step 4
    // A QUBO table is the smallest part of a statement that still has a
    // meaning: its branches are a coupling of its own nodes, and a branch
    // split between two pages has none. Collected on request, so that
    // QubosCompiler can page a statement by table and not only by cell.
    Qubo table = pQubo->qubo(ports, mFinalized);
    if (mCollectTables) mTables.push_back(table);
    mQubo += table;
    //mQubo += pQubo->qubo(ports, mFinalized);
    // REVIEW_END
    // "no valid solution" signal
    // keep track of the energy a valid solution must reach for this table,
    // and of the constant energy the finalization removed from it
    mGroundEnergy += pQubo->groundEnergy(ports);
    if (mFinalized)
        mConstantEnergy += pQubo->constantEnergy(ports);
}

// REVIEW_START: values of substituted nodes (bug 10)
void QuboCompiler::addKnown(Qevaluations& evaluations) const
{
    for (Qevaluation& evaluation : evaluations)
    {
        Qsample& sample = evaluation.sample();
        for (const auto& known : mKnown)
            if (sample.find(known.first) == sample.end())
                sample[known.first] = known.second;
    }
}
// REVIEW_END

QuboTable::IoPort QuboCompiler::compile(const QcellOp::Sp& pCellOp)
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
        throw logic_error("ERROR @QuboCompiler: output argument is null poiner!");
    QuboTable::IoPort port(pOut->id(), pOut->value());
    return port;
}


void QuboCompiler::compile(const QnaryOp* pOp)
{
    Qubo qubo;
    const Qcells& logic = pOp->cells();
    size_t size = pOp->noqbs();
    for (size_t atCell = 0; atCell < size; atCell++)
    {
        QcellOp::Sp pCellOp = dynamic_pointer_cast<QcellOp>(logic[atCell]);
        if (pCellOp != nullptr)
            pCellOp->compile(*this);
        else
            throw logic_error("Error@QnaryOp: The cell is not an operation");
    }
}

/**** Qubos Compiler ****/
// REVIEW_START: paging, step 1
// The compiled operation is split into pages, i.e. sub-QUBOs, of no more
// than maxNoNodes() nodes. An atom, i.e. a Q cell operation with the QUBO
// tables of its nested operations, is never split: a QUBO branch always
// stays within one page, as a branch split between two pages has no meaning.
void QubosCompiler::compile(const Qop& op)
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
        throw logic_error(string("ERROR @QubosCompiler: '")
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

void QubosCompiler::add(const QcellOp& cellOp)
{
    QuboCompiler compiler;
    // REVIEW_START: paging, step 4
    if (mGranularity == cTable)
    {   // the atoms are the QUBO tables of the cell operation and of its
        // nested operations, in the order they are compiled in, which is the
        // nested operations before the operation that uses their outputs
        compiler.collectTables(true);
        cellOp.compile(compiler);
        for (const Qubo& table : compiler.tables())
            addAtom(table);
        return;
    }
    // REVIEW_END
    cellOp.compile(compiler);
    addAtom(compiler.qubo());
}

void QubosCompiler::addAtom(const Qubo& qubo)
{
    QuboAnalyzer atom(qubo);
    size_t atomNodes = atom.nodesNo();
    if (atomNodes == 0)
        return;     // a null operation or a carry has no QUBO of its own
    if (atomNodes > mLargestAtom)
        mLargestAtom = atomNodes;
    if (mPage.size() > 0)
    {   // the page's nodes and the atom's nodes can overlap, so the size of
        // the page with the atom in it decides whether the atom still fits
        Qubo merged = mPage;
        merged += qubo;
        QuboAnalyzer page(merged);
        if (page.nodesNo() > mMaxNoNodes)
            flush();
    }
    mPage += qubo;
    for (auto& element : qubo)
    {
        mPageNodes.insert(element.first.first);
        mPageNodes.insert(element.first.second);
    }
}

void QubosCompiler::flush()
{
    if (mPage.size() == 0)
        return;     // nothing has been added since the last page
    mQubos.push_back(mPage);
    mPagesNodes.push_back(mPageNodes);
    Qnames shared;
    for (auto& node : mPageNodes)
        if (mSeenNodes.find(node) != mSeenNodes.end())
            shared.insert(node);
    mInterfaces.push_back(shared);
    mSeenNodes.insert(mPageNodes.begin(), mPageNodes.end());
    mPage = Qubo();
    mPageNodes.clear();
}
// REVIEW_END

// REVIEW_START: known nodes
void QuboCompiler::substitute(const string& name, Qvalue value)
{
    // REVIEW_START: paging, step 4
    // the collected tables are substituted the same way, so that the pages of
    // a statement are the statement, with the same nodes and the same energy
    for (Qubo& table : mTables)
    {
        Qubo substituted;
        for (const auto& element : table)
        {
            const Qkey& key = element.first;
            bool first = key.first == name, second = key.second == name;
            if (!first && !second)
            {
                substituted[key] += element.second;
                continue;
            }
            if (value != 1) continue;
            if (first && second) continue;  // its constant is kept by mQubo
            const string& other = first ? key.second : key.first;
            substituted[Qkey(other, other)] += element.second;
        }
        table = substituted;
    }
    // REVIEW_END
    Qubo substituted;
    for (const auto& element : mQubo)
    {
        const Qkey& key = element.first;
        double energy = element.second;
        bool first = key.first == name, second = key.second == name;
        if (!first && !second)
        {
            substituted[key] += energy;
            continue;
        }
        if (value != 1) continue;           // a 0 node removes its elements
        if (first && second)
            mConstantEnergy += energy;      // a linear element of a 1 node
        else
        {   // a quadratic element with a 1 node becomes linear
            const string& other = first ? key.second : key.first;
            substituted[Qkey(other, other)] += energy;
        }
    }
    mQubo = substituted;
}
// REVIEW_END
