// REVIEW_START: fixed-point quantum types
// Qfixed, the quantum signed fixed-point number. See Qfixed.h.
#include <Qfixed.h>
#include <Qbit.h>

#include <cmath>
#include <stdexcept>

using namespace dann5;
using dann5::fixedpoint::bitLength;
using dann5::fixedpoint::bitName;
using dann5::fixedpoint::minimalFraction;
using dann5::fixedpoint::droppedFraction;

/*** Qfixed ***/

namespace
{
    // The two's complement value of Q bits, with the top one as the sign
    template<class ValueAt>
    long long signedValue(size_t size, ValueAt valueAt)
    {
        unsigned long long bits = 0;
        for (size_t at = 0; at < size && at < 64; at++)
            bits |= (unsigned long long)(valueAt(at)) << at;
        if (size > 0 && size < 64 && valueAt(size - 1) == 1)
            bits |= ~0ull << size;
        return (long long)bits;
    }
}

Qdef::Sp Qfixed::Output(const string& id, size_t fraction)
{
    Qfixed::Sp pOut(new Qfixed(id));
    pOut->mFraction = fraction;
    return pOut;
}

Qfixed::Qfixed(size_t integer, size_t fraction, const string& id)
    : Qint(integer + fraction, id), mFraction(fraction),
      mShownInteger(integer + 1), mShownFraction(fraction)
{
    Qfixed::id(id);
}

Qfixed::Qfixed(const string& id, double value)
    : Qfixed(id, value, minimalFraction("Qfixed", id, value, cMaxExactFraction))
{
}

Qfixed::Qfixed(const string& id, double value, size_t fraction)
    : Qint(id), mFraction(fraction), mShownFraction(fraction)
{
    if (!std::isfinite(value))
        throw invalid_argument("Error@Qfixed: " + id + " is not a number");
    long long scaled = llround(ldexp(value, int(fraction)));
    // the fewest Q bits of the two's complement value, sign included
    size_t width = (scaled >= 0 ? bitLength((unsigned long long)scaled)
                                : bitLength(~(unsigned long long)scaled)) + 1;
    width = max(width, fraction + 1);
    if (width > 64)
        throw invalid_argument("Error@Qfixed: " + id + " needs more than 64 Q bits");
    mShownInteger = width - fraction;
    Qcells& bits = cells();
    bits.clear();
    for (size_t at = 0; at < width; at++)
        bits.push_back(Qcell::Sp(new Qbit(bitName(id, at, fraction),
                        Qvalue(((unsigned long long)scaled >> at) & 1))));
}

Qfixed::Qfixed(const Qint& integer)
    : Qint(integer), mFraction(0),
      mShownInteger(integer.printedWidth()), mShownFraction(0)
{
}

Qfixed::Qfixed(const string& id, const Qcells& value, size_t fraction,
               size_t shownInteger, size_t shownFraction)
    : Qint(id), mFraction(fraction),
      mShownInteger(shownInteger), mShownFraction(shownFraction)
{
    cells(value);
}

Qfixed::Qfixed(const Qfixed& right)
    : Qint(right), mFraction(right.mFraction),
      mShownInteger(right.mShownInteger), mShownFraction(right.mShownFraction)
{
}

size_t Qfixed::shownInteger() const
{
    if (!PrintAsDefined() || (mShownInteger == 0 && mShownFraction == 0))
        return noqbs() > mFraction ? noqbs() - mFraction : 0;
    return mShownInteger;
}

size_t Qfixed::shownFraction() const
{
    if (!PrintAsDefined() || (mShownInteger == 0 && mShownFraction == 0))
        return mFraction;
    return mShownFraction;
}

Qfixed::operator double() const
{
    if (any(cSuperposition) || noqbs() == 0)
        return nan("");
    const Qcells& bits = cells();
    long long scaled = signedValue(bits.size(),
                            [&bits](size_t at) { return bits[at]->value(); });
    return ldexp(double(scaled), -int(mFraction));
}

double Qfixed::solutionReal(size_t atEvltn) const
{
    const Qcells& bits = cells();
    long long scaled = signedValue(bits.size(), [&bits, atEvltn](size_t at)
                                    { return bits[at]->solutionValue(atEvltn); });
    return ldexp(double(scaled), -int(mFraction));
}

vector<double> Qfixed::reals() const
{
    vector<double> values;
    if (noqbs() == 0) return values;
    size_t noSolutions = cells()[0]->solutions().size();
    for (size_t at = 0; at < noSolutions; at++)
        values.push_back(solutionReal(at));
    return values;
}

Qcell::Sp Qfixed::create(Qvalue value, size_t atLevel) const
{
    return Qcell::Sp(new Qbit(bitName(Qdef::id(), atLevel, mFraction), value));
}

void Qfixed::id(const string& id)
{
    Qdef::id(id);
    Qcells& bits = cells();
    for (size_t at = 0; at < bits.size(); at++)
        bits[at]->id(bitName(id, at, mFraction));
}

string Qfixed::toString(bool decomposed, size_t forBit) const
{
    if (decomposed) return Qnary::toString(decomposed, forBit);
    string value = Qnary::cUnknownSign;
    if (noqbs() == 0)
        value = "0";
    else if (!any())
    {
        const Qcells& bits = cells();
        value = fixedpoint::decimal(signedValue(bits.size(),
                    [&bits](size_t at) { return bits[at]->value(); }), mFraction);
    }
    return Qdef::toString(decomposed) + "\\" + to_string(shownInteger()) + "."
        + to_string(shownFraction()) + "q:" + value + "\\";
}

string Qfixed::solution(size_t atEvltn) const
{
    const Qcells& bits = cells();
    long long scaled = signedValue(bits.size(), [&bits, atEvltn](size_t at)
                                    { return bits[at]->solutionValue(atEvltn); });
    if (!solved(atEvltn))   // a value the solver didn't return (bug 9)
        return Qdef::toString() + "\\" + to_string(shownInteger()) + "."
            + to_string(shownFraction()) + "b:" + Qnary::cUnknownSign + "\\";
    return Qdef::toString() + "\\" + to_string(shownInteger()) + "."
        + to_string(shownFraction()) + "b:" + fixedpoint::decimal(scaled, mFraction)
        + "\\";
}

Qassign<Qfixed> Qfixed::operator=(const Qfixed& right) const
{
    if (right.fraction() > mFraction)
        throw invalid_argument(droppedFraction("Qfixed", Qdef::id(),
                                               right.fraction(), mFraction));
    Qexpr<Qfixed> expr(fixedpoint::comparison(QnaryEq::cMark(),
                    fixedpoint::operand(*this), fixedpoint::operand(right)));
    return Qassign<Qfixed>(*this, expr);
}

Qassign<Qfixed> Qfixed::operator=(const Qexpr<Qfixed>& right) const
{
    // REVIEW_START: precision of fixed-point results (Voya, 28 Dec 07:58)
    // An assigned quotient uses the assignee's fraction Q bits: the division
    // is rebuilt with them
    const fixedpoint::Division* pDivision =
        dynamic_cast<const fixedpoint::Division*>(right.root().get());
    if (pDivision != nullptr && fixedpoint::fractionOf(right) != mFraction)
        return *this = Qexpr<Qfixed>(fixedpoint::division(pDivision->left(),
                                            pDivision->right(), mFraction));
    // REVIEW_END
    size_t fraction = fixedpoint::fractionOf(right);
    // REVIEW_START: precision of fixed-point results (Voya, 28 Dec 07:53)
    // Q bits known to be 0 (e.g. below a truncation's precision) are not
    // dropped values: the assignee gets 0 Q bits below its binary point
    if (fraction > mFraction
        && fixedpoint::lowBitsZero(right, fraction - mFraction))
    {
        Qdef::Sp pAligned = fixedpoint::align(fixedpoint::operand(*this),
                                              fraction, true);
        return Qassign<Qfixed>(*static_pointer_cast<Qfixed>(pAligned), right);
    }
    // REVIEW_END
    if (fraction > mFraction)
        throw invalid_argument(droppedFraction("Qfixed", Qdef::id(),
                                               fraction, mFraction));
    if (fraction == mFraction)
        return Qassign<Qfixed>(*this, right);
    Qexpr<Qfixed> scaled(dynamic_pointer_cast<Qop>(
            fixedpoint::align(fixedpoint::operand(right), mFraction, true)));
    return Qassign<Qfixed>(*this, scaled);
}

Qassign<Qfixed> Qfixed::operator=(const Qint& right) const
{
    return *this = Qfixed(right);
}

Qassign<Qfixed> Qfixed::operator=(const Qexpr<Qint>& right) const
{
    return *this = Qexpr<Qfixed>(right.root());
}

Qassign<Qfixed> Qfixed::operator=(const Qufixed& right) const
{
    if (right.fraction() > mFraction)
        throw invalid_argument(droppedFraction("Qfixed", Qdef::id(),
                                               right.fraction(), mFraction));
    Qexpr<Qfixed> expr(fixedpoint::comparison(QnaryEq::cMark(),
                    fixedpoint::operand(*this), fixedpoint::operand(right)));
    return Qassign<Qfixed>(*this, expr);
}

Qassign<Qfixed> Qfixed::operator=(const Qwhole& right) const
{
    return *this = Qufixed(right);
}
// REVIEW_END
