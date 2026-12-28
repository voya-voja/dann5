#include <Qadd.h>
#include <Factory.h>
#include <Qbit.h>
#include <Qint.h>
#include <algorithm>

using namespace dann5;

/*** Addition ***/

Qadd::Qadd(size_t noLastCarryBit)
	:QnaryOp(Qadd::cMark(), 2), mNoLastCarryBit(noLastCarryBit)
{}

Qadd::Qadd(const Qadd& right)
	: QnaryOp(right), mNoLastCarryBit(right.mNoLastCarryBit)
{}

Qadd::~Qadd()
{}

// REVIEW_START: results of fused additions (bug 9)
namespace
{
    // The integer of a definition's Q bits at evaluation 'atEvltn' (the
    // result's Q bits for an operation), sign extended if 'isSigned'; false
    // if a Q bit has no solution for that evaluation
    bool solutionOf(const Qdef::Sp& pDef, size_t atEvltn, bool isSigned,
                    long long& value)
    {
        Qdef::Sp pValueDef = pDef;
        Qop::Sp pOp = dynamic_pointer_cast<Qop>(pDef);
        if (pOp != nullptr && pOp->Qop::output() != nullptr)
            pValueDef = pOp->Qop::output();
        Qnary::Sp pNary = dynamic_pointer_cast<Qnary>(pValueDef);
        if (pNary == nullptr) return false;
        Qcells bits = as_const(*pNary);
        size_t size = bits.size();
        if (size == 0 || size > 63) return false;
        unsigned long long word = 0;
        for (size_t at = 0; at < size; at++)
        {
            Qvalue bit = bits[at]->solutionValue(atEvltn);
            if (bit != 0 && bit != 1) return false;
            word |= (unsigned long long)bit << at;
        }
        if (isSigned && ((word >> (size - 1)) & 1) == 1)
            word |= ~0ull << size;
        value = (long long)word;
        return true;
    }
}

void Qadd::add(const Qevaluations& evaluations)
{
    Qop::add(evaluations);
    Qnary::Sp pOut = dynamic_pointer_cast<Qnary>(Qop::output());
    if (pOut == nullptr) return;
    Qcells outBits = as_const(*pOut);
    // the number of evaluations the operands' Q bits have solutions for
    size_t noEvaluations = 0;
    const Qdefs& ins = Qop::inputs();
    for (auto pIn : ins)
    {
        Qdef::Sp pValueDef = pIn;
        Qop::Sp pInOp = dynamic_pointer_cast<Qop>(pIn);
        if (pInOp != nullptr && pInOp->Qop::output() != nullptr)
            pValueDef = pInOp->Qop::output();
        Qnary::Sp pNary = dynamic_pointer_cast<Qnary>(pValueDef);
        if (pNary == nullptr) continue;
        for (auto pBit : Qcells(as_const(*pNary)))
            noEvaluations = max(noEvaluations, pBit->solutions().size());
    }
    bool isSigned = dynamic_pointer_cast<Qint>(Qop::output()) != nullptr;
    for (size_t atEvltn = 0; atEvltn < noEvaluations; atEvltn++)
    {
        bool missing = false;
        for (auto pBit : outBits)
            missing = missing || (pBit->value() == cSuperposition
                                  && pBit->solutions().size() <= atEvltn);
        if (!missing) continue;
        // the sum of the operands; 'S' where an operand has no solution
        long long sum = 0;
        bool known = true;
        for (auto pIn : ins)
        {
            long long value = 0;
            known = known && solutionOf(pIn, atEvltn, isSigned, value);
            sum += value;
        }
        // All of the result's Q bits are set: when the addition is fused into
        // an outer one, the Q bits that do have solutions can include the
        // outer addition's carries, so they aren't this sum either
        for (size_t at = 0; at < outBits.size(); at++)
        {
            Qcell::Sp pBit = outBits[at];
            if (pBit->value() != cSuperposition) continue;
            Qvalue bit = cSuperposition;
            if (known)
                bit = at < 64 ? Qvalue(((unsigned long long)sum >> at) & 1)
                              : Qvalue(sum < 0 ? 1 : 0);
            Qvalues& solutions = pBit->solutions();
            if (solutions.size() > atEvltn)
                solutions[atEvltn] = bit;
            else
                solutions.push_back(bit);
        }
    }
}
// REVIEW_END

void Qadd::refreshOnInputs()
{
	size_t size = Qop::noqbs() + mNoLastCarryBit;
	Qcells& addCells = cells();
	addCells.resize(size);
	const Qdefs& args = Qop::inputs();
	Qnary::Sp pLeft = dynamic_pointer_cast<Qnary>(args[0]),
		pRight = dynamic_pointer_cast<Qnary>(args[1]);

	Qaddition::Carry::Sp pCarry = nullptr;
	bool checkSize = true;
	for (size_t atBit = 0; atBit < size; atBit++)
	{
		bool assignOutput = pCarry != nullptr || 
							(pLeft->noqbs() > atBit && pRight->noqbs() > atBit);
		if (checkSize && !assignOutput)
		{
			size--;
			addCells.resize(size);
			if (atBit >= size) return;
			checkSize = false;
		}
		addCells[atBit] = opAt(pLeft, pRight, atBit, pCarry, assignOutput);
	}
}

Qcell::Sp Qadd::opAt(const Qnary::Sp& pLeft, const Qnary::Sp& pRight,
			size_t atBit, Qaddition::Carry::Sp& pCarry, bool assignOutput) const
{
	size_t lSize = pLeft->noqbs(), rSize = pRight->noqbs();
	// A created Qop object is half- or full-adder Q cell operation
	QcellOp::Sp pOp = nullptr;
	if (atBit < lSize && atBit < rSize)
	{	// when both left and right operand have defined cells at the bit-level
		Qcell::Sp pLcell(as_const(*pLeft)[atBit]), 
				  pRcell(as_const(*pRight)[atBit]);
		if (atBit == 0 || pCarry == nullptr)
		{	// for bit level 0 use quantum adjusted adder circuit
            QadjustAdder adjustAdder;
			pOp = adjustAdder.process({ pLcell, pRcell } );
		}
		else
		{	// otherwise if both left and right cells are defined use adder
			// circuit
			pOp = Factory<string, QcellOp>::Instance().create(Qadder::cMark());
			pOp->inputs({ pLcell, pRcell, pCarry });
		}
	}
	else if (atBit < lSize)
	{	// when only left operand has defined cells use quantum adjusted adder  
		// circuite to add carry cell
		Qcell::Sp pLcell(as_const(*pLeft)[atBit]);
		if (pCarry == nullptr)
			pOp = dynamic_pointer_cast<QcellOp>(pLcell);
		else
        {
            QadjustAdder adjustAdder;
            pOp = adjustAdder.process({ pLcell, pCarry });
        }
	}
	else if (atBit < rSize)
	{	// when only right operand has defined cells use xor circuite to add
		// carry cell
		Qcell::Sp pRcell(as_const(*pRight)[atBit]);
		if (pCarry == nullptr)
			pOp = dynamic_pointer_cast<QcellOp>(pRcell);
		else
        {
            QadjustAdder adjustAdder;
            pOp = adjustAdder.process({ pRcell, pCarry });
        }
	}
	else // when there is no defined cells for left or right operand
	{	// return the last carry bit as a last cell of the addition operation
        return pCarry; // no need to change carry bit output
	}
	if (pOp != nullptr && assignOutput)
	{ 
        Qbit out(pOp->createOutId());
        pOp->output(out.clone());
        Qaddition::Sp pAddition = dynamic_pointer_cast<Qaddition>(pOp);
        QadjustAdder::Sp pAdjustAdder = dynamic_pointer_cast<QadjustAdder>(pOp);
        if (pAddition == nullptr || 
			(pAdjustAdder != nullptr && pAdjustAdder->isExtended()))
            pCarry = nullptr;
        else
            pCarry = as_const(*pAddition).carry();
	}
	// return the cell addition operation
	return(pOp);
}

/*** Addition of Quantum integers ***/

QaddQints::QaddQints()
	:Qadd(0)
{}

QaddQints::QaddQints(const QaddQints& right)
	: Qadd(right), mCarryoverBits(right.mCarryoverBits),
	  mLow(right.mLow), mHigh(right.mHigh) // REVIEW: signed addition
{}

QaddQints::~QaddQints()
{}

void QaddQints::add(const Qevaluations& samples)
{
	Qadd::add(samples);
	for(auto carryover: mCarryoverBits)
		carryover->add(samples);
}

string QaddQints::solution(size_t atEvltn) const
{
	// REVIEW_START: signed addition
	// The sum is exact now (see refreshOnInputs), so the printed result needs
	// no correction from the last two carry Q bits.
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
		bOut[size] = lastValue == 1;
		Qint correct(size, pOut->id(), bOut);
		// replace result value
		size_t index = opStr.find(";");
		opStr = correct.toString() + opStr.substr(index,opStr.size() - index);
	}
	return opStr;
}

// REVIEW_START: signed addition
// The range of values of a Q integer addition input: the range of a nested
// Q integer addition, the value of a known Q integer, or the range of its
// width otherwise (Q bits repeating the sign Q bit are not counted)
void QaddQints::rangeOf(const Qdef::Sp& pInput, long long& low, long long& high)
{
	QaddQints::Sp pAdd = dynamic_pointer_cast<QaddQints>(pInput);
	if (pAdd != nullptr && (pAdd->mLow != 0 || pAdd->mHigh != 0))
	{
		low = pAdd->mLow;
		high = pAdd->mHigh;
		return;
	}
	Qnary::Sp pNary = dynamic_pointer_cast<Qnary>(pInput);
	// for an operation use its result variable: its Q cells are operations
	// whose value() is computed, not the value of the result
	QnaryOp::Sp pOp = dynamic_pointer_cast<QnaryOp>(pInput);
	if (pOp != nullptr && dynamic_pointer_cast<Qnary>(pOp->Qop::output()) != nullptr)
		pNary = dynamic_pointer_cast<Qnary>(pOp->Qop::output());
	Qcells bits = as_const(*pNary);
	size_t width = bits.size();
	while (width > 1 && bits[width - 1] == bits[width - 2])
		width--;
	bool known = width > 0;
	long long value = 0;
	for (size_t at = 0; known && at < width; at++)
	{
		Qvalue bit = bits[at]->value();
		if (bit == cSuperposition)
			known = false;
		else if (bit == 1)
			value |= (1LL << at);
	}
	if (known)
	{
		if (width < 64 && bits[width - 1]->value() == 1)
			value -= (1LL << width);
		low = high = value;
		return;
	}
	if (width == 0) width = 1;
	low = -(1LL << (width - 1));
	high = (1LL << (width - 1)) - 1;
}

// The number of Q bits a two's complement value in [low, high] needs
size_t QaddQints::bitsFor(long long low, long long high)
{
	size_t bits = 1;
	while (bits < 63 && (low < -(1LL << (bits - 1)) || high > (1LL << (bits - 1)) - 1))
		bits++;
	return bits;
}
// REVIEW_END

void QaddQints::refreshOnInputs()
{	// NOTE: test without resizing them
	Qnaries ins = Qnaries(Qop::inputs());
	size_t nqbts0 = ins[0]->noqbs(), nqbts1 = ins[1]->noqbs();
	// REVIEW_START: signed addition
	// The inputs used to be resized with new Q bits in superposition (new
	// unknowns, not a sign extension), and the n-bit sum wrapped around; only
	// the printed result was corrected afterwards (see solution()). Now both
	// inputs are sign extended by one Q bit more than the wider of them, by
	// repeating their sign Q bit, so the (n+1)-bit sum of two n-bit two's
	// complement values is exact and the carry out of the top Q bit is not
	// part of the result.
	//if (nqbts0 < nqbts1)
	//	ins[0]->resize(nqbts1);
	//else if (nqbts0 > nqbts1)
	//	ins[1]->resize(nqbts0);
	// The sum gets as many Q bits as its range of values needs, e.g.
	// x\3q + (-2) is in [-6, 1] and needs 4 Q bits, adding z\2q to it gives
	// [-8, 2], which still fits in 4 Q bits. Adding one Q bit at every level
	// of a chained sum would make the QUBO much bigger than necessary.
	long long low0, high0, low1, high1;
	rangeOf(Qop::inputs()[0], low0, high0);
	rangeOf(Qop::inputs()[1], low1, high1);
	mLow = low0 + low1;
	mHigh = high0 + high1;
	size_t size = (std::max)((std::max)(nqbts0, nqbts1), bitsFor(mLow, mHigh));
	ins[0]->repeatTop(size);
	ins[1]->repeatTop(size);
	// REVIEW_END
	Qadd::refreshOnInputs();
}
 
void QaddQints::refreshOnOutput()
{
	Qadd::refreshOnOutput();

	// Save last 2 carryover quantum bits
	Qnary::Sp pOut = static_pointer_cast<Qnary>(Qop::output());
	size_t size = pOut->noqbs();
	for (size_t at = size - 2; at < size; at++)
	{
		Qbit carryoverBit(Qaddition::Carry::Symbol(pOut->id() + to_string(at)));
		mCarryoverBits.push_back(carryoverBit.clone());
	}
}