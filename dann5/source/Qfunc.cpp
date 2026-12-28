//
//  Qfunc.cpp
//  d5o_ta_Xc
//
//  Created by Nebojsa Vojinovic on 2023-12-01.
//

#include <Qfunc.h>

using namespace dann5;

/*** Qatomicity ***/

string Qatomicity::toString(bool decomposed, size_t forBit) const
{
    if(!decomposed) return QcellOp::toString(decomposed);
    string opStr = "{ ";
    for(auto pOp : mOps)
        opStr += pOp->toString(decomposed, forBit) + "; ";
    opStr += "}";
    return(opStr);
}

void Qatomicity::compile(Qcompiler& compiler) const
{
    for(auto pOp : mOps)
        pOp->compile(compiler);
}

Qvalue Qatomicity::calculate(const Qvalues& values) const
{
    Qvalue value = cSuperposition;
    Qcell::Sp pOut = dynamic_pointer_cast<Qcell>(Qop::output());
    string outId = pOut->id();
    for(auto pOp : mOps)
    {
        Qcell::Sp pOpOut = dynamic_pointer_cast<Qcell>(pOp->Qop::output());
        if(pOpOut->id() == outId)
            value = pOp->value();
    }
    return value;
}

/*** Qfunction ***/

Qfunction::Qfunction(const string& name, const Qblock& block,
                                                size_t noArguments)
: QnaryOp(name, noArguments), mPrintParentheses(noArguments != 1)
{
    Compiler compiler(this);
    block.compile(compiler);
}

Qfunction::Qfunction(const string& name, const Qstatements& statements,
                                                size_t noArguments)
: QnaryOp(name, noArguments), mPrintParentheses(noArguments != 1)
{
    for(auto pStatement : statements)
        (*this) << (*pStatement);
}

Qfunction::Qfunction(const Qfunction& right)
: QnaryOp(right), mVariables(right.mVariables),
    mPrintParentheses(right.mPrintParentheses),
    mResultId(right.mResultId) // REVIEW: add() renames the result variable
{
}

string Qfunction::declaration() const
{
    Qdef::Sp pOut = Qop::output();
    string dclrtn = pOut->toString() + " " + id();
    if(mPrintParentheses)
        dclrtn += "(";
    else
        dclrtn += " ";
    
    Qdefs ins(Qop::inputs());
    size_t size = ins.size();
    if(size > 1) dclrtn += " ";
    for(size_t at = 0; at < size; at++)
    {
        dclrtn += ins[at]->toString();
        if(at != size - 1) dclrtn += ", ";
    }
    if(mPrintParentheses)
        dclrtn += ")";
    return dclrtn;
}

void Qfunction::add(const Qevaluations& evaluations) {
    // REVIEW_START: add() renames the result variable
    // The result variable is renamed to the function output's id after the
    // solutions are added, so it prints as the assignee (e.g. r). A second
    // add(), after reset(), looked for the renamed id (r0, r1, ...), which no
    // sample has, and printed U: add the solutions under its own id again.
    if (mVariables.size() > 0 && mVariables[0] != nullptr)
    {
        if (mResultId.empty())
            mResultId = mVariables[0]->id();
        else
            mVariables[0]->id(mResultId);
    }
    // REVIEW_END
    mVariables.add(evaluations);
    // set the result output variable to same id as output id
    // finishing the re-id of output variable started in
    // void output(const Qdef::Sp& pOut, size_t forBit)
    // null checks
    // Same assumption as in output(): the binder may be empty or the function
    // may have no output yet, so check both before re-id.
    // mVariables[0]->id(Qop::output()->id());
    Qdef::Sp pFuncOut = Qop::output();
    if (mVariables.size() > 0 && mVariables[0] != nullptr && pFuncOut != nullptr)
        mVariables[0]->id(pFuncOut->id());
    QnaryOp::add(evaluations);
}

void Qfunction::reset() {
    mVariables.reset();
    QnaryOp::reset();
}

Qfunction& Qfunction::operator<<(const Qstatement& right)
{
    Compiler compiler(this);
    right.compile(compiler);
    return(*this);
}

Qfunction Qfunction::operator<<(const Qstatement& right) const
{
    Qfunction aCopy(*this);
    aCopy << right;
    return aCopy;
}

Qfunction::CommaOp Qfunction::operator=(const Qstatement& statement)
{
    (*this) << statement;
    return(CommaOp(this));
}

// This override applies to every Qfunction subclass, including the
// comparison functions (QnaryNeq, QnaryLt, QnaryLe, QnaryGt, QnaryGe),
// and QwholeMod. The code checkes that:
//   1. pOut is a Qnary (to avoid Qbit/Qbool output, or nullptr,
//      to crash on resize),
//   2. the binder has a result variable at mVariables[0], and
//   3. the function already has an output, Qop::output().
// When any of these is missing, fall back to the base QnaryOp::output()
void Qfunction::output(const Qdef::Sp& pOut, size_t forBit)
{
    // a nary output, a result variable and an existing function output are
    // all required to re-size and re-id the function result
    Qnary::Sp pNaryOut = dynamic_pointer_cast<Qnary>(pOut);
    Qdef::Sp pFuncOut = (forBit == cAllBits) ? Qop::output() : nullptr;
    bool canReId = forBit == cAllBits && pNaryOut != nullptr
                && mVariables.size() > 0 && mVariables[0] != nullptr
                && pFuncOut != nullptr;
    if (canReId)
    {
        // set the size of output to be same as result output
        pNaryOut->resize(mVariables[0]->noqbs());
        // update the function output id to same value as id of the output
        pFuncOut->id(pOut->id());
    }
    else
    {
        // per-bit output, non-nary output, or a function without a result
        // variable: use default nary operation output logic
        QnaryOp::output(pOut, forBit);
    }
}

void Qfunction::refresh()
{
    refreshOnOutput();
    refreshOnInputs();
}

size_t Qfunction::resizeArguments()
{
    Qnary& out = *static_pointer_cast<Qnary>(Qop::output());
    Qnaries ins(Qop::inputs());
    size_t oNoqbs = out.noqbs();
    size_t iNoqbs = 0, at = 0, biggest = 0;
    for(auto pIn : ins)
    {
        size_t aNoqbs = pIn->noqbs();
        at++;
        if(iNoqbs < aNoqbs)
        {
            iNoqbs = aNoqbs;
            biggest = at;
        }
        if(oNoqbs > iNoqbs)
            pIn->resize(oNoqbs); //resize all in arguments is out is the biggest
        else if(iNoqbs != aNoqbs)
            pIn->resize(iNoqbs); //resize all following arguments of the biggest
    }
    if(oNoqbs < iNoqbs)
    { // resize out and preceding in arguments
        out.resize(iNoqbs);
        for(size_t at = 0; at < biggest; at++)
            ins[at]->resize(iNoqbs);
        return iNoqbs;
    }
    return oNoqbs;
}

void Qfunction::refreshOnInputs()
{
    Qdefs ins(Qop::inputs());
    for(auto pIn: ins)
        mVariables << *pIn;
}

void Qfunction::refreshOnOutput()
{
    Qdef::Sp pOut = Qop::output();
    mVariables << *pOut;
}

ostream& dann5::operator << (std::ostream& out, const Qfunction& r)
{
    out << r.toString();
    return out;
}

/*** Qfunction::AtomicityCompiler ***/

void Qfunction::Compiler::compile(const Qop& op)
{
    size_t opNoQbs = op.noqbs();
    Qdefs ins = mpFunction->Qop::inputs();
    Qdef::Sp pOut = mpFunction->Qop::output();
    for(size_t at = 0; at < opNoQbs; at++)
    {
        QcellOp::Sp pOp = nullptr;
        const QnaryOp* pNaryOp = dynamic_cast<const QnaryOp*>(&op);
        if(pNaryOp != nullptr)
            pOp = static_pointer_cast<QcellOp>((*pNaryOp)[at]->clone());
        else
        {
            const QcellOp& cellOp = static_cast<const QcellOp&>(op);
            pOp = static_pointer_cast<QcellOp>(cellOp.clone());
            if(at != 0)
                throw logic_error("Error @Qfunction::Compiler: QcellOp has "
                                  + to_string(opNoQbs) + " qbits.");
        }
        add(pOp, at);
    }
}

void Qfunction::Compiler::add(QcellOp::Sp pOp, size_t at)
{
    size_t noQbs = mpFunction->noqbs();
    Qdefs ins = mpFunction->Qop::inputs();
    Qdef::Sp pOut = mpFunction->Qop::output();
    Qatomicity::Sp pAtomicity = nullptr;
    Qcells& logic = mpFunction->cells();
    if(noQbs > at)
        pAtomicity = static_pointer_cast<Qatomicity>(logic[at]);
    else
    {
        string name = mpFunction->id() + to_string(at);
        pAtomicity = Qatomicity::Sp(new Qatomicity(name, mpFunction->noInputs()));
        logic.push_back(pAtomicity);
        Qdefs atomicIns;
        for(auto pIn : ins)
        {
            Qnary::Sp pNaryIn = dynamic_pointer_cast<Qnary>(pIn);
            if(pNaryIn == nullptr && at == 0)
                atomicIns.push_back(pIn);
            else
            {
                size_t inNoQbs = pNaryIn->noqbs();
                // REVIEW_START: operands are extended, not given new unknowns
                // A statement of the function needs one more Q bit than this
                // argument has. resize() added a Q bit in superposition, i.e.
                // a new unknown, so an argument silently became a wider
                // variable (x\3q printed as x\5q in comparisons). extend()
                // adds 0 (Q whole) or the sign Q bit (Q integer) instead.
                if(at == inNoQbs)
                    pNaryIn->extend(inNoQbs + 1);
                    //pNaryIn->resize(inNoQbs + 1);
                // REVIEW_END
                atomicIns.push_back(as_const(*pNaryIn)[at]);
            }
        }
        pAtomicity->noInputs(atomicIns.size());
        Qnary::Sp pNaryOut = dynamic_pointer_cast<Qnary>(pOut);
        Qdef::Sp pAtomicOut = nullptr;
        if(pNaryOut == nullptr) // && at == 0)
            pAtomicOut = pOut;
        else
        {
            size_t outNoQbs = pNaryOut->noqbs();
            // REVIEW_START: operands are extended, not given new unknowns
            if(at == outNoQbs)
                pNaryOut->extend(outNoQbs + 1);
                //pNaryOut->resize(outNoQbs + 1);
            // REVIEW_END
            pAtomicOut = as_const(*pNaryOut)[at];
        }
        pAtomicity->operands(pAtomicOut, atomicIns);
    }
    pAtomicity->add(pOp);
}

