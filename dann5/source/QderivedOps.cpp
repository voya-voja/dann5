#include <QderivedOps.h>
#include <Factory.h>
#include <Qbit.h>
#include <QcellOps.h>
#include <Qcompiler.h>

#include <Qadd.h>
#include <Qmultiply.h>

#include <Qwhole.h>
#include <Qint.h>

using namespace dann5;


/*** Quantum derived operation ***/

// REVIEW_START: minuend that is an operation
// A derived operation a - b = d is compiled as the equation a == d + b. When
// the first operand a is an operation (6 * s in p = 6 * s - 1), the equation
// used the operation itself as its output, so it compared nothing
// ('_*00 == ;'), the substitute's result was a copy of an operation
// ('?null-op!' in the QUBO), and 6 * s was never compiled: p = 6 * s - 1 had
// the solutions (0, 0) and (7, 0) instead of (5, 1) and (11, 2). Now the
// equation uses the operation's result variable, and the operation is
// compiled with the equation.
namespace
{
	// the value of the first operand: the result variable of an operation,
	// the operand itself otherwise
	Qdef::Sp firstOperandValue(const Qdef::Sp& pFirst)
	{
		QnaryOp::Sp pOp = dynamic_pointer_cast<QnaryOp>(pFirst);
		if (pOp != nullptr && pOp->Qop::output() != nullptr)
			return pOp->Qop::output();
		return pFirst;
	}
}

// REVIEW_START: width of a derived operation's result (bug 11)
size_t QderivedOp::resultWidth(const Qdef::Sp& pFirst, const Qdef::Sp& pSecond) const
{
    size_t first = firstOperandValue(pFirst)->noqbs();
    bool isSigned = dynamic_pointer_cast<Qint>(Qop::output()) != nullptr;
    if (dynamic_cast<const Qdivide*>(this) != nullptr
        || dynamic_cast<const QdivideQints*>(this) != nullptr)
        // |a / b| <= |a| for b != 0; a signed -2^(n-1) / -1 needs one more
        return isSigned ? first + 1 : first;
    if (!isSigned)
        return first;   // 0 <= a - b <= a
    // a - b of Q integers: -2^(n-1) - (2^(m-1) - 1) .. 2^(n-1) - 1 + 2^(m-1)
    // needs one Q bit more than the wider operand
    return max(first, pSecond->noqbs()) + 1;
}
// REVIEW_END

QnaryOp::Sp QderivedOp::firstOperandOp() const
{
	const Qdefs& ins = Qop::inputs();
	if (ins.empty()) return nullptr;
	return dynamic_pointer_cast<QnaryOp>(ins[0]);
}

string QderivedOp::toString(bool decomposed, size_t forBit) const
{
	if (!decomposed) return QnaryOp::toString(decomposed, forBit);
	QnaryOp::Sp pFirstOp = firstOperandOp();
	if (pFirstOp == nullptr) return mEq.toString(decomposed, forBit);
	return pFirstOp->toString(decomposed, forBit) + "; "
		+ mEq.toString(decomposed, forBit);
}

void QderivedOp::compile(Qcompiler& compiler) const
{
	QnaryOp::Sp pFirstOp = firstOperandOp();
	if (pFirstOp != nullptr) pFirstOp->compile(compiler);
	mEq.compile(compiler);
}
// REVIEW_END

// REVIEW_START: nested derived operations are compiled
// A derived operation (subtraction, division) is compiled through its equation
// (a - b = d as a == d + b). As the root of a statement it compiles the
// equation itself, but as an input of another operation it is only reached
// through its Q cells, which were null operations, so its equation was never
// compiled: z - (y - x) lost the logic of (y - x). The Q cell at bit 0 of a
// derived operation now compiles (a copy of) its equation.
namespace
{
	class QderivedCellOp : public QnullCellOp
	{
	public:
		typedef shared_ptr<QderivedCellOp> Sp;
		// REVIEW: the operations to compile: the first operand's operation,
		// if any (see QderivedOp::firstOperandOp), and the equation
		QderivedCellOp(const vector<QnaryOp::Sp>& ops)
			: QnullCellOp(), mOps(ops) {};
		QderivedCellOp(const QderivedCellOp& right)
			: QnullCellOp(right), mOps(right.mOps) {};
		~QderivedCellOp() {};
		virtual Qdef::Sp clone() const {
			return Qdef::Sp(new QderivedCellOp(*this));
		};
		virtual void compile(Qcompiler& compiler) const {
			for (const QnaryOp::Sp& pOp : mOps)
				if (pOp != nullptr) pOp->compile(compiler);
		};
	private:
		vector<QnaryOp::Sp> mOps;
	};
}

void QderivedOp::linkEquation()
{
	// REVIEW_START: nested Q integer subtraction
	// Q integers are included now: the width issue is fixed in noqbs(), and
	// the exact elimination solver handles the bigger QUBO.
	// Not yet for Q integers: a nested Q integer subtraction is still wrong
	// (a width issue between the two equations) and compiling its equation
	// makes the QUBO too big for the local exhaustive solver (36 nodes in the
	// unit test). Open issue, see the semantics note.
	//if (dynamic_cast<const QsubtractQints*>(this) != nullptr ||
	//	dynamic_cast<const QdivideQints*>(this) != nullptr)
	//	return;
	// REVIEW_END
	Qcells& logic = cells();
	if (logic.empty()) return;
	QcellOp::Sp pOld = dynamic_pointer_cast<QcellOp>(logic[0]);
	//QderivedCellOp::Sp pCell(new QderivedCellOp(QnaryOp::Sp(new QnaryEq(mEq))));
	QderivedCellOp::Sp pCell(new QderivedCellOp(
		{ firstOperandOp(), QnaryOp::Sp(new QnaryEq(mEq)) })); // REVIEW: minuend operation
	if (pOld != nullptr && pOld->Qop::output() != nullptr)
	{	// attaching the output computes a value from the (no) inputs; keep
		// the output's value as it was
		Qcell::Sp pOut = dynamic_pointer_cast<Qcell>(pOld->Qop::output());
		Qvalue value = (pOut != nullptr) ? pOut->value() : cSuperposition;
		pCell->output(pOld->Qop::output(), 0);
		if (pOut != nullptr) pOut->value(value);
	}
	logic[0] = pCell;
}
// REVIEW_END

QderivedOp::QderivedOp(const string& id, const QnaryOp& op)
	:QnaryOp(id, op.noInputs()), mEq()
{
    mpSubstituteOp = dynamic_pointer_cast<QnaryOp>(op.clone());
}

QderivedOp::QderivedOp(const QderivedOp& right)
	: QnaryOp(right), mEq(right.mEq), mpSubstituteOp(right.mpSubstituteOp)
{}

size_t QderivedOp::noqbs() const noexcept
{ 
    const Qdefs& ins = Qop::inputs();
    if (ins.size() == 0)
        return 0;
    // REVIEW_START: nested Q integer subtraction
    // As an input of another operation, a Q integer derived operation is sign
    // extended by repeating its top Q cell (see QaddQints::refreshOnInputs),
    // but its width was still read as the width of its second operand, so
    // the extra Q cells were left out: in z - (y - x) the top bit of the
    // outer sum lost the sign of (y - x). Its width is now its Q cells.
    if (dynamic_pointer_cast<Qint>(Qop::output()) != nullptr && Qnary::noqbs() != 0)
        return Qnary::noqbs();
    // REVIEW_END
    // REVIEW_START: width of a derived operation's result (bug 11)
    // the result's width, not the second operand's
    //return ins[1]->noqbs();
    Qdef::Sp pOut = Qop::output();
    if (pOut != nullptr && pOut->noqbs() != 0)
        return pOut->noqbs();
    return ins[1]->noqbs();
    // REVIEW_END
};


void QderivedOp::resize(size_t size, Qvalue value)
{
    Qcells& logic = cells();
    size_t oSize = logic.size();
    logic.resize(size);
    Qnary::Sp pNaryOut = dynamic_pointer_cast<Qnary>(output());
    if (pNaryOut != nullptr)
    {
        pNaryOut = dynamic_pointer_cast<Qnary>(pNaryOut->clone());
        size_t outSize = pNaryOut->noqbs();
        for (size_t at = oSize; at < size; at++)
        {
            QnullCellOp::Sp pNullOp(new QnullCellOp());
            logic[at] = pNullOp;
            if(at < outSize)
            {
                pNullOp->output(as_const(*pNaryOut)[at], at);
                (*pNaryOut)[at].value(cSuperposition);
            }
        }
    }
}

void QderivedOp::refreshOnInputs()
{
    Qdefs ins = Qop::inputs();
    Qdef::Sp pOut = Qop::output();
    size_t iSize = ins.size();
    if (iSize != 2) return;
    // ... is same as ins[0] = out + ins[1]
    if (pOut->noqbs() == 0)
    {
        // REVIEW_START: width of a derived operation's result (bug 11)
        // The result had the width of the second operand: a quotient with the
        // divisor's width can't hold a / 1 (a 1-qubit divisor even crashed
        // the compiler), and a difference with the subtrahend's width can't
        // hold a - 0. The result now has the width its values need.
        //size_t outNoqbs = ins[1]->noqbs();
        size_t outNoqbs = resultWidth(ins[0], ins[1]);
        // REVIEW_END
        Qnary::Sp pNaryOut = static_pointer_cast<Qnary>(pOut);
        pNaryOut->resize(outNoqbs);
    }
    //Qwhole subOut(mpSubstituteOp->createOutId());
    // REVIEW_START: minuend that is an operation
    //Qnary::Sp pSubOpOut = dynamic_pointer_cast<Qnary>(ins[0]->clone());
    Qdef::Sp pFirst = firstOperandValue(ins[0]);
    Qnary::Sp pSubOpOut = dynamic_pointer_cast<Qnary>(pFirst->clone());
    // REVIEW_END
    pSubOpOut->resize(0);
    pSubOpOut->id(mpSubstituteOp->createOutId());
    mpSubstituteOp->operands(pSubOpOut, {pOut, ins[1]});
    //mEq.operands(ins[0], {mpSubstituteOp});
    mEq.operands(pFirst, {mpSubstituteOp}); // REVIEW: minuend that is an operation
    // REVIEW_START: width of a derived operation's result (bug 11)
    // The operation's Q cells are its result's Q bits (the equation is
    // compiled as a whole by the Q cell at bit 0). With the equation's width,
    // a division had Q cells beyond its quotient without an output, and
    // comparing a Q integer division crashed the compiler.
    //resize(mEq.noqbs());
    resize(pOut->noqbs());
    // REVIEW_END
    linkEquation(); // REVIEW: nested derived operations are compiled
}

void QderivedOp::refreshOnOutput()
{
    Qdef::Sp pOut = Qop::output();
    Qnary::Sp pSubOpOut = dynamic_pointer_cast<Qnary>(mpSubstituteOp->Qop::output());
    Qdefs ins = Qop::inputs();
    mpSubstituteOp->releaseOperands();
    pSubOpOut->resize(0);
    mpSubstituteOp->operands(pSubOpOut, {pOut, ins[1]});
    mEq.releaseOperands();
    //mEq.operands(ins[0], {mpSubstituteOp});
    mEq.operands(firstOperandValue(ins[0]), {mpSubstituteOp}); // REVIEW: minuend that is an operation
    linkEquation(); // REVIEW: nested derived operations are compiled
}

/*** Substraction ***/

Qsubtract::Qsubtract()
	:QderivedOp(Qsubtract::cMark(), Qadd())
{}


/*** Division ***/

Qdivide::Qdivide()
	:QderivedOp(Qdivide::cMark(), Qmultiply())
{}

// REVIEW_START: signed multiplication
/*** Division of Quantum integers ***/

QdivideQints::QdivideQints()
	:QderivedOp(Qdivide::cMark(), QmultiplyQints())
{}
// REVIEW_END

/*** Sutraction of Quantum integers ***/

QsubtractQints::QsubtractQints()
	:QderivedOp(Qsubtract::cMark(), QaddQints())
{
}

QsubtractQints::QsubtractQints(const QsubtractQints& right)
	: QderivedOp(right), mCarryoverBits(right.mCarryoverBits)
{}

QsubtractQints::~QsubtractQints()
{}


void QsubtractQints::add(const Qevaluations& samples)
{
    QderivedOp::add(samples);
    for (auto carryover : mCarryoverBits)
        carryover->add(samples);
}

string QsubtractQints::solution(size_t atEvltn) const
{
    // REVIEW_START: signed subtraction
    // The difference is exact now (see refreshOnInputs), so the printed
    // result needs no correction from the last two carry Q bits.
    return Qop::solution(atEvltn);
    // REVIEW_END
    string opStr(Qop::solution(atEvltn));

    Qbit& lastCarryoverBit = *dynamic_pointer_cast<Qbit>(mCarryoverBits[1]);
    Qbit& last2CarryoverBit = *dynamic_pointer_cast<Qbit>(mCarryoverBits[0]);

    // when carryover last bit != carryover 2nd last bit
    Qvalue lastValue = lastCarryoverBit.solutionValue(atEvltn);
    Qvalue last2Value = last2CarryoverBit.solutionValue(atEvltn);
    if (lastValue != last2Value)
    {
        Qint::Sp pOut = static_pointer_cast<Qint>(Qop::output());
        long long outValue = pOut->solutionValue(atEvltn);
        size_t size = pOut->noqbs();
        Bits bOut(outValue);
        // when last carryover bit == 1 add to the result (output) n-th bit = 1
        // when 2nd last carryover bit == 1 add to the result (output) n-th bit = 0
        bOut[size] = lastValue == 0;
        Qint correct(size, pOut->id(), bOut);
        // replace result value
        size_t index = opStr.find(";");
        opStr = correct.toString() + opStr.substr(index, opStr.size() - index);
    }
    return opStr;
}

void QsubtractQints::refreshOnInputs()
{
    //Qnaries ins = Qnaries(Qop::inputs());
    //size_t nqbts0 = ins[0]->noqbs(), nqbts1 = ins[1]->noqbs();
    //if (nqbts0 < nqbts1)
    //    ins[0]->resize(nqbts1);
    //else if (nqbts0 > nqbts1)
    //    ins[1]->resize(nqbts0);
    // REVIEW_START: signed subtraction
    // a - b = d is computed as a == d + b. The difference d used to get the
    // width of b, so e.g. 2 - (-4) = 6 did not fit and wrapped around. Now d
    // gets as many Q bits as the range of a - b needs.
    Qdefs ins = Qop::inputs();
    Qnary::Sp pOut = dynamic_pointer_cast<Qnary>(Qop::output());
    if (ins.size() == 2 && pOut != nullptr && pOut->noqbs() == 0)
    {
        long long low0, high0, low1, high1;
        QaddQints::rangeOf(ins[0], low0, high0);
        QaddQints::rangeOf(ins[1], low1, high1);
        pOut->resize(QaddQints::bitsFor(low0 - high1, high0 - low1));
    }
    // REVIEW_END
    QderivedOp::refreshOnInputs();
}

void QsubtractQints::refreshOnOutput()
{
    QderivedOp::refreshOnOutput();

    // Save last 2 carryover quantum bits from substitute operation
    Qnary::Sp pOut = static_pointer_cast<Qnary>(substituteOp()->Qop::output());
    size_t size = pOut->noqbs();
    for (size_t at = size - 2; at < size; at++)
    {
        Qbit carryoverBit(Qaddition::Carry::Symbol(pOut->id() + to_string(at)));
        mCarryoverBits.push_back(carryoverBit.clone());
    }
}