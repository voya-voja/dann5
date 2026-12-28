//
//  Qufixed.h
//  d5
//
//  Created on 2026-12-28.
//
// REVIEW_START: fixed-point quantum types
// Quantum fixed-point numbers (Qufixed.h, Qfixed.h, Qfixedpoint.h), decided with Voya on 27-28 Dec 2026
// (project doc dann5/13-fixed-point-types.md):
//   Qufixed - unsigned, built on Qwhole: x\2.3q holds 0.000 to 3.875
//   Qfixed  - signed, built on Qint:     x\3.2q holds -4.00 to 3.75
// A fixed-point number is an integer with an implicit binary point: its
// value is (the integer of its Q bits) / 2^fraction. The fraction Q bits
// count halves, quarters, eighths, ... Q bits are named through the binary
// point: x-2 (1/4), x-1 (1/2), x0 (1), x1 (2), ...
//
// Rules:
// - Unknown: Qufixed x(2, 3, "x") has 2 integer and 3 fraction Q bits;
//   Qfixed x(2, 2, "x") has 2 integer Q bits, a sign Q bit (as Qint) and
//   2 fraction Q bits.
// - Known: Qufixed a("a", 2.5) gets the minimum widths (10.1). A value that
//   binary can't hold exactly (2.3) is an error unless the fraction Q bits
//   are given: Qufixed a("a", 2.3, 4) holds the nearest value, 2.3125.
// - Operands with different fractions are aligned by appending 0 Q bits
//   below the binary point (free for variables; an expression operand is
//   multiplied by 2^k, which costs Q bits). Qwhole and Qint operands are
//   fixed-point numbers with 0 fraction Q bits. Any signed operand makes
//   the result signed (Qfixed).
// - Addition, subtraction, comparison: the finer fraction of the operands.
//   Multiplication is exact: f1 + f2 fraction Q bits. Division a / b = q
//   means a == q * b with q having the finer fraction of a and b.
// - Assigning a value with more fraction Q bits than the assignee is an
//   error: fraction Q bits are never dropped silently.
// - Printing: decimal value, widths as integer.fraction Q bits:
//   a\2.1q:2.5\, solutions x\2.3b:2.75\.
// REVIEW_END

#ifndef Qufixed_h
#define Qufixed_h
#pragma once

#include <Qwhole.h>
#include <Qint.h>
#include <Qexpr.h>
#include <Qassign.h>

#include <vector>

using namespace std;

namespace dann5 {
    template<class T> class Narrowing; // REVIEW: precision (Qfixedpoint.h)
    class Qfixed;

    // Quantum unsigned fixed-point number, a Q whole with an implicit binary
    // point: its value is the Q whole value / 2^fraction()
    class Qufixed : public Qwhole
    {
    public:
        typedef shared_ptr<Qufixed> Sp;

        // The most fraction Q bits a known value may need to count as exact
        // in binary (2.5 needs 1; the double nearest 2.3 needs 51)
        static const size_t cMaxExactFraction = 32;

        // Default constructor: an empty Q unsigned fixed-point number
        Qufixed() : Qwhole() {};

        // An empty Q unsigned fixed-point number with an id
        explicit Qufixed(const string& id) : Qwhole(id) {};

        // An empty Q unsigned fixed-point number with an id and a number of
        // fraction Q bits: the result of an operation
        static Qdef::Sp Output(const string& id, size_t fraction);

        // An unknown Q unsigned fixed-point number with 'integer' integer Q
        // bits and 'fraction' fraction Q bits, all in superposition
        Qufixed(size_t integer, size_t fraction, const string& id);

        // A known Q unsigned fixed-point number with the minimum widths.
        // Throws invalid_argument for a negative value, and for a value
        // binary can't hold exactly, e.g. 2.3: give the fraction Q bits
        Qufixed(const string& id, double value);

        // A known Q unsigned fixed-point number with 'fraction' fraction Q
        // bits holding the value nearest to 'value', e.g. 2.3 with 4
        // fraction Q bits is 10.0101 = 2.3125
        Qufixed(const string& id, double value, size_t fraction);

        // A Q whole as a Q unsigned fixed-point number with 0 fraction Q
        // bits, with the same Q bits (same ids)
        explicit Qufixed(const Qwhole& whole);

        // A Q unsigned fixed-point number with given Q cells, used to align
        // operands; prints as 'shownInteger'.'shownFraction' Q bits
        Qufixed(const string& id, const Qcells& cells, size_t fraction,
                size_t shownInteger, size_t shownFraction);

        // copy constructor
        Qufixed(const Qufixed& right);

        // The number of fraction Q bits
        size_t fraction() const noexcept { return mFraction; };

        // The number of integer and fraction Q bits to print
        size_t shownInteger() const;
        size_t shownFraction() const;

        // The value; NaN if any Q bit is in superposition. The non-const
        // version hides Qwhole's integer conversion, which would give the
        // integer of the Q bits
        operator double() const;
        operator double() { return as_const(*this).operator double(); };

        // The value of the solution at evaluation 'atEvltn'
        double solutionReal(size_t atEvltn) const;

        // The values of all solutions
        vector<double> reals() const;

        // A Q bit at 'atLevel' named through the binary point, e.g. x-1
        virtual Qcell::Sp create(Qvalue value, size_t atLevel) const;

        // Returns the Q definition identity
        virtual string id() const { return Qdef::id(); };

        // Sets a new identity and renames the Q bits through the binary point
        virtual void id(const string& id);

        // e.g. x\2.3q:U\ or a\2.1q:2.5\, decomposed: its Q bits
        virtual string toString(bool decomposed = false,
                                size_t forBit = cAllBits) const;

        // e.g. x\2.3b:2.75\ for the solution at evaluation 'atEvltn'
        virtual string solution(size_t atEvltn) const;

        // Return a Qdef's shared pointer pointing to a copy of this object
        virtual Qdef::Sp clone() const { return Qdef::Sp(new Qufixed(*this)); };

        /*** Assignments ***/
        // The assignee has to have at least as many fraction Q bits as the
        // assigned value; fewer would drop fraction Q bits
        Qassign<Qufixed> operator=(const Qufixed& right) const;
        Qassign<Qufixed> operator=(const Qexpr<Qufixed>& right) const;
        Qassign<Qufixed> operator=(const Qwhole& right) const;
        Qassign<Qufixed> operator=(const Qexpr<Qwhole>& right) const;

        // REVIEW_START: precision of fixed-point results (Voya, 28 Dec 07:53)
        // r.truncating() = x * y; and r.rounding() = x * y; assign the value
        // truncated (rounded) to this number's fraction Q bits
        Narrowing<Qufixed> truncating() const;
        Narrowing<Qufixed> rounding() const;
        // REVIEW_END

        // Compound assignments, e.g. x += y is x = x + y
        template<class R> Qassign<Qufixed> operator+=(const R& right) const;
        template<class R> Qassign<Qufixed> operator-=(const R& right) const;
        template<class R> Qassign<Qufixed> operator*=(const R& right) const;
        template<class R> Qassign<Qufixed> operator/=(const R& right) const;

        // Modulo of Q whole numbers is not defined for fixed-point numbers
        template<class R> Qexpr<Qwhole> operator%(const R&) const = delete;
        template<class R> Qassign<Qwhole> operator%=(const R&) const = delete;

    private:
        size_t mFraction = 0;
        size_t mShownInteger = 0;   // both 0: widths as calculated
        size_t mShownFraction = 0;
    };
};

// The fixed-point operators (Qfixedpoint.h) are always included with the
// type: without them, Qwhole's or Qint's operators would take the integer of
// the Q bits and ignore the binary point
#include <Qfixedpoint.h>

#endif /* Qufixed_h */
