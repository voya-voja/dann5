//
//  Qfixed.h
//  d5
//
//  Created on 2026-12-28.
//
// REVIEW_START: fixed-point quantum types
// Qfixed, the quantum signed fixed-point number: a Q integer (two's
// complement) with an implicit binary point. Its value is (the Q integer of
// its Q bits) / 2^fraction, e.g. Qfixed x(2, 2, "x") is x\3.2q and holds
// -4.00 to 3.75. The rules of both fixed-point types are in Qufixed.h; the
// operations are in Qfixedpoint.h.
// REVIEW_END

#ifndef Qfixed_h
#define Qfixed_h
#pragma once

#include <Qwhole.h>
#include <Qint.h>
#include <Qexpr.h>
#include <Qassign.h>

#include <vector>

using namespace std;

namespace dann5 {
    template<class T> class Narrowing; // REVIEW: precision (Qfixedpoint.h)
    class Qufixed;

    // Quantum signed fixed-point number, a Q integer with an implicit binary
    // point: its value is the Q integer value / 2^fraction()
    class Qfixed : public Qint
    {
    public:
        typedef shared_ptr<Qfixed> Sp;

        // The most fraction Q bits a known value may need to count as exact
        static const size_t cMaxExactFraction = 32;

        // Default constructor: an empty Q fixed-point number
        Qfixed() : Qint() {};

        // An empty Q fixed-point number with an id
        explicit Qfixed(const string& id) : Qint(id) {};

        // An empty Q fixed-point number with an id and a number of fraction
        // Q bits: the result of an operation
        static Qdef::Sp Output(const string& id, size_t fraction);

        // An unknown Q fixed-point number with 'integer' integer Q bits, a
        // sign Q bit (as Qint) and 'fraction' fraction Q bits
        Qfixed(size_t integer, size_t fraction, const string& id);

        // A known Q fixed-point number with the minimum widths. Throws
        // invalid_argument for a value binary can't hold exactly, e.g. -2.3:
        // give the fraction Q bits
        Qfixed(const string& id, double value);

        // A known Q fixed-point number with 'fraction' fraction Q bits
        // holding the value nearest to 'value'
        Qfixed(const string& id, double value, size_t fraction);

        // A Q integer as a Q fixed-point number with 0 fraction Q bits
        explicit Qfixed(const Qint& integer);

        // A Q fixed-point number with given Q cells, used to align operands
        Qfixed(const string& id, const Qcells& cells, size_t fraction,
                size_t shownInteger, size_t shownFraction);

        // copy constructor
        Qfixed(const Qfixed& right);

        size_t fraction() const noexcept { return mFraction; };
        size_t shownInteger() const;
        size_t shownFraction() const;

        operator double() const;
        operator double() { return as_const(*this).operator double(); };
        double solutionReal(size_t atEvltn) const;
        vector<double> reals() const;

        virtual Qcell::Sp create(Qvalue value, size_t atLevel) const;
        virtual string id() const { return Qdef::id(); };
        virtual void id(const string& id);
        virtual string toString(bool decomposed = false,
                                size_t forBit = cAllBits) const;
        virtual string solution(size_t atEvltn) const;
        virtual Qdef::Sp clone() const { return Qdef::Sp(new Qfixed(*this)); };

        /*** Assignments ***/
        Qassign<Qfixed> operator=(const Qfixed& right) const;
        Qassign<Qfixed> operator=(const Qexpr<Qfixed>& right) const;
        Qassign<Qfixed> operator=(const Qint& right) const;
        Qassign<Qfixed> operator=(const Qexpr<Qint>& right) const;
        Qassign<Qfixed> operator=(const Qufixed& right) const;
        Qassign<Qfixed> operator=(const Qwhole& right) const;

        // REVIEW_START: precision of fixed-point results (Voya, 28 Dec 07:53)
        // r.truncating() = x * y; and r.rounding() = x * y; assign the value
        // truncated (rounded) to this number's fraction Q bits
        Narrowing<Qfixed> truncating() const;
        Narrowing<Qfixed> rounding() const;
        // REVIEW_END

        template<class R> Qassign<Qfixed> operator+=(const R& right) const;
        template<class R> Qassign<Qfixed> operator-=(const R& right) const;
        template<class R> Qassign<Qfixed> operator*=(const R& right) const;
        template<class R> Qassign<Qfixed> operator/=(const R& right) const;

    private:
        size_t mFraction = 0;
        size_t mShownInteger = 0;
        size_t mShownFraction = 0;
    };
};

// The fixed-point operators (Qfixedpoint.h) are always included with the
// type: without them, Qwhole's or Qint's operators would take the integer of
// the Q bits and ignore the binary point
#include <Qfixedpoint.h>

#endif /* Qfixed_h */
