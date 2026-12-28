//
//  QnaryOps.cpp
//  d5o_ta_Xc
//
//  Created by Nebojsa Vojinovic on 2023-11-21.
//

#include <QnaryOps.h>
#include <Qbit.h>
#include <Qwhole.h>
#include <Qint.h> // REVIEW: Q integer comparisons
#include <algorithm>
#include <Qexpr.h>
#include <Qassign.h>

using namespace dann5;

string QnaryOperator::toString(bool decomposed, size_t forBit) const
{
    string str("?"), rest(""), rStr("");
    if (!decomposed) rStr += "(";
    Qdef::Sp pOut = Qop::output();
    if (pOut != nullptr)
    {
        str = pOut->toString(decomposed, forBit);
        if (decomposed)
        {
            // if operand is a sub-operation
            Qop::Sp pOp = dynamic_pointer_cast<Qop>(pOut);
            if (pOp != nullptr)
            {
                if (rest != "") rest += "; ";
                rest += str;
                str = pOp->output(forBit)->toString(decomposed, forBit); // extract sub-operation output
            }
        }
    }
    rStr += str + " " + identifier() + " ";
    Qdef::Sp pIn = Qop::inputs()[0];
    if (pIn != nullptr)
    {
        str = pIn->toString(decomposed, forBit);
        if (decomposed)
        {
            // if operand is a sub-operation
            Qop::Sp pOp = dynamic_pointer_cast<Qop>(pIn);
            if (pOp != nullptr)
            {
                rest += str;
                str = pOp->output(forBit)->toString(decomposed, forBit); // extract sub-operation output
            }
        }
        rStr += str;
    }
    if (!decomposed)
        rStr += ")";
    else if (rest != "")
        rStr += "; " + rest;
    return rStr;
}

void QnaryOperator::refreshOnInputs()
{
    Qnaries ins(Qop::inputs());
    Qnary::Sp pLeft = ins[0];

    size_t size = Qop::noqbs();
    // REVIEW_START: an operator's input is extended to the operator's width
    // A shorter input was read as 0 beyond its Q bits; a negative Q integer
    // needs its sign Q bit repeated, e.g. y = -2 compared with a 4-qubit x.
    // Only Q integers: for Q binary operands of different widths the meaning
    // of == is an open question (see the semantics note), and Q whole
    // inputs already read as 0 beyond their Q bits.
    QnaryOp::Sp pInOp = dynamic_pointer_cast<QnaryOp>(pLeft);
    if (pInOp == nullptr && dynamic_pointer_cast<Qint>(pLeft) != nullptr)
        pLeft->repeatTop(size);
    else if (pInOp != nullptr
             && dynamic_pointer_cast<Qint>(pInOp->Qop::output()) != nullptr)
        pLeft->repeatTop(size);
    // REVIEW_END
    Qcells& opCells = cells();
    opCells.clear();
    for (size_t atBit = 0; atBit < size; atBit++)
    {
        QcellOp::Sp pOp = Factory<string, QcellOp>::Instance().create(id());
        Qcell::Sp pLcell(as_const(*pLeft)[atBit]);
        pOp->inputs({pLcell});
        opCells.push_back(pOp);
    }
}

// REVIEW_START: comparisons through one plain-operand path
// Every comparison had four copies of its logic, one per combination of
// "operand is a variable / an operation". The copies for operations used the
// wrong carry (the top Q bit of the operation instead of the carry of the
// comparison's own addition), so e.g. x > (y + z) was solved as x <= y + z,
// and the helper 'aux' had the width of one operand only. Now:
//  1. an operand that is an operation is added as a statement and its result
//     variable is compared; when that variable would receive the sum of the
//     comparison's addition, a helper variable equal to it is used instead,
//  2. a Q integer operand is mapped to an unsigned Q whole that keeps its
//     order: sign extended to the comparison width and its top Q bit
//     inverted (value + 2^(width-1)), so signed values compare correctly,
//  3. the logic for two variables (which was right) runs with 'aux' as wide
//     as the wider operand.
namespace
{
	// width of a comparison operand (a variable or an operation)
	size_t widthOf(const Qdef::Sp& pArg)
	{
		return pArg->noqbs();
	}

	// true if the comparison operand is a Q integer or a Q integer operation
	bool isQint(const Qdef::Sp& pArg)
	{
		if (dynamic_pointer_cast<Qint>(pArg) != nullptr) return true;
		QnaryOp::Sp pOp = dynamic_pointer_cast<QnaryOp>(pArg);
		return pOp != nullptr
			&& dynamic_pointer_cast<Qint>(pOp->Qop::output()) != nullptr;
	}

	// Returns the comparison operand as a plain, unsigned Q whole. For an
	// operand that is an operation, a helper variable equal to the operation
	// is added to the comparison function and used. A Q integer is extended to 'width'
	// and its top Q bit is inverted.
	Qwhole comparable(const Qdef::Sp& pArg, size_t width, const Qop& op,
					  Qfunction& function, bool isSum, bool ordered = true)
	{
		bool qint = isQint(pArg);
		Qnary::Sp pValue = dynamic_pointer_cast<Qnary>(pArg);
		QnaryOp::Sp pOp = dynamic_pointer_cast<QnaryOp>(pArg);
		if (pOp != nullptr && !isSum)
		{
			// the operation's own result is an input of the comparison's
			// addition: use its result variable, add the operation itself
			if (qint)
				function << Qexpr<Qint>(pOp);
			else
				function << Qexpr<Qwhole>(pOp);
			pValue = dynamic_pointer_cast<Qnary>(pOp->Qop::output());
		}
		else if (pOp != nullptr)
		{
			// The operand receives the sum of the comparison's addition. A
			// helper variable equal to the operation's result is used: writing
			// the sum straight into the operation's result Q bits clashes with
			// the operation's own auxiliary nodes (both named #[<result bit>]),
			// and assigning the operation to the helper would replace the
			// operation's result variable (e.g. the left operand of a nested
			// comparison). An equality does neither.
			if (qint)
			{
				Qexpr<Qint> expr(pOp);
				// Qint(size, id) has size + 1 Q bits (the sign Q bit)
				Qint helper(expr.noqbs() - 1, op.createOutId() + "v");
				function << (helper == expr);
				pValue = static_pointer_cast<Qnary>(helper.clone());
			}
			else
			{
				Qexpr<Qwhole> expr(pOp);
				Qwhole helper(expr.noqbs(), op.createOutId() + "v");
				function << (helper == expr);
				pValue = static_pointer_cast<Qnary>(helper.clone());
			}
		}
		const Qcells valueCells = as_const(*pValue);
		size_t size = valueCells.size();
		// the plain copy shares the operand's Q bits; Q bits it adds later
		// (zeros and the carry) get its own unique name, so they never clash
		// with Q bits the function compiler adds to the operand itself
		string plainId = op.createOutId() + "c";
		// != and == do not depend on order: a Q integer is only sign extended
		if (qint && !ordered && size > 0)
		{
			Qwhole plain((std::max)(width, size), plainId);
			for (size_t at = 0; at < plain.noqbs(); at++)
				plain.set(at < size ? valueCells[at] : valueCells[size - 1], at);
			return plain;
		}
		if (!qint || size == 0)
		{
			Qwhole plain(size, plainId);
			for (size_t at = 0; at < size; at++)
				plain.set(valueCells[at], at);
			return plain;
		}
		// Q integer: sign extend to width, then invert the top Q bit
		Qwhole plain(width, plainId);
		Qcell::Sp pSign = valueCells[size - 1];
		for (size_t at = 0; at < width; at++)
			plain.set(at < size ? valueCells[at] : pSign, at);
		Qbit& sign = *dynamic_pointer_cast<Qbit>(pSign);
		Qcell::Sp pTop = nullptr;
		if (sign.value() != cSuperposition)
			pTop = Qcell::Sp(new Qbit(sign.id(), 1 - sign.value()));
		else
		{
			Qbit inverted(op.createOutId());
			Qassign<Qbit> invert = inverted = ~sign;
			function << invert;
			pTop = dynamic_pointer_cast<Qcell>(invert.assignee());
		}
		plain.set(pTop, width - 1);
		return plain;
	}

	// The comparison width: the wider operand
	size_t comparisonWidth(const Qdef::Sp& pLeft, const Qdef::Sp& pRight)
	{
		return (std::max)(widthOf(pLeft), widthOf(pRight));
	}

	// Returns the carry Q bit of 'sum = aux + addend': the top Q bit of the
	// assignee, which is set in superposition
	Qbit& carryOf(Qassign<Qwhole>& addition)
	{
		Qwhole& result = *static_pointer_cast<Qwhole>(addition.assignee());
		Qbit& carry = result[addition.noqbs() - 1];
		if (carry.value() != cSuperposition)
			carry.value(cSuperposition);
		return carry;
	}
}

void QnaryNeq::refresh()
{
	Qfunction::refresh();
	Qdef::Sp pLeft = Qop::output(), pRight = Qop::inputs()[0];
	size_t width = comparisonWidth(pLeft, pRight);
	Qwhole left = comparable(pLeft, width, *this, *this, true, false);
	Qwhole right = comparable(pRight, width, *this, *this, false, false);
	// left != right  <=>  left + carry * 2^n = aux + right with aux != 0
	Qwhole aux((std::max)(width, size_t(2)), createOutId());
	size_t size = aux.noqbs();
	Qexpr<Qbit> qbXpr;
	qbXpr = aux[1] | aux[0];
	for (size_t at = 2; at < size; at++)
		qbXpr = aux[at] | qbXpr;
	Qassign<Qwhole> addition = left = aux + right;
	carryOf(addition);
	*this << addition;
	*this << (Qbit::_1 = qbXpr);
}

void QnaryLt::refresh()
{
	Qfunction::refresh();
	Qdef::Sp pLeft = Qop::output(), pRight = Qop::inputs()[0];
	size_t width = comparisonWidth(pLeft, pRight);
	Qwhole left = comparable(pLeft, width, *this, *this, true);
	Qwhole right = comparable(pRight, width, *this, *this, false);
	// left < right  <=>  left + 2^n = aux + right, i.e. the addition carries
	Qwhole aux(width, createOutId());
	Qassign<Qwhole> addition = left = aux + right;
	Qbit& carry = carryOf(addition);
	*this << addition;
	*this << (Qbit::_0 != carry);
}

void QnaryLe::refresh()
{
	Qfunction::refresh();
	Qdef::Sp pLeft = Qop::output(), pRight = Qop::inputs()[0];
	size_t width = comparisonWidth(pLeft, pRight);
	Qwhole left = comparable(pLeft, width, *this, *this, false);
	Qwhole right = comparable(pRight, width, *this, *this, true);
	// left <= right  <=>  right = aux + left without a carry
	Qwhole aux(width, createOutId());
	Qassign<Qwhole> addition = right = aux + left;
	Qbit& carry = carryOf(addition);
	*this << addition;
	*this << (Qbit::_0 == carry);
}

void QnaryGt::refresh()
{
	Qfunction::refresh();
	Qdef::Sp pLeft = Qop::output(), pRight = Qop::inputs()[0];
	size_t width = comparisonWidth(pLeft, pRight);
	Qwhole left = comparable(pLeft, width, *this, *this, false);
	Qwhole right = comparable(pRight, width, *this, *this, true);
	// left > right  <=>  right + 2^n = aux + left, i.e. the addition carries
	Qwhole aux(width, createOutId());
	Qassign<Qwhole> addition = right = aux + left;
	Qbit& carry = carryOf(addition);
	*this << addition;
	*this << (Qbit::_0 != carry);
}

void QnaryGe::refresh()
{
	Qfunction::refresh();
	Qdef::Sp pLeft = Qop::output(), pRight = Qop::inputs()[0];
	size_t width = comparisonWidth(pLeft, pRight);
	Qwhole left = comparable(pLeft, width, *this, *this, true);
	Qwhole right = comparable(pRight, width, *this, *this, false);
	// left >= right  <=>  left = aux + right without a carry
	Qwhole aux(width, createOutId());
	Qassign<Qwhole> addition = left = aux + right;
	Qbit& carry = carryOf(addition);
	*this << addition;
	*this << (Qbit::_0 == carry);
}
// REVIEW_END

/* REVIEW_START: comparisons through one plain-operand path (old code)
void QnaryNeq::refresh()
{
    Qfunction::refresh();
    // define aux variable
    Qdef::Sp pOut = Qop::output();
    Qdef::Sp pIn = Qop::inputs()[0];
    Qwhole aux(pIn->noqbs(), createOutId());
    size_t size = aux.noqbs();
    if (size < 2)
        aux.resize(2);
    // set not-equal condition
    Qexpr<Qbit> qbXpr;
    qbXpr = aux[1] | aux[0];
    for (size_t at = 2; at < size; at++)
        qbXpr = aux[at] | qbXpr;
    // define not-equal expression considering the argumens can be quantum
    // whole or quantum operations
    QnaryOp::Sp pOutOp = dynamic_pointer_cast<QnaryOp>(pOut),
    pInOp  = dynamic_pointer_cast<QnaryOp>(pIn);
    if(pOutOp == nullptr && pInOp == nullptr)
    {
        Qwhole& out = *static_pointer_cast<Qwhole>(pOut);
        Qwhole& in = *static_pointer_cast<Qwhole>(pIn);
        Qassign<Qwhole> addition = out = aux + in;
        Qwhole& additionResult = *static_pointer_cast<Qwhole>(addition.assignee());
        Qbit& additionLastBit = additionResult[addition.noqbs() - 1];
        if (additionLastBit.value() != cSuperposition)
            additionLastBit.value(cSuperposition);
        static_cast<Qfunction&>(*this) = addition, Qbit::_1 = qbXpr;
    }
    else if(pOutOp == nullptr)
    {
        Qwhole& out = *static_pointer_cast<Qwhole>(pOut);
        Qexpr<Qwhole> in(pInOp);
        Qassign<Qwhole> addition = out = aux + in;
        Qwhole& additionResult = *static_pointer_cast<Qwhole>(addition.assignee());
        Qbit& additionLastBit = additionResult[addition.noqbs() - 1];
        if (additionLastBit.value() != cSuperposition)
            additionLastBit.value(cSuperposition);
        static_cast<Qfunction&>(*this) = addition, Qbit::_1 = qbXpr;
    }
    else if(pInOp == nullptr)
    {
        Qexpr<Qwhole> out(pOutOp);
        Qwhole& in = *static_pointer_cast<Qwhole>(pIn);
        static_cast<Qfunction&>(*this) = out == aux + in, Qbit::_1 = qbXpr;
    }
    else
    {
        Qexpr<Qwhole> out(pOutOp);
        Qexpr<Qwhole> in(pInOp);
        static_cast<Qfunction&>(*this) = out == aux + in, Qbit::_1 = qbXpr;
    }
}

void QnaryLt::refresh()
{
    Qfunction::refresh();
    // define aux variable
    Qdef::Sp pOut = Qop::output();
    Qdef::Sp pIn = Qop::inputs()[0];
    Qwhole aux(pIn->noqbs(), createOutId());
    // define less-than expression considering the argumens can be quantum
    // whole or quantum operations
    QnaryOp::Sp pOutOp = dynamic_pointer_cast<QnaryOp>(pOut),
    pInOp  = dynamic_pointer_cast<QnaryOp>(pIn);
    if(pOutOp == nullptr && pInOp == nullptr)
    {
        Qwhole& out = *static_pointer_cast<Qwhole>(pOut);
        Qwhole& in = *static_pointer_cast<Qwhole>(pIn);
        Qassign<Qwhole> addition = out = aux + in;
        Qwhole& additionResult = *static_pointer_cast<Qwhole>(addition.assignee());
        Qbit& additionLastBit = additionResult[addition.noqbs() - 1];
        if (additionLastBit.value() != cSuperposition)
            additionLastBit.value(cSuperposition);
        static_cast<Qfunction&>(*this) = addition, Qbit::_0 != additionLastBit;
    }
    else if(pOutOp == nullptr)
    {
        Qwhole& out = *static_pointer_cast<Qwhole>(pOut);
        Qexpr<Qwhole> in(pInOp);
        Qassign<Qwhole> addition = out = aux + in;
        Qwhole& additionResult = *static_pointer_cast<Qwhole>(addition.assignee());
        Qbit& additionLastBit = additionResult[addition.noqbs() - 1];
        if (additionLastBit.value() != cSuperposition)
            additionLastBit.value(cSuperposition);
        static_cast<Qfunction&>(*this) = addition, Qbit::_0 != additionLastBit;
    }
    else if(pInOp == nullptr)
    {
        Qexpr<Qwhole> out(pOutOp);
        Qwhole& in = *static_pointer_cast<Qwhole>(pIn);
        Qexpr<Qwhole> compare = aux + in;
        const QnaryOp& compOp = dynamic_cast<const QnaryOp&>(compare.root());
        Qcell::Sp pOutCell = compOp[compOp.noqbs() - 1];
        QcellOp::Sp pOutCellOp = dynamic_pointer_cast<QcellOp>(pOutCell);
        Qbit& outOpOut = *dynamic_pointer_cast<Qbit>(pOutCellOp->Qop::output());
        static_cast<Qfunction&>(*this) = out == compare, Qbit::_0 != outOpOut;
    }
    else
    {
        Qexpr<Qwhole> out(pOutOp);
        Qexpr<Qwhole> in(pInOp);
        Qexpr<Qwhole> compare = aux + in;
        Qcell::Sp pOutCell = as_const(*pOutOp)[pOutOp->noqbs() - 1];
        QcellOp::Sp pOutCellOp = dynamic_pointer_cast<QcellOp>(pOutCell);
        Qbit& outOpOut = *dynamic_pointer_cast<Qbit>(pOutCellOp->Qop::output());
        static_cast<Qfunction&>(*this) = out == compare, Qbit::_0 != outOpOut;
    }
}

void QnaryLe::refresh()
{
    Qfunction::refresh();
    // define aux variable
    Qdef::Sp pOut = Qop::output();
    Qdef::Sp pIn = Qop::inputs()[0];
    Qwhole aux(pIn->noqbs(), createOutId());
    // define less-than-or-equal expression considering the argumens can be
    // quantum whole or quantum operations
    QnaryOp::Sp pOutOp = dynamic_pointer_cast<QnaryOp>(pOut),
    pInOp  = dynamic_pointer_cast<QnaryOp>(pIn);
    if(pOutOp == nullptr && pInOp == nullptr)
    {
        Qwhole& out = *static_pointer_cast<Qwhole>(pOut);
        Qwhole& in = *static_pointer_cast<Qwhole>(pIn);
        Qassign<Qwhole> addition = in = aux + out;
        Qwhole& additionResult = *static_pointer_cast<Qwhole>(addition.assignee());
        Qbit& additionLastBit = additionResult[addition.noqbs() - 1];
        if (additionLastBit.value() != cSuperposition)
            additionLastBit.value(cSuperposition);
        static_cast<Qfunction&>(*this) = addition, Qbit::_0 == additionLastBit;
    }
    else if(pOutOp == nullptr)
    {
        Qwhole& out = *static_pointer_cast<Qwhole>(pOut);
        Qexpr<Qwhole> in(pInOp);
        Qcell::Sp pInCell = as_const(*pInOp)[pInOp->noqbs() - 1];
        QcellOp::Sp pInCellOp = dynamic_pointer_cast<QcellOp>(pInCell);
        Qbit& inOpOut = *dynamic_pointer_cast<Qbit>(pInCellOp->Qop::output());
        Qexpr<Qwhole> addition = in == aux + out;
        static_cast<Qfunction&>(*this) = addition, Qbit::_0 == inOpOut;
    }
    else if(pInOp == nullptr)
    {
        Qexpr<Qwhole> out(pOutOp);
        Qwhole& in = *static_pointer_cast<Qwhole>(pIn);
        Qassign<Qwhole> addition = in = aux + out;
        Qwhole& additionResult = *static_pointer_cast<Qwhole>(addition.assignee());
        Qbit& additionLastBit = additionResult[addition.noqbs() - 1];
        if (additionLastBit.value() != cSuperposition)
            additionLastBit.value(cSuperposition);
        static_cast<Qfunction&>(*this) = addition, Qbit::_0 == additionLastBit;
    }
    else
    {
        Qexpr<Qwhole> out(pOutOp);
        Qexpr<Qwhole> in(pInOp);
        Qcell::Sp pInCell = as_const(*pInOp)[pInOp->noqbs() - 1];
        QcellOp::Sp pInCellOp = dynamic_pointer_cast<QcellOp>(pInCell);
        Qbit& inOpOut = *dynamic_pointer_cast<Qbit>(pInCellOp->Qop::output());
        Qexpr<Qwhole> addition = in == aux + out;
        static_cast<Qfunction&>(*this) = addition, Qbit::_0 == inOpOut;
    }
}

void QnaryGt::refresh()
{
    Qfunction::refresh();
    // define aux variable
    Qdef::Sp pOut = Qop::output();
    Qdef::Sp pIn = Qop::inputs()[0];
    Qwhole aux(pIn->noqbs(), createOutId());
    // define greater-than expression considering the argumens can be
    // quantum whole or quantum operations
    QnaryOp::Sp pOutOp = dynamic_pointer_cast<QnaryOp>(pOut),
        pInOp = dynamic_pointer_cast<QnaryOp>(pIn);
    if (pOutOp == nullptr && pInOp == nullptr)
    {
        Qwhole& out = *static_pointer_cast<Qwhole>(pOut);
        Qwhole& in = *static_pointer_cast<Qwhole>(pIn);
        Qassign<Qwhole> addition = in = aux + out;
        Qwhole& additionResult = *static_pointer_cast<Qwhole>(addition.assignee());
        Qbit& additionLastBit = additionResult[addition.noqbs() - 1];
        if (additionLastBit.value() != cSuperposition)
            additionLastBit.value(cSuperposition);
        static_cast<Qfunction&>(*this) = addition, Qbit::_0 != additionLastBit;
    }
    else if (pOutOp == nullptr)
    {
        Qwhole& out = *static_pointer_cast<Qwhole>(pOut);
        Qexpr<Qwhole> in(pInOp);
        Qcell::Sp pInCell = as_const(*pInOp)[pInOp->noqbs() - 1];
        QcellOp::Sp pInCellOp = dynamic_pointer_cast<QcellOp>(pInCell);
        Qbit& inOpOut = *dynamic_pointer_cast<Qbit>(pInCellOp->Qop::output());
        Qexpr<Qwhole> addition = in == aux + out;
        static_cast<Qfunction&>(*this) = addition, Qbit::_0 != inOpOut;
    }
    else if (pInOp == nullptr)
    {
        Qexpr<Qwhole> out(pOutOp);
        Qwhole& in = *static_pointer_cast<Qwhole>(pIn);
        Qassign<Qwhole> addition = in = aux + out;
        Qwhole& additionResult = *static_pointer_cast<Qwhole>(addition.assignee());
        Qbit& additionLastBit = additionResult[addition.noqbs() - 1];
        if (additionLastBit.value() != cSuperposition)
            additionLastBit.value(cSuperposition);
        static_cast<Qfunction&>(*this) = addition, Qbit::_0 != additionLastBit;
    }
    else
    {
        Qexpr<Qwhole> out(pOutOp);
        Qexpr<Qwhole> in(pInOp);
        Qcell::Sp pInCell = as_const(*pInOp)[pInOp->noqbs() - 1];
        QcellOp::Sp pInCellOp = dynamic_pointer_cast<QcellOp>(pInCell);
        Qbit& inOpOut = *dynamic_pointer_cast<Qbit>(pInCellOp->Qop::output());
        Qexpr<Qwhole> addition = in == aux + out;
        static_cast<Qfunction&>(*this) = addition, Qbit::_0 != inOpOut;
    }
}

void QnaryGe::refresh()
{
    Qfunction::refresh();
    // define aux variable
    Qdef::Sp pOut = Qop::output();
    Qdef::Sp pIn = Qop::inputs()[0];
    Qwhole aux(pOut->noqbs(), createOutId());
    // define greater-than-or-equal expression considering the argumens can be
    // quantum whole or quantum operations
    QnaryOp::Sp pOutOp = dynamic_pointer_cast<QnaryOp>(pOut),
    pInOp  = dynamic_pointer_cast<QnaryOp>(pIn);
    if(pOutOp == nullptr && pInOp == nullptr)
    {
        Qwhole& out = *static_pointer_cast<Qwhole>(pOut);
        Qwhole& in = *static_pointer_cast<Qwhole>(pIn);
        Qassign<Qwhole> addition = out = aux + in;
        Qwhole& additionResult = *static_pointer_cast<Qwhole>(addition.assignee());
        Qbit& additionLastBit = additionResult[addition.noqbs() - 1];
        if (additionLastBit.value() != cSuperposition)
            additionLastBit.value(cSuperposition);
        static_cast<Qfunction&>(*this) = addition, Qbit::_0 == additionLastBit;
    }
    else if(pOutOp == nullptr)
    {
        Qwhole& out = *static_pointer_cast<Qwhole>(pOut);
        Qexpr<Qwhole> in(pInOp);
        Qassign<Qwhole> addition = out = aux + in;
        Qwhole& additionResult = *static_pointer_cast<Qwhole>(addition.assignee());
        Qbit& additionLastBit = additionResult[addition.noqbs() - 1];
        if (additionLastBit.value() != cSuperposition)
            additionLastBit.value(cSuperposition);
        static_cast<Qfunction&>(*this) = addition, Qbit::_0 == additionLastBit;
    }
    else if(pInOp == nullptr)
    {
        Qexpr<Qwhole> out(pOutOp);
        Qwhole& in = *static_pointer_cast<Qwhole>(pIn);
        Qexpr<Qwhole> compare = aux + in;
        Qcell::Sp pOutCell = as_const(*pOutOp)[pOutOp->noqbs() - 1];
        QcellOp::Sp pOutCellOp = dynamic_pointer_cast<QcellOp>(pOutCell);
        Qbit& outOpOut = *dynamic_pointer_cast<Qbit>(pOutCellOp->Qop::output());
        static_cast<Qfunction&>(*this) = out == compare, Qbit::_0 == outOpOut;
    }
    else
    {
        Qexpr<Qwhole> out(pOutOp);
        Qexpr<Qwhole> in(pInOp);
        Qexpr<Qwhole> compare = aux + in;
        Qcell::Sp pOutCell = as_const(*pOutOp)[pOutOp->noqbs() - 1];
        QcellOp::Sp pOutCellOp = dynamic_pointer_cast<QcellOp>(pOutCell);
        Qbit& outOpOut = *dynamic_pointer_cast<Qbit>(pOutCellOp->Qop::output());
        static_cast<Qfunction&>(*this) = out == compare, Qbit::_0 == outOpOut;
    }
}
REVIEW_END */
