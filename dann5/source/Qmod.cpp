//
//  Qmod.cpp
//  d5
//
//  Created by Nebojsa Vojinovic on 2024-08-10.
//

#include <Qmod.h>
#include <Qwhole.h>
#include <Qexpr.h>
#include <Qassign.h>

using namespace dann5;

// REVIEW_START: hybrid optimization of modulo size
// Helpers used by QwholeMod::refresh() to keep the modulo QUBO as small as
// possible:
//  - factorSize() sizes the factor (quotient) by the values of number and
//    divisor when they are known, otherwise by the number's width, and
//  - pinOverflow() fixes the bits the assignment adds above the number's
//    width to 0, so they are not free variables (nodes) of the QUBO.
namespace
{
    // Returns the number of bits needed to represent the value, 0 for 0
    size_t bitLength(unsigned long long value)
    {
        size_t length = 0;
        while (value != 0)
        {
            length++;
            value >>= 1;
        }
        return length;
    }

    // Returns true and sets the value, when the definition is a Q whole with
    // a deterministic value that fits into 63 bits. Returns false for
    // unknown (superposition) Q wholes and quantum operations (expressions).
    bool knownValue(const Qdef::Sp& pDef, unsigned long long& value)
    {
        Qwhole::Sp pWhole = dynamic_pointer_cast<Qwhole>(pDef);
        if (pWhole == nullptr || pWhole->noqbs() == 0 || pWhole->noqbs() > 63
            || pWhole->any())
            return false;
        const Qwhole& whole = *pWhole;
        value = whole;  // const unsigned long long conversion operator
        return true;
    }

    // Returns the number of Q bits the factor needs in
    //      number = remainder + factor * divisor
    // The factor is the largest when the number is the largest and the
    // divisor the smallest:
    //  - the largest number is its value when known, otherwise the largest
    //    value of its width, i.e. 2^width - 1,
    //  - the smallest divisor is its value when known (and not 0), otherwise
    //    1, as for any divisor 1 the factor is equal to the number.
    // E.g. for 4-qbit number: unknown divisor needs a 4-qbit factor (15 / 1),
    // divisor 3 needs a 3-qbit factor (15 / 3 = 5), divisor 8 needs 1 qbit.
    size_t factorSize(const Qdef::Sp& pNumber, const Qdef::Sp& pDivisor)
    {
        size_t numberSize = pNumber->noqbs();
        // the bit arithmetic below is limited to 63-bit numbers
        if (numberSize == 0 || numberSize > 63)
            return numberSize > 0 ? numberSize : 1;
        unsigned long long maxNumber = (1ULL << numberSize) - 1;
        unsigned long long minDivisor = 1, value = 0;
        if (knownValue(pNumber, value))
            maxNumber = value;
        if (knownValue(pDivisor, value) && value > 0)
            minDivisor = value;
        size_t size = bitLength(maxNumber / minDivisor);
        // a Q whole needs at least 1 qbit, even when the factor can only be 0
        return size > 0 ? size : 1;
    }

    // The assignment 'number = remainder + factor * divisor' resizes (a copy
    // of) the number to the width of the expression, and the added bits are
    // left in superposition. The number can't be wider than its declared
    // width, so the added bits have to be 0. Fixing them to 0 removes them
    // from the QUBO as nodes, and stops solutions with a number larger than
    // its width allows, e.g. n >= 16 for a 4-qbit n.
    void pinOverflow(Qassign<Qwhole>& assignment, size_t numberSize)
    {
        // the assignee is the resized copy of the number used by assignment
        Qnary::Sp pAssignee = dynamic_pointer_cast<Qnary>(assignment.assignee());
        if (pAssignee == nullptr)
            return;
        for (size_t at = numberSize; at < pAssignee->noqbs(); at++)
            (*pAssignee)[at].value(0);
    }
};
// REVIEW_END

// REVIEW_START: an assigned modulo keeps the assignee's width
void QwholeMod::output(const Qdef::Sp& pOut, size_t forBit)
{
    // the assignee's declared width: bind() may have extended it with 0 Q
    // bits to the function's width, keeping its printed width
    Qnary::Sp pAssignee = dynamic_pointer_cast<Qnary>(pOut);
    Qdefs ins = Qop::inputs();
    if (forBit == cAllBits && pAssignee != nullptr && Qop::output() != nullptr
        && ins.size() == 2)
    {
        size_t width = pAssignee->printedWidth();
        if (width > 0 && width != mBuiltWidth && mOrigInputs.size() == 2)
        {   // build the modulo again with a remainder of the assignee's width,
            // from the inputs as they were before refresh() resized them
            mRemainderWidth = width;
            Qdefs fresh;
            for (auto pIn : mOrigInputs) fresh.push_back(pIn->clone());
            Qop::inputs() = fresh;
            clearLogic();
            refresh();
        }
    }
    Qfunction::output(pOut, forBit);
}
// REVIEW_END

string QwholeMod::toString(bool decomposed, size_t forBit) const
{
    if (decomposed) return Qfunction::toString(decomposed, forBit);
    Qdefs ins(Qop::inputs());
    string presentMod = ins[0]->toString() + " "
                        + id() + " " + ins[1]->toString();
    return presentMod;
}

void QwholeMod::refresh()
{
    // The modulo is defined as  number = out + factor * divisor, out < divisor.
    // The factor (quotient) can be as large as number / divisor, so it needs
    // as many Q bits as the number (dividend), not as the divisor. With the
    // divisor's width, e.g. 4-qbit n and 2-qbit d, the factor should be 4-qbit.
    Qwhole& out = *dynamic_pointer_cast<Qwhole>(Qop::output());
    Qdefs ins = Qop::inputs();
    // define aux variable
    // REVIEW_START: hybrid optimization of modulo size
    // size the factor by known values of number and divisor, if any
    // Qwhole factor(ins[0]->noqbs(), createOutId());
    Qwhole factor(factorSize(ins[0], ins[1]), createOutId());
    // REVIEW_END
    // REVIEW_START: an assigned modulo keeps the assignee's width
    // keep the inputs as they are before the logic below resizes them
    if (mOrigInputs.empty())
        for (auto pIn : ins) mOrigInputs.push_back(pIn->clone());
    mBuiltWidth = mRemainderWidth > 0 ? mRemainderWidth : ins[1]->noqbs();
    //out.resize(ins[1]->noqbs());
    out.resize(mBuiltWidth);
    // REVIEW_END

    Qfunction::refresh();

    // define modulo expression considering the argumens can be quantum
    // whole or quantum expressions
    QnaryOp::Sp pInOp0  = dynamic_pointer_cast<QnaryOp>(ins[0]),
                pInOp1  = dynamic_pointer_cast<QnaryOp>(ins[1]);
    if(pInOp0 == nullptr && pInOp1 == nullptr)
    {
        Qwhole& number = *static_pointer_cast<Qwhole>(ins[0]);
        Qwhole& divisor = *static_pointer_cast<Qwhole>(ins[1]);
        Qassign<Qwhole> modAssignment = number = out + factor * divisor;
        // REVIEW_START: hybrid optimization of modulo size
        // the bits above the number's width have to be 0
        pinOverflow(modAssignment, number.noqbs());
        // REVIEW_END
        Qexpr<Qwhole> compExpression = out < divisor;
        static_cast<Qfunction&>(*this) = modAssignment, compExpression;
    }
    else if(pInOp0 == nullptr)
    {
        Qwhole& number = *static_pointer_cast<Qwhole>(ins[0]);
        Qexpr<Qwhole> divisorXpr(pInOp1);
        Qassign<Qwhole> modAssignment = number = out + factor * divisorXpr;
        // REVIEW_START: hybrid optimization of modulo size
        // the bits above the number's width have to be 0
        pinOverflow(modAssignment, number.noqbs());
        // REVIEW_END
        static_cast<Qfunction&>(*this) = modAssignment, out < divisorXpr;
    }
    else if(pInOp1 == nullptr)
    {
        Qexpr<Qwhole> numberXpr(pInOp0);
        Qwhole& divisor = *static_pointer_cast<Qwhole>(ins[1]);
        Qexpr<Qwhole> modXpr = numberXpr == out + factor * divisor;
        static_cast<Qfunction&>(*this) = modXpr, out < divisor;
    }
    else
    {
        Qexpr<Qwhole> numberXpr(pInOp0);
        Qexpr<Qwhole> divisorXpr(pInOp1);
        Qexpr<Qwhole> modXpr = numberXpr == out + factor * divisorXpr;
        static_cast<Qfunction&>(*this) = modXpr, out < divisorXpr;
    }
}
