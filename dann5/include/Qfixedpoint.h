//
//  Qfixedpoint.h
//  d5
//
//  Created on 2026-12-28.
//
// REVIEW_START: fixed-point quantum types
// The operations of the fixed-point quantum types Qufixed and Qfixed (see
// Qufixed.h for the rules): aligning the binary points of operands, creating
// operations, and the operators. Qufixed.h and Qfixed.h include this file,
// so the operators are there wherever a fixed-point type is.
// REVIEW_END

#ifndef Qfixedpoint_h
#define Qfixedpoint_h
#pragma once

#include <Qufixed.h>
#include <Qfixed.h>
#include <QnaryOps.h>

#include <type_traits>

using namespace std;

namespace dann5 {
    // Fixed-point operations: aligning operands and creating operations
    namespace fixedpoint
    {
        // An operand of a fixed-point operation
        struct Operand
        {
            Qdef::Sp def;           // a copy of the variable or expression
            size_t fraction = 0;    // its fraction Q bits
            bool isSigned = false;  // Qfixed, Qint or their expressions
            bool isExpr = false;    // an expression (an operation's result)
        };

        Operand operand(const Qufixed& value);
        Operand operand(const Qfixed& value);
        Operand operand(const Qwhole& value);
        Operand operand(const Qint& value);
        Operand operand(const Qexpr<Qufixed>& expr);
        Operand operand(const Qexpr<Qfixed>& expr);
        Operand operand(const Qexpr<Qwhole>& expr);
        Operand operand(const Qexpr<Qint>& expr);

        // The fraction Q bits of an expression's result
        size_t fractionOf(const Qexpression& expr);

        // An operand with 'toFraction' fraction Q bits; a signed one if
        // 'toSigned'. A variable gets 0 Q bits below its binary point (and a
        // 0 sign Q bit, if unsigned); an expression is multiplied by 2^k.
        Qdef::Sp align(const Operand& op, size_t toFraction, bool toSigned);

        // The operation for 'mark' (+, -, *, /) on aligned operands
        Qop::Sp arithmetic(const string& mark, const Operand& left,
                                                const Operand& right);

        // The comparison for 'mark' (==, !=, <, <=, >, >=) on aligned
        // operands
        Qop::Sp comparison(const string& mark, const Operand& left,
                                                const Operand& right);

        // The decimal string of integer/2^fraction, exact, e.g. 11, 2 -> 2.75
        string decimal(long long integer, size_t fraction);

        // REVIEW_START: precision of fixed-point results (Voya, 28 Dec)
        // The division left / right = q with 'quotientFraction' fraction Q
        // bits: left == q * right, with left aligned to f_q + f_right (or
        // right aligned up when left has more fraction Q bits than that)
        Qop::Sp division(const Operand& left, const Operand& right,
                         size_t quotientFraction);

        // A division remembers its operands, so an assignment can rebuild
        // it with the assignee's fraction Q bits (an assigned quotient uses
        // the precision the programmer declared for it)
        class Division
        {
        public:
            virtual ~Division() {};
            const Operand& left() const { return mLeft; };
            const Operand& right() const { return mRight; };
        protected:
            Operand mLeft, mRight;
        };

        // 'value' truncated (rounded, if 'rounding') to 'fraction' fraction Q
        // bits: the subtraction value - rest with a new unknown rest,
        // 0 <= rest < 2^-fraction, and a result whose Q bits below
        // 2^-fraction are known 0. Truncation rounds down (towards -infinity
        // for Qfixed); rounding adds 2^-(fraction + 1) first.
        Qop::Sp truncation(const Operand& value, size_t fraction, bool rounding);

        // Returns true if the lowest 'count' Q bits of an expression's result
        // are known to be 0, e.g. those below the precision of a truncation
        bool lowBitsZero(const Qexpression& expr, size_t count);
        // REVIEW_END

        // The decimal string of +/- magnitude/2^fraction, exact
        string decimal(unsigned long long magnitude, size_t fraction,
                       bool negative);

        // A Q bit's name through the binary point: with 2 fraction Q bits,
        // level 0 of x is x-2 and level 2 is x0
        string bitName(const string& id, size_t atLevel, size_t fraction);

        // The number of bits of n
        size_t bitLength(unsigned long long n);

        // The fewest fraction Q bits holding a known value exactly; throws
        // invalid_argument if binary can't hold it exactly, e.g. 2.3
        size_t minimalFraction(const string& type, const string& id,
                               double value, size_t maxFraction);

        // The error message of an assignment that would drop fraction Q bits
        string droppedFraction(const string& type, const string& id,
                               size_t from, size_t to);

        // Type traits selecting the fixed-point operators
        template<class T> struct isOperand : false_type {};
        template<> struct isOperand<Qufixed> : true_type {};
        template<> struct isOperand<Qfixed> : true_type {};
        template<> struct isOperand<Qwhole> : true_type {};
        template<> struct isOperand<Qint> : true_type {};
        template<> struct isOperand<Qexpr<Qufixed>> : true_type {};
        template<> struct isOperand<Qexpr<Qfixed>> : true_type {};
        template<> struct isOperand<Qexpr<Qwhole>> : true_type {};
        template<> struct isOperand<Qexpr<Qint>> : true_type {};

        template<class T> struct isFixed : false_type {};
        template<> struct isFixed<Qufixed> : true_type {};
        template<> struct isFixed<Qfixed> : true_type {};
        template<> struct isFixed<Qexpr<Qufixed>> : true_type {};
        template<> struct isFixed<Qexpr<Qfixed>> : true_type {};

        template<class T> struct isSigned : false_type {};
        template<> struct isSigned<Qfixed> : true_type {};
        template<> struct isSigned<Qint> : true_type {};
        template<> struct isSigned<Qexpr<Qfixed>> : true_type {};
        template<> struct isSigned<Qexpr<Qint>> : true_type {};

        // At least one operand is fixed-point, the other a number
        template<class L, class R> constexpr bool isPair =
            isOperand<L>::value && isOperand<R>::value
            && (isFixed<L>::value || isFixed<R>::value);

        // The result type: signed if any operand is signed
        template<class L, class R> using Result = typename conditional<
            isSigned<L>::value || isSigned<R>::value, Qfixed, Qufixed>::type;
    }

    /*** Fixed-point operators: at least one operand is Qufixed or Qfixed ***/
#define D5_FIXED_ARITHMETIC(OP, MARK) \
    template<class L, class R, \
             typename enable_if<fixedpoint::isPair<L, R>, int>::type = 0> \
    Qexpr<fixedpoint::Result<L, R>> operator OP(const L& left, const R& right) \
    { \
        return Qexpr<fixedpoint::Result<L, R>>(fixedpoint::arithmetic(MARK, \
                    fixedpoint::operand(left), fixedpoint::operand(right))); \
    }
#define D5_FIXED_COMPARISON(OP, MARK) \
    template<class L, class R, \
             typename enable_if<fixedpoint::isPair<L, R>, int>::type = 0> \
    Qexpr<fixedpoint::Result<L, R>> operator OP(const L& left, const R& right) \
    { \
        return Qexpr<fixedpoint::Result<L, R>>(fixedpoint::comparison(MARK, \
                    fixedpoint::operand(left), fixedpoint::operand(right))); \
    }

    D5_FIXED_ARITHMETIC(+, Qadd::cMark())
    D5_FIXED_ARITHMETIC(-, Qsubtract::cMark())
    D5_FIXED_ARITHMETIC(*, Qmultiply::cMark())
    D5_FIXED_ARITHMETIC(/, Qdivide::cMark())
    D5_FIXED_COMPARISON(==, QnaryEq::cMark())
    D5_FIXED_COMPARISON(!=, QnaryNeq::cMark())
    D5_FIXED_COMPARISON(<, QnaryLt::cMark())
    D5_FIXED_COMPARISON(<=, QnaryLe::cMark())
    D5_FIXED_COMPARISON(>, QnaryGt::cMark())
    D5_FIXED_COMPARISON(>=, QnaryGe::cMark())

    // A Q whole or Q integer can't be the target of a compound assignment
    // or a modulo with a fixed-point number: the fraction would be lost
    template<class L, class R,
             typename enable_if<fixedpoint::isPair<L, R>, int>::type = 0>
    Qexpr<Qwhole> operator%(const L&, const R&) = delete;
    template<class L, class R,
             typename enable_if<fixedpoint::isPair<L, R>
                && !fixedpoint::isFixed<L>::value, int>::type = 0>
    void operator+=(const L&, const R&) = delete;
    template<class L, class R,
             typename enable_if<fixedpoint::isPair<L, R>
                && !fixedpoint::isFixed<L>::value, int>::type = 0>
    void operator-=(const L&, const R&) = delete;
    template<class L, class R,
             typename enable_if<fixedpoint::isPair<L, R>
                && !fixedpoint::isFixed<L>::value, int>::type = 0>
    void operator*=(const L&, const R&) = delete;
    template<class L, class R,
             typename enable_if<fixedpoint::isPair<L, R>
                && !fixedpoint::isFixed<L>::value, int>::type = 0>
    void operator/=(const L&, const R&) = delete;

    /*** Expressions of fixed-point numbers with a same-type operand ***/
    // Qexpr's own members would not align the binary points, so they are
    // specialized for the fixed-point types
#define D5_FIXED_EXPR_ARITHMETIC(T, OP, MARK) \
    template<> inline Qexpr<T> Qexpr<T>::operator OP(const T& right) const \
    { \
        return Qexpr<T>(fixedpoint::arithmetic(MARK, \
                    fixedpoint::operand(*this), fixedpoint::operand(right))); \
    } \
    template<> inline Qexpr<T> Qexpr<T>::operator OP(const Qexpr<T>& right) const \
    { \
        return Qexpr<T>(fixedpoint::arithmetic(MARK, \
                    fixedpoint::operand(*this), fixedpoint::operand(right))); \
    }
#define D5_FIXED_EXPR_COMPARISON(T, OP, MARK) \
    template<> inline Qexpr<T> Qexpr<T>::operator OP(const T& right) const \
    { \
        return Qexpr<T>(fixedpoint::comparison(MARK, \
                    fixedpoint::operand(*this), fixedpoint::operand(right))); \
    } \
    template<> inline Qexpr<T> Qexpr<T>::operator OP(const Qexpr<T>& right) const \
    { \
        return Qexpr<T>(fixedpoint::comparison(MARK, \
                    fixedpoint::operand(*this), fixedpoint::operand(right))); \
    }
#define D5_FIXED_EXPR_OPERATORS(T) \
    D5_FIXED_EXPR_ARITHMETIC(T, +, Qadd::cMark()) \
    D5_FIXED_EXPR_ARITHMETIC(T, -, Qsubtract::cMark()) \
    D5_FIXED_EXPR_ARITHMETIC(T, *, Qmultiply::cMark()) \
    D5_FIXED_EXPR_ARITHMETIC(T, /, Qdivide::cMark()) \
    D5_FIXED_EXPR_COMPARISON(T, ==, QnaryEq::cMark()) \
    D5_FIXED_EXPR_COMPARISON(T, !=, QnaryNeq::cMark()) \
    D5_FIXED_EXPR_COMPARISON(T, <, QnaryLt::cMark()) \
    D5_FIXED_EXPR_COMPARISON(T, <=, QnaryLe::cMark()) \
    D5_FIXED_EXPR_COMPARISON(T, >, QnaryGt::cMark()) \
    D5_FIXED_EXPR_COMPARISON(T, >=, QnaryGe::cMark())

    D5_FIXED_EXPR_OPERATORS(Qufixed)
    D5_FIXED_EXPR_OPERATORS(Qfixed)

    // REVIEW_START: precision of fixed-point results (Voya, 28 Dec 07:53)
    /*** Truncation and rounding, chosen in the statement ***/
    // truncate(x * y, 2) == p: the product truncated to 2 fraction Q bits
    template<class T,
             typename enable_if<fixedpoint::isFixed<T>::value, int>::type = 0>
    Qexpr<fixedpoint::Result<T, T>> truncate(const T& value, size_t fraction)
    {
        return Qexpr<fixedpoint::Result<T, T>>(fixedpoint::truncation(
                                fixedpoint::operand(value), fraction, false));
    }

    // round(x * y, 2) == p: the product rounded to 2 fraction Q bits (half up)
    template<class T,
             typename enable_if<fixedpoint::isFixed<T>::value, int>::type = 0>
    Qexpr<fixedpoint::Result<T, T>> round(const T& value, size_t fraction)
    {
        return Qexpr<fixedpoint::Result<T, T>>(fixedpoint::truncation(
                                fixedpoint::operand(value), fraction, true));
    }

    // r.truncating() = x * y and r.rounding() = x * y: the value truncated
    // (rounded) to r's fraction Q bits, then assigned to r
    template<class T>
    class Narrowing
    {
    public:
        Narrowing(const T& target, bool rounding)
            : mTarget(target), mRounding(rounding) {};

        template<class R> Qassign<T> operator=(const R& right) const
        {
            fixedpoint::Operand value = fixedpoint::operand(right);
            if (value.isSigned && !fixedpoint::isSigned<T>::value)
                throw invalid_argument("Error@Qufixed: a signed value can't be "
                    "assigned to the unsigned " + mTarget.id());
            Qexpr<T> narrowed(fixedpoint::truncation(value, mTarget.fraction(),
                                                      mRounding));
            return mTarget = narrowed;
        }

    private:
        T mTarget;
        bool mRounding;
    };

    inline Narrowing<Qufixed> Qufixed::truncating() const
        { return Narrowing<Qufixed>(*this, false); }
    inline Narrowing<Qufixed> Qufixed::rounding() const
        { return Narrowing<Qufixed>(*this, true); }
    inline Narrowing<Qfixed> Qfixed::truncating() const
        { return Narrowing<Qfixed>(*this, false); }
    inline Narrowing<Qfixed> Qfixed::rounding() const
        { return Narrowing<Qfixed>(*this, true); }
    // REVIEW_END

    /*** Compound assignments ***/
    template<class R> Qassign<Qufixed> Qufixed::operator+=(const R& right) const
        { return *this = (*this + right); }
    template<class R> Qassign<Qufixed> Qufixed::operator-=(const R& right) const
        { return *this = (*this - right); }
    template<class R> Qassign<Qufixed> Qufixed::operator*=(const R& right) const
        { return *this = (*this * right); }
    template<class R> Qassign<Qufixed> Qufixed::operator/=(const R& right) const
        { return *this = (*this / right); }

    template<class R> Qassign<Qfixed> Qfixed::operator+=(const R& right) const
        { return *this = (*this + right); }
    template<class R> Qassign<Qfixed> Qfixed::operator-=(const R& right) const
        { return *this = (*this - right); }
    template<class R> Qassign<Qfixed> Qfixed::operator*=(const R& right) const
        { return *this = (*this * right); }
    template<class R> Qassign<Qfixed> Qfixed::operator/=(const R& right) const
        { return *this = (*this / right); }
};

#endif /* Qfixedpoint_h */
