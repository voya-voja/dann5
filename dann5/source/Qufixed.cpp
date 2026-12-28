// REVIEW_START: fixed-point quantum types
// Qufixed, the quantum unsigned fixed-point number. See Qufixed.h.
#include <Qufixed.h>
#include <Qbit.h>

#include <cmath>
#include <stdexcept>

using namespace dann5;
using dann5::fixedpoint::bitLength;
using dann5::fixedpoint::bitName;
using dann5::fixedpoint::minimalFraction;
using dann5::fixedpoint::droppedFraction;

/*** Qufixed ***/

Qdef::Sp Qufixed::Output(const string& id, size_t fraction)
{
    Qufixed::Sp pOut(new Qufixed(id));
    pOut->mFraction = fraction;
    return pOut;
}

Qufixed::Qufixed(size_t integer, size_t fraction, const string& id)
    : Qwhole(integer + fraction, id), mFraction(fraction),
      mShownInteger(integer), mShownFraction(fraction)
{
    Qufixed::id(id);
}

Qufixed::Qufixed(const string& id, double value)
    : Qufixed(id, value, minimalFraction("Qufixed", id, value, cMaxExactFraction))
{
}

Qufixed::Qufixed(const string& id, double value, size_t fraction)
    : Qwhole(id), mFraction(fraction), mShownFraction(fraction)
{
    if (value < 0 || !std::isfinite(value))
        throw invalid_argument("Error@Qufixed: " + id
                               + " has to be a non-negative number");
    unsigned long long scaled = (unsigned long long)llround(ldexp(value, int(fraction)));
    size_t integer = max<size_t>(1, fraction < 64 ? bitLength(scaled >> fraction) : 0);
    if (integer + fraction > 64)
        throw invalid_argument("Error@Qufixed: " + id + " needs more than 64 Q bits");
    mShownInteger = integer;
    Qcells& bits = cells();
    bits.clear();
    for (size_t at = 0; at < integer + fraction; at++)
        bits.push_back(Qcell::Sp(new Qbit(bitName(id, at, fraction),
                                          Qvalue((scaled >> at) & 1))));
}

Qufixed::Qufixed(const Qwhole& whole)
    : Qwhole(whole), mFraction(0),
      mShownInteger(whole.printedWidth()), mShownFraction(0)
{
}

Qufixed::Qufixed(const string& id, const Qcells& value, size_t fraction,
                 size_t shownInteger, size_t shownFraction)
    : Qwhole(id), mFraction(fraction),
      mShownInteger(shownInteger), mShownFraction(shownFraction)
{
    cells(value);
}

Qufixed::Qufixed(const Qufixed& right)
    : Qwhole(right), mFraction(right.mFraction),
      mShownInteger(right.mShownInteger), mShownFraction(right.mShownFraction)
{
}

size_t Qufixed::shownInteger() const
{
    if (!PrintAsDefined() || (mShownInteger == 0 && mShownFraction == 0))
        return noqbs() > mFraction ? noqbs() - mFraction : 0;
    return mShownInteger;
}

size_t Qufixed::shownFraction() const
{
    if (!PrintAsDefined() || (mShownInteger == 0 && mShownFraction == 0))
        return mFraction;
    return mShownFraction;
}

Qufixed::operator double() const
{
    if (any(cSuperposition) || noqbs() == 0)
        return nan("");
    unsigned long long scaled = 0;
    const Qcells& bits = cells();
    for (size_t at = 0; at < bits.size() && at < 64; at++)
        scaled |= (unsigned long long)(bits[at]->value()) << at;
    return ldexp(double(scaled), -int(mFraction));
}

double Qufixed::solutionReal(size_t atEvltn) const
{
    unsigned long long scaled = 0;
    const Qcells& bits = cells();
    for (size_t at = 0; at < bits.size() && at < 64; at++)
        scaled |= (unsigned long long)(bits[at]->solutionValue(atEvltn)) << at;
    return ldexp(double(scaled), -int(mFraction));
}

vector<double> Qufixed::reals() const
{
    vector<double> values;
    if (noqbs() == 0) return values;
    size_t noSolutions = cells()[0]->solutions().size();
    for (size_t at = 0; at < noSolutions; at++)
        values.push_back(solutionReal(at));
    return values;
}

Qcell::Sp Qufixed::create(Qvalue value, size_t atLevel) const
{
    return Qcell::Sp(new Qbit(bitName(Qdef::id(), atLevel, mFraction), value));
}

void Qufixed::id(const string& id)
{
    Qdef::id(id);
    Qcells& bits = cells();
    for (size_t at = 0; at < bits.size(); at++)
        bits[at]->id(bitName(id, at, mFraction));
}

string Qufixed::toString(bool decomposed, size_t forBit) const
{
    if (decomposed) return Qnary::toString(decomposed, forBit);
    string value = Qnary::cUnknownSign;
    if (noqbs() == 0)
        value = "0";
    else if (!any())
    {
        unsigned long long scaled = 0;
        const Qcells& bits = cells();
        for (size_t at = 0; at < bits.size() && at < 64; at++)
            scaled |= (unsigned long long)(bits[at]->value()) << at;
        value = fixedpoint::decimal(scaled, mFraction, false);
    }
    return Qdef::toString(decomposed) + "\\" + to_string(shownInteger()) + "."
        + to_string(shownFraction()) + "q:" + value + "\\";
}

string Qufixed::solution(size_t atEvltn) const
{
    unsigned long long scaled = 0;
    const Qcells& bits = cells();
    for (size_t at = 0; at < bits.size() && at < 64; at++)
        scaled |= (unsigned long long)(bits[at]->solutionValue(atEvltn)) << at;
    if (!solved(atEvltn))   // a value the solver didn't return (bug 9)
        return Qdef::toString() + "\\" + to_string(shownInteger()) + "."
            + to_string(shownFraction()) + "b:" + Qnary::cUnknownSign + "\\";
    return Qdef::toString() + "\\" + to_string(shownInteger()) + "."
        + to_string(shownFraction()) + "b:" + fixedpoint::decimal(scaled, mFraction, false)
        + "\\";
}

Qassign<Qufixed> Qufixed::operator=(const Qufixed& right) const
{
    if (right.fraction() > mFraction)
        throw invalid_argument(droppedFraction("Qufixed", Qdef::id(),
                                               right.fraction(), mFraction));
    Qexpr<Qufixed> expr(fixedpoint::comparison(QnaryEq::cMark(),
                    fixedpoint::operand(*this), fixedpoint::operand(right)));
    return Qassign<Qufixed>(*this, expr);
}

Qassign<Qufixed> Qufixed::operator=(const Qexpr<Qufixed>& right) const
{
    // REVIEW_START: precision of fixed-point results (Voya, 28 Dec 07:58)
    // An assigned quotient uses the assignee's fraction Q bits: the division
    // is rebuilt with them
    const fixedpoint::Division* pDivision =
        dynamic_cast<const fixedpoint::Division*>(right.root().get());
    if (pDivision != nullptr && fixedpoint::fractionOf(right) != mFraction)
        return *this = Qexpr<Qufixed>(fixedpoint::division(pDivision->left(),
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
                                              fraction, false);
        return Qassign<Qufixed>(*static_pointer_cast<Qufixed>(pAligned), right);
    }
    // REVIEW_END
    if (fraction > mFraction)
        throw invalid_argument(droppedFraction("Qufixed", Qdef::id(),
                                               fraction, mFraction));
    if (fraction == mFraction)
        return Qassign<Qufixed>(*this, right);
    Qexpr<Qufixed> scaled(dynamic_pointer_cast<Qop>(
            fixedpoint::align(fixedpoint::operand(right), mFraction, false)));
    return Qassign<Qufixed>(*this, scaled);
}

Qassign<Qufixed> Qufixed::operator=(const Qwhole& right) const
{
    return *this = Qufixed(right);
}

Qassign<Qufixed> Qufixed::operator=(const Qexpr<Qwhole>& right) const
{
    return *this = Qexpr<Qufixed>(right.root());
}
// REVIEW_END
