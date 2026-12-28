//
//  QnaryOps.h
//  d5
//
//  Created by Nebojsa Vojinovic on 2024-08-10.
//

#ifndef Qmod_h
#define Qmod_h

#include <Qfunc.h>

namespace dann5
{
    // A Quantum modulo (mod) is a binary operation implemented as a quantum
    // function mod = number % divisor, where mod is always a Qwhole variable,
    // and number and divisor can be Qwhole variable or QnaryOp (i.e. a root
    // operation of a linked Qexpr<Qwhole>
    class QwholeMod : public Qfunction 
    {
    public:
        // QnaryNeq's shared pointer
        typedef shared_ptr<QwholeMod> Sp;

        // Quantum modulo (mod) operator identifiers
        static const string cMark() { return "%";; };
        static const string cName() { return "mod"; };

        // Instantiate quantum modulo (mod) operator with '%' identity
        QwholeMod() : Qfunction(cMark(), 2) {};

        // Copy constructor
        //QwholeMod(const QwholeMod& right) : Qfunction(right) {};
        QwholeMod(const QwholeMod& right) : Qfunction(right),
            mRemainderWidth(right.mRemainderWidth), mBuiltWidth(right.mBuiltWidth),
            mOrigInputs(right.mOrigInputs) {}; // REVIEW: assignee's width

        // Destruct quantum modulo (mod)
        ~QwholeMod() {};

        // Return a Qdef's shared pointer pointing to a copy of this object
        virtual Qdef::Sp clone() const { return Qdef::Sp(new QwholeMod(*this)); };

        // Returns a string representation of the modulo function
        virtual string toString(bool decomposed = false, size_t forBit = cAllBits) const;

        // REVIEW_START: an assigned modulo keeps the assignee's width
        // An assigned result keeps the assignee's width (SEMANTICS-v0.md):
        // r = n % d builds the modulo with a remainder as wide as r, so a
        // remainder that doesn't fit r has no solution, as for r == n % d
        virtual void output(const Qdef::Sp& pOut, size_t forBit = cAllBits);
        // REVIEW_END

    protected:
        // Refreshes the Quantum function cells according to modulo logic
        void refresh();
    private:
        // REVIEW_START: an assigned modulo keeps the assignee's width
        size_t mRemainderWidth = 0; // the remainder's width, 0 for the divisor's
        size_t mBuiltWidth = 0;     // the remainder's width of the current logic
        Qdefs  mOrigInputs;         // the inputs before refresh() resized them
        // REVIEW_END
    };
};

#endif /* Qmod_h */
