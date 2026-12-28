//
//  Qadd.h
//  d5
//
//  Created by Nebojsa Vojinovic on 2022-11-12.
//

#ifndef Qadd_h
#define Qadd_h
#pragma once

#include <pybind11/pybind11.h>

#include <utility>

#include <QnaryOp.h>
#include <QcellOps.h>

using namespace std;

namespace dann5 {
    // A Q add is a specific implementation of a Qnary operation
    class Qadd : public QnaryOp
    {
    public:
        // Qadd's shared pointer 
        typedef shared_ptr<Qadd> Sp;

        // Quantum add operation identifiers
        static const string cMark() { return "+"; };
        static const string cName() { return "add"; };

        // An Q addition has identity and should have at least two argument
        Qadd(size_t noLastCarryBit = 1);

        // Copy constructor
        Qadd(const Qadd& right);

        // Destruct the Q addition instance with a shared pointer to its carry operand
        ~Qadd();

        // Return a Qdef's shared pointer pointing to a copy of this object 
        virtual Qdef::Sp clone() const { return Qdef::Sp(new Qadd(*this)); };

        // REVIEW_START: results of fused additions (bug 9)
        // Adds the evaluations to the operands and the result, then computes
        // the result's Q bits the solver didn't return from the operands'
        // solutions. A nested addition, (x + y) + z, is compiled as one
        // addition of three numbers, so the inner sum x + y has no nodes and
        // no solutions; it is the sum of its operands' solutions.
        virtual void add(const Qevaluations& evaluations);
        // REVIEW_END


    protected:
        // An Q addition has identity and should have at least two argument
        size_t& noLastCarryBit() { return mNoLastCarryBit; }

        // Refreshes QnaryOp cells with the addition logic when inputs are added
        virtual void refreshOnInputs();

        // Assignes the inputs to this additon and returns nullptr
        // Override if assignment of operands should triger creation of different
        // Q addition object and return a shared pointer to a newlly created Q addition
        // object
        virtual Qcell::Sp opAt(const Qnary::Sp& pLeft, const Qnary::Sp& pRight,
                                size_t forBit, Qaddition::Carry::Sp& pCarry, 
                                bool assignOutput) const;

    private:
        size_t mNoLastCarryBit;	// number of dedicated last carry bit can be 1 or 0
    };

    class QaddQints : public Qadd
    {
    public:
        // Qadd's shared pointer 
        typedef shared_ptr<QaddQints> Sp;

        // An Q addition has identity and should have at least two argument
        QaddQints();

        // Copy constructor
        QaddQints(const QaddQints& right);

        // Destruct the Q addition instance with a shared pointer to its carry
        // operand
        ~QaddQints();

        // REVIEW_START: signed addition
        // Return a Qdef's shared pointer pointing to a copy of this object.
        // Without this override a copy of a QaddQints was a plain (unsigned)
        // Qadd, e.g. the substitute operation of QsubtractQints.
        virtual Qdef::Sp clone() const { return Qdef::Sp(new QaddQints(*this)); };
        // REVIEW_END

        // Adds a evaluation set containing nodes with solutions values,
        // the nodes should correspond to carryover this Q add operation
        virtual void add(const Qevaluations& samples);

        // Returns a string representation of a solution value of this
        // Qnary-operation for an evaluation at 'atEvltn'
        virtual string solution(size_t atEvltn) const;

    protected:
        // Equalizes the size of addition input arguments and calls 
        // Qadd::refreshOnInputs()
        virtual void refreshOnInputs();

        // Override to add a quantum integer carryover variable for Q-add
        // operation
        virtual void refreshOnOutput();

    private:
        Qdefs mCarryoverBits;
        // REVIEW_START: signed addition
    public:
        // The range of values this Q integer addition can take, from the
        // ranges of its inputs; it sets the number of Q bits of the sum
        long long low() const { return mLow; };
        long long high() const { return mHigh; };
        // The range of values of a Q integer (addition) input
        static void rangeOf(const Qdef::Sp& pInput, long long& low, long long& high);
        // The number of Q bits a two's complement value in [low, high] needs
        static size_t bitsFor(long long low, long long high);
    private:
        long long mLow = 0, mHigh = 0;
        // REVIEW_END
    };
};

#endif /* Qadd_h */