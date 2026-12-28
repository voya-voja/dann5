// REVIEW_START: fixed-point quantum types
// The fixed-point operations of Qufixed and Qfixed: aligning binary points,
// creating operations, and the helpers both types share. See Qfixedpoint.h.
#include <Qfixedpoint.h>
#include <Qbit.h>
#include <Qadd.h>
#include <Qmultiply.h>
#include <QderivedOps.h>
#include <Factory.h>

#include <cmath>
#include <stdexcept>

using namespace dann5;

/*** Fixed-point operations ***/

namespace dann5 { namespace fixedpoint {
    size_t bitLength(unsigned long long n)
    {
        size_t length = 0;
        while (n != 0) { length++; n >>= 1; }
        return length;
    }

    // The fewest fraction Q bits holding 'value' exactly, false if more
    // than 'maxFraction' are needed
    bool exactFraction(double value, size_t maxFraction, size_t& fraction)
    {
        for (fraction = 0; fraction <= maxFraction; fraction++)
        {
            double scaled = ldexp(value, int(fraction));
            if (scaled == floor(scaled)) return true;
        }
        return false;
    }

    string invalidValue(const string& type, const string& id, double value);

    // The fewest fraction Q bits holding a known value exactly; throws
    // invalid_argument if binary can't hold it exactly, e.g. 2.3
    size_t minimalFraction(const string& type, const string& id, double value,
                           size_t maxFraction)
    {
        size_t fraction = 0;
        if (!std::isfinite(value) || !exactFraction(value, maxFraction, fraction))
            throw invalid_argument(invalidValue(type, id, value));
        return fraction;
    }

    // e.g. x with 2 fraction Q bits: level 0 is x-2, level 2 is x0
    string bitName(const string& id, size_t atLevel, size_t fraction)
    {
        return id + to_string((long long)atLevel - (long long)fraction);
    }

    // The exact decimal string of 'magnitude' / 2^fraction
    string decimal(unsigned long long magnitude, size_t fraction, bool negative)
    {
        string sign = (negative && magnitude != 0) ? "-" : "";
        if (fraction > 60)
        {   // more fraction digits than the exact method below can hold
            char buffer[64];
            snprintf(buffer, sizeof(buffer), "%.17g",
                        ldexp(double(magnitude), -int(fraction)));
            return sign + buffer;
        }
        unsigned long long mask = (fraction == 0) ? 0 : ((1ull << fraction) - 1);
        unsigned long long integer = (fraction == 0) ? magnitude : (magnitude >> fraction);
        unsigned long long rest = magnitude & mask;
        string text = sign + to_string(integer);
        if (rest != 0)
        {
            text += ".";
            for (size_t at = 0; at < fraction && rest != 0; at++)
            {
                rest *= 10;
                text += char('0' + (rest >> fraction));
                rest &= mask;
            }
        }
        return text;
    }

    string invalidValue(const string& type, const string& id, double value)
    {
        char number[32];
        snprintf(number, sizeof(number), "%g", value);
        return "Error@" + type + ": " + id + " = " + number
            + " is not exact in binary; give the fraction Q bits, e.g. "
            + type + "(\"" + id + "\", " + number + ", 4)";
    }

    string droppedFraction(const string& type, const string& id,
                           size_t from, size_t to)
    {
        return "Error@" + type + ": assigning a value with " + to_string(from)
            + " fraction Q bits to " + id + " with " + to_string(to)
            + " would drop fraction Q bits; to keep " + to_string(to)
            + " of them, use " + id + ".truncating() = ... or " + id
            + ".rounding() = ...";
    }


Operand operand(const Qufixed& value)
{
    return Operand{ value.clone(), value.fraction(), false, false };
}

Operand operand(const Qfixed& value)
{
    return Operand{ value.clone(), value.fraction(), true, false };
}

Operand operand(const Qwhole& value)
{
    return Operand{ Qufixed(value).clone(), 0, false, false };
}

Operand operand(const Qint& value)
{
    return Operand{ Qfixed(value).clone(), 0, true, false };
}

Operand operand(const Qexpr<Qufixed>& expr)
{
    return Operand{ expr.rootDef()->clone(), fractionOf(expr), false, true };
}

Operand operand(const Qexpr<Qfixed>& expr)
{
    return Operand{ expr.rootDef()->clone(), fractionOf(expr), true, true };
}

Operand operand(const Qexpr<Qwhole>& expr)
{
    return Operand{ expr.rootDef()->clone(), 0, false, true };
}

Operand operand(const Qexpr<Qint>& expr)
{
    return Operand{ expr.rootDef()->clone(), 0, true, true };
}

size_t fractionOf(const Qexpression& expr)
{
    Qop::Sp pRoot = expr.root();
    if (pRoot == nullptr) return 0;
    Qdef::Sp pOut = pRoot->Qop::output();
    Qufixed::Sp pUnsigned = dynamic_pointer_cast<Qufixed>(pOut);
    if (pUnsigned != nullptr) return pUnsigned->fraction();
    Qfixed::Sp pSigned = dynamic_pointer_cast<Qfixed>(pOut);
    if (pSigned != nullptr) return pSigned->fraction();
    return 0;
}

Qdef::Sp align(const Operand& op, size_t toFraction, bool toSigned)
{
    if (toFraction < op.fraction)
        throw logic_error("Error@fixedpoint::align: can't remove fraction Q bits");
    size_t shift = toFraction - op.fraction;
    bool addSign = toSigned && !op.isSigned;
    if (shift == 0 && !addSign)
        return op.def;
    if (op.isExpr)
    {
        if (addSign)
            throw logic_error("Error@fixedpoint: an unsigned expression can't be "
                "an operand of a signed operation; assign it to a Qufixed variable "
                "first, or use a signed variable in it");
        // multiply the expression's result by 2^shift
        unsigned long long scale = 1ull << shift;
        string scaleId = "_" + to_string(scale);
        Qop::Sp pOp;
        Qdef::Sp pScale, pOut;
        if (toSigned)
        {
            pOp = Qop::Sp(new QmultiplyQints());
            pScale = Qint(scaleId, (long long)scale).clone();
            pOut = Qfixed::Output(pOp->createOutId(), toFraction);
        }
        else
        {
            pOp = Qop::Sp(new Qmultiply());
            pScale = Qwhole(scaleId, scale).clone();
            pOut = Qufixed::Output(pOp->createOutId(), toFraction);
        }
        pOp->operands(pOut, { op.def, pScale });
        return dynamic_pointer_cast<Qdef>(pOp);
    }
    // a variable: 0 Q bits below its binary point, a 0 sign Q bit on top
    Qnary::Sp pNary = dynamic_pointer_cast<Qnary>(op.def);
    string id = pNary->id();
    Qcells source = as_const(*pNary);
    Qcells aligned;
    for (size_t at = 0; at < shift; at++)
        aligned.push_back(Qcell::Sp(new Qbit(bitName(id, at, toFraction), 0)));
    for (auto pCell : source)
        aligned.push_back(static_pointer_cast<Qcell>(pCell->clone()));
    if (addSign)
        aligned.push_back(Qcell::Sp(new Qbit(bitName(id, source.size(),
                                                        op.fraction), 0)));
    size_t shownInteger = 0, shownFraction = op.fraction;
    Qufixed::Sp pUnsigned = dynamic_pointer_cast<Qufixed>(op.def);
    Qfixed::Sp pSigned = dynamic_pointer_cast<Qfixed>(op.def);
    if (pUnsigned != nullptr)
    {
        shownInteger = pUnsigned->shownInteger();
        shownFraction = pUnsigned->shownFraction();
    }
    else if (pSigned != nullptr)
    {
        shownInteger = pSigned->shownInteger();
        shownFraction = pSigned->shownFraction();
    }
    if (toSigned)
        return Qfixed(id, aligned, toFraction, shownInteger, shownFraction).clone();
    return Qufixed(id, aligned, toFraction, shownInteger, shownFraction).clone();
}

// REVIEW_START: precision of fixed-point results (Voya, 28 Dec)
namespace
{
    // A division that remembers its operands (see fixedpoint::Division)
    template<class Base>
    class RememberedDivision : public Base, public Division
    {
    public:
        RememberedDivision(const Operand& left, const Operand& right) : Base()
        {
            mLeft = left;
            mRight = right;
        };
        RememberedDivision(const RememberedDivision& right)
            : Base(right), Division(right) {};
        virtual Qdef::Sp clone() const
            { return Qdef::Sp(new RememberedDivision(*this)); };
    };

    // The Q cells of an operand's value: an operation's result or a variable
    Qcells valueCells(const Qdef::Sp& pDef)
    {
        Qdef::Sp pValue = pDef;
        Qop::Sp pOp = dynamic_pointer_cast<Qop>(pDef);
        if (pOp != nullptr && pOp->Qop::output() != nullptr)
            pValue = pOp->Qop::output();
        Qnary::Sp pNary = dynamic_pointer_cast<Qnary>(pValue);
        if (pNary == nullptr) return Qcells();
        return as_const(*pNary);
    }

    // A truncation (rounding) that prints as truncate(value, fraction) or
    // round(value, fraction); decomposed, as the subtraction it is
    template<class Base>
    class Truncation : public Base
    {
    public:
        Truncation(const Qdef::Sp& pValue, size_t fraction, bool rounding)
            : Base(), mpValue(pValue), mFraction(fraction), mRounding(rounding) {};
        Truncation(const Truncation& right)
            : Base(right), mpValue(right.mpValue), mFraction(right.mFraction),
              mRounding(right.mRounding) {};
        virtual Qdef::Sp clone() const
            { return Qdef::Sp(new Truncation(*this)); };
        virtual string toString(bool decomposed = false,
                                size_t forBit = cAllBits) const
        {
            if (decomposed) return Base::toString(decomposed, forBit);
            return string(mRounding ? "round(" : "truncate(")
                + mpValue->toString() + ", " + to_string(mFraction) + ")";
        };
    private:
        Qdef::Sp mpValue;   // the value as written, before rounding
        size_t mFraction;
        bool mRounding;
    };

    // REVIEW_START: truncation ids reset with Qop::ResetIds
    // the names of a truncation's new variables are numbered by Qop::Id,
    // which Qop::ResetIds restarts, like the ids of operation outputs; this
    // counter was never reset, so the names depended on the tests run before
    // // a counter for the names of the new variables of truncations
    // size_t& truncationCount() { static size_t count = 0; return count; }
    // REVIEW_END
}

Qop::Sp division(const Operand& left, const Operand& right, size_t quotientFraction)
{
    bool isSigned = left.isSigned || right.isSigned;
    size_t leftFraction = max(left.fraction, right.fraction + quotientFraction);
    size_t rightFraction = leftFraction - quotientFraction;
    Qop::Sp pOp = isSigned
        ? Qop::Sp(new RememberedDivision<QdivideQints>(left, right))
        : Qop::Sp(new RememberedDivision<Qdivide>(left, right));
    Qdef::Sp pLeft = align(left, leftFraction, isSigned);
    Qdef::Sp pRight = align(right, rightFraction, isSigned);
    Qdef::Sp pOut = isSigned ? Qfixed::Output(pOp->createOutId(), quotientFraction)
                             : Qufixed::Output(pOp->createOutId(), quotientFraction);
    pOp->operands(pOut, { pLeft, pRight });
    return pOp;
}

Qop::Sp truncation(const Operand& value, size_t fraction, bool rounding)
{
    Operand v = value;
    Qdef::Sp pWritten = value.def;
    if (fraction >= v.fraction)
    {   // nothing to drop: the value itself
        Qop::Sp pOp = dynamic_pointer_cast<Qop>(v.def);
        if (v.isExpr && pOp != nullptr) return pOp;
        return comparison(QnaryEq::cMark(), v, v);
    }
    if (rounding)
    {   // round half up: add 2^-(fraction + 1), then truncate
        Qufixed half("_half" + to_string(fraction + 1),
                     ldexp(1.0, -int(fraction + 1)), fraction + 1);
        Qop::Sp pSum = arithmetic(Qadd::cMark(), v, operand(half));
        v = Operand{ dynamic_pointer_cast<Qdef>(pSum), v.fraction, v.isSigned, true };
    }
    size_t dropped = v.fraction - fraction;
    // REVIEW_START: truncation ids reset with Qop::ResetIds
    // size_t at = truncationCount()++;
    // string id = "_trunc" + to_string(at), restId = "_rest" + to_string(at);
    string at = Qop::Id("_trunc");
    string id = "_trunc" + at, restId = "_rest" + at;
    // REVIEW_END
    // the truncated value: the Q bits below 2^-fraction are known 0; a signed
    // one gets a Q bit more, as rounding down can go below the value's range
    size_t width = valueCells(v.def).size() + (v.isSigned ? 1 : 0);
    Qcells cells, restCells;
    for (size_t level = 0; level < width; level++)
        cells.push_back(Qcell::Sp(new Qbit(bitName(id, level, v.fraction),
                                level < dropped ? Qvalue(0) : cSuperposition)));
    for (size_t level = 0; level < dropped; level++)
        restCells.push_back(Qcell::Sp(new Qbit(bitName(restId, level, v.fraction))));
    size_t shownInteger = width > v.fraction ? width - v.fraction : 0;
    Qdef::Sp pOut = v.isSigned
        ? Qfixed(id, cells, v.fraction, shownInteger, fraction).clone()
        : Qufixed(id, cells, v.fraction, shownInteger, fraction).clone();
    // the rest: 0 <= rest < 2^-fraction, unsigned
    Qufixed rest(restId, restCells, v.fraction, 0, v.fraction);
    Qdef::Sp pRest = align(operand(rest), v.fraction, v.isSigned);
    // value - rest = truncated means value == truncated + rest
    Qop::Sp pOp = v.isSigned
        ? Qop::Sp(new Truncation<QsubtractQints>(pWritten, fraction, rounding))
        : Qop::Sp(new Truncation<Qsubtract>(pWritten, fraction, rounding));
    pOp->operands(pOut, { v.def, pRest });
    return pOp;
}

bool lowBitsZero(const Qexpression& expr, size_t count)
{
    Qop::Sp pRoot = expr.root();
    if (pRoot == nullptr) return false;
    Qcells cells = valueCells(dynamic_pointer_cast<Qdef>(pRoot));
    if (cells.size() < count) return false;
    for (size_t at = 0; at < count; at++)
        if (cells[at]->value() != 0) return false;
    return true;
}
// REVIEW_END

Qop::Sp arithmetic(const string& mark, const Operand& left, const Operand& right)
{
    bool isSigned = left.isSigned || right.isSigned;
    size_t finer = max(left.fraction, right.fraction);
    size_t leftFraction = finer, rightFraction = finer, outFraction = finer;
    Qop::Sp pOp;
    if (mark == Qadd::cMark())
        pOp = isSigned ? Qop::Sp(new QaddQints()) : Qop::Sp(new Qadd());
    else if (mark == Qsubtract::cMark())
        pOp = isSigned ? Qop::Sp(new QsubtractQints()) : Qop::Sp(new Qsubtract());
    else if (mark == Qmultiply::cMark())
    {   // exact: f1 + f2 fraction Q bits, no alignment
        pOp = isSigned ? Qop::Sp(new QmultiplyQints()) : Qop::Sp(new Qmultiply());
        leftFraction = left.fraction;
        rightFraction = right.fraction;
        outFraction = left.fraction + right.fraction;
    }
    else if (mark == Qdivide::cMark())
        // REVIEW: a quotient without an assignee gets the finer fraction of
        // the operands; an assignment rebuilds it with the assignee's
        return division(left, right, finer);
    else
        throw invalid_argument("Error@fixedpoint::arithmetic: unknown operation " + mark);
    Qdef::Sp pLeft = align(left, leftFraction, isSigned);
    Qdef::Sp pRight = align(right, rightFraction, isSigned);
    Qdef::Sp pOut = isSigned ? Qfixed::Output(pOp->createOutId(), outFraction)
                             : Qufixed::Output(pOp->createOutId(), outFraction);
    pOp->operands(pOut, { pLeft, pRight });
    return pOp;
}

Qop::Sp comparison(const string& mark, const Operand& left, const Operand& right)
{
    bool isSigned = left.isSigned || right.isSigned;
    size_t finer = max(left.fraction, right.fraction);
    Qdef::Sp pLeft = align(left, finer, isSigned);
    Qdef::Sp pRight = align(right, finer, isSigned);
    QnaryOp::Sp pOp = Factory<string, QnaryOp>::Instance().create(mark);
    pOp->operands(pLeft, { pRight });
    return pOp;
}

string decimal(long long integer, size_t fraction)
{
    bool negative = integer < 0;
    unsigned long long magnitude = negative ? 0ull - (unsigned long long)integer
                                            : (unsigned long long)integer;
    return decimal(magnitude, fraction, negative);
}

} } // namespace dann5::fixedpoint
// REVIEW_END
