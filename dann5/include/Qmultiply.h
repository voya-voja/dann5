//
//  Qmultiply.h
//  d5
//
//  Created by Nebojsa Vojinovic on 2022-11-12.
//

#ifndef Qmultiply_h
#define Qmultiply_h
#pragma once

#include <pybind11/pybind11.h>

#include <utility>

#include <QnaryOp.h>

#include <vector>

using namespace std;

namespace dann5 {
    // A quantum multiplication is a specific implementation of a Q operation
    class Qmultiply : public QnaryOp
    {
    public:
        // Qmultiply's shared pointer
        typedef shared_ptr<Qmultiply> Sp;

        // Quantum multiply operation identifiers
        static const string cMark() { return "*"; };
        static const string cName() { return "mul"; };

        // An Q multiply has identity and should have at least two argument
        Qmultiply() : QnaryOp(cMark(), 2) {};

        // Copy constructor
        Qmultiply(const Qmultiply& right) : QnaryOp(right) {};

        // Destruct the Q multiply instance
        ~Qmultiply() {};

        // Return a Qdef's shared pointer pointing to a copy of this object
        virtual Qdef::Sp clone() const { return Qdef::Sp(new Qmultiply(*this)); };

    protected:
        // Refreshes the multiplication logic when inputs are added
        virtual void refreshOnInputs();

        // Return Q bit definition matrix that is result of matrix multiplication
        // of two Q bit vectors, this and right Q expression objects
        QcellMatrix x(const Qdefs& args) const;

        // Return x Q expression by adding elements of Q bit definition matrix
        // digonal for a given forBit.
        // REVIEW_START: signed multiplication
        // 'ones' lists positions where a constant 1 Q bit is added to the sum
        // (used by Q integer multiplication)
        //void sumDiagonal(const QcellMatrix& matrix);
        void sumDiagonal(const QcellMatrix& matrix,
                         const vector<size_t>& ones = {});
        // REVIEW_END

    private:
    };

    // REVIEW_START: signed multiplication
    // A quantum multiplication of Q integers (two's complement), using the
    // Baugh-Wooley form: for an n-bit a and an m-bit b, the n+m-bit product is
    // the same grid of partial products as an unsigned multiplication, except
    // that a sign Q bit times an ordinary Q bit is a NAND instead of an AND,
    // and constant 1 Q bits are added at positions n-1, m-1 and n+m-1. The
    // product is exact in n+m Q bits, so no overflow is possible, and it uses
    // (almost) as many Q bits as an unsigned multiplication. Sign extending
    // both operands to n+m Q bits instead would need ~4x the partial products.
    class QmultiplyQints : public Qmultiply
    {
    public:
        typedef shared_ptr<QmultiplyQints> Sp;

        QmultiplyQints() : Qmultiply() {};
        QmultiplyQints(const QmultiplyQints& right) : Qmultiply(right) {};
        ~QmultiplyQints() {};

        virtual Qdef::Sp clone() const { return Qdef::Sp(new QmultiplyQints(*this)); };

    protected:
        // Refreshes the Baugh-Wooley multiplication logic when inputs are added
        virtual void refreshOnInputs();
    };
    // REVIEW_END
};

#endif /* Qmultiply_h */