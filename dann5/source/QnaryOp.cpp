#include <QnaryOp.h>
#include <QcellOps.h>
#include <Qbin.h>

using namespace dann5;

QnaryOp::QnaryOp(const string& id, size_t noArguments)
	: Qnary(id), Qop(noArguments)
{ }

void QnaryOp::resize(size_t size, Qvalue value)
{
	Qcells& logic = cells();
	size_t oSize = logic.size();
	logic.resize(size);
	Qnary::Sp pNaryOut = dynamic_pointer_cast<Qnary>(output());
	if (pNaryOut != nullptr)
	{
		for (size_t at = oSize; at < size; at++)
		{
			QnullCellOp::Sp pNullOp(new QnullCellOp());
			logic[at] = pNullOp;
			pNullOp->output(as_const(*pNaryOut)[at], at);
		}
	}
}

void QnaryOp::operands(const Qdef::Sp& pOut, const Qdefs& ins)
{
    Qop::operands(pOut, ins);
    refresh();
}

void QnaryOp::inputs(const Qdefs& args)
{
	Qop::inputs(args);
    refreshOnInputs();
}

void QnaryOp::append(Qdef::Sp argument)
{
	Qop::append(argument);
	if (Qop::inputs().size() == noInputs())
		refreshOnInputs();
}

Qdef::Sp QnaryOp::output(size_t forBit) const
{
	Qdef::Sp pOut = Qop::output(forBit);
	if (forBit != cAllBits)
	{
		Qnary::Sp pNaryOutput = dynamic_pointer_cast<Qnary>(pOut);
		if (pNaryOutput != nullptr)
			pOut = as_const(*pNaryOutput)[forBit];
	}
	return pOut;
}

void QnaryOp::output(const Qdef::Sp& pOut, size_t forBit)
{
	if (forBit == cAllBits)
		Qop::output(pOut, forBit);
	else
	{
		Qnary::Sp pNaryOutput = static_pointer_cast<Qnary>(Qop::output());
        Qcell::Sp pCellOut = dynamic_pointer_cast<Qcell>(pOut);
        if(pCellOut == nullptr)
            throw logic_error("ERROR @QnaryOp: Output is not Qcell or is not defined!");
		pNaryOutput->set(pCellOut, forBit);
	}
    refreshOnOutput();
}

void QnaryOp::releaseOperands()
{
    Qop::releaseOperands();
    cells().clear();
}

// REVIEW_START: carries of additions into a user variable
// A carry is named after its addition's output cell, e.g. #[p3]. Two
// additions into the same user variable, e.g. p = q3 * 3 + r3 and
// p = q5 * 5 + r5 in { p % 3 != 0; p % 5 != 0 }, or p = s * s + 8 * t * t
// and p % 3, got carries with the same names, so the solver merged two
// different carries and lost solutions. An addition whose output is a user
// variable (its output Q cell's id doesn't start with '_', as the ids of
// operation results do) now also names its carry after its first input,
// e.g. #[p3~_%03].
// Two additions with the same output and the same first input have the same
// carries, so sharing their names is still right.
namespace
{
    string addendTag(const Qcell& out, const Qaddition& addition)
    {
        const string& outId = out.id();
        if (outId.empty() || outId[0] == '_')
            return "";
        const Qdefs& ins = static_cast<const Qop&>(addition).inputs();
        if (ins.empty() || ins[0] == nullptr)
            return "";
        Qdef::Sp pIn = ins[0];
        Qop::Sp pInOp = dynamic_pointer_cast<Qop>(pIn);
        if (pInOp != nullptr && pInOp->Qop::output() != nullptr)
            pIn = pInOp->Qop::output();
        return "~" + pIn->id();
    }
}
// REVIEW_END

void QnaryOp::refreshOnOutput()
{
    Qnary::Sp pNaryOut = dynamic_pointer_cast<Qnary>(Qop::output());
    if (pNaryOut == nullptr)
        throw logic_error("ERROR @QnaryOp: Output is not Qnary or is not defined!");
    size_t size = noqbs(), outSize = pNaryOut->noqbs();
    // REVIEW_START: an existing output is extended, not given new unknowns
    // The output of an equality or a derived operation (subtraction,
    // division) is a variable, e.g. r in 'r -= x' (r == _+ + x). resize()
    // gave it new Q bits in superposition, so a 2-qubit r became a 4-qubit
    // variable. An output that already has Q bits is now extended (0 for
    // Q whole, the sign Q bit for Q integer); an empty result variable of an
    // operation is still created with Q bits in superposition.
    //if(size > outSize)
    //    pNaryOut->resize(size);
    if(size > outSize && outSize == 0)
        pNaryOut->resize(size);
    else if(size > outSize)
        pNaryOut->extend(size);
    // REVIEW_END
    else
        resize(outSize);
    Qcells& logic = cells();
    // REVIEW: the output cells, to find bits that repeat the bit below them
    Qcells outCells = as_const(*pNaryOut);
    for (size_t atBit = 0; atBit < size; atBit++)
    {
        Qop::Sp pOp = dynamic_pointer_cast<Qop>(logic[atBit]);
        if (pOp == nullptr)
        {
            QnullCellOp::Sp pNullOp(new QnullCellOp());
            logic[atBit] = pNullOp;
            pOp = pNullOp;
        }
        pOp->output(as_const(*pNaryOut)[atBit], atBit);
        // REVIEW_START: carry tag
        // an addition whose output cell repeats the cell of the bit below
        // (sign extension) tags its carry with its bit, so it gets its own
        // name (see Qaddition::carryTag)
        Qaddition::Sp pAddition = dynamic_pointer_cast<Qaddition>(pOp);
        if (pAddition != nullptr)
        {
            bool repeated = atBit > 0 && atBit < outCells.size()
                            && outCells[atBit] == outCells[atBit - 1];
            //pAddition->carryTag(repeated ? "@" + to_string(atBit) : "");
            pAddition->carryTag(addendTag(*as_const(*pNaryOut)[atBit], *pAddition)
                                + (repeated ? "@" + to_string(atBit) : ""));
        }
        // REVIEW_END
    }
}

string QnaryOp::toString(bool decomposed, size_t forBit) const
{
	if (!decomposed) return Qop::toString();
    const Qcells& logic = cells();
	if (forBit != cAllBits)
	{
		size_t size = logic.size();
		if (forBit < size)
			return logic[forBit]->toString(decomposed, forBit);
		else // if logic doesn't have requested cell return empty string
			return "";
	}

	size_t size = noqbs();
	string rStr("");
	for (size_t atBit = 0; atBit < size; atBit++)
	{
		rStr += logic[atBit]->toString(decomposed) + "; ";
	}
	return rStr;
}

