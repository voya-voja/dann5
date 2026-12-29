//
//  CircuitCompiler.h
//  d5q
//
//  Created by Nebojsa Vojinovic on 2023-12-30.
//

#ifndef CircuitCompiler_h
#define CircuitCompiler_h
#pragma once

#include <pybind11/pybind11.h>

#include <Qcompiler.h>
#include <Qjoin.h>      // REVIEW: circuit paging - Qnames and Qinterfaces

#include <Circuits.h>
#include <QnaryOp.h>
#include <QcellOps.h>

namespace dann5{
    namespace qiskit {
        // A specialization of quantum operation compiler that translates the
        // operation definition into Qiskit cicuit list of instructions
        class CircuitCompiler : public Qcompiler
        {
        public:
            enum Stage {
                cInitialize,
                cCompile,
                cMeasure
            };

            // Default constructor sets the Circuit compiler into compile stage.
            CircuitCompiler() : mStage(cCompile) {};
            
            // Compiles a quantum operation into its Qiskit circuit transalation.
            virtual void compile(const Qop&);
            
            // Returns a circuit representation of last compiled quantum operation
            // REVIEW_START: finalize the circuit when it is asked for
            // The compiler no longer guesses, by counting cells, when a
            // statement is finished: the circuit gets its initialization (h on
            // inputs in superposition, x on known 1s) and its measurements when
            // it is asked for. Ask for it after compiling the whole statement.
            //const D5circuit& circuit() const { return mCircuit; };
            //D5circuit& circuit() { return mCircuit; };
            const D5circuit& circuit() const { finalize(); return mCircuit; };
            D5circuit& circuit() { finalize(); return mCircuit; };
            // REVIEW_END

            // REVIEW_START: circuit paging
            // Returns the circuit compiled so far, without finalizing it:
            // the compiler of the pages of a statement (CircuitsCompiler)
            // measures a page while it is still adding cells to it, and a
            // finalized circuit takes no more.
            const D5circuit& compiled() const { return mCircuit; };
            // REVIEW_END

            // Resets the compiler into its initial state
            void reset() {
                mCircuit.reset();
                mStage = cInitialize;
            };

            // Returns finalized status mode
            Stage stage() const { return mStage; };
            
            // Changes finalized status mode and resets the compiler object
            void stage(Stage stg) {
                mStage = stg;
                reset();
            };


        protected:
            // Updates circuit instructions as a translation of parsed quantum
            // operation
            void parse(const QcellOp*);
            
            // Updates circuit instructions as a translation of parsed quantum
            // cell operation
            // The provided operation should be a QcellOp, otherwise it throws
            // logical_error exception.
            void parseInstructions(const QcellOp*);

            // Compiles quantum cell sub-operations to generate circuit
            // instructions
            // Returns ashared pointer to an output cell of compiled cell
            // operation
            Qcell::Sp compile(const QcellOp::Sp&);

            // Compiles a Qnary operation to generate circuit instructions
            void compile(const QnaryOp*);
            
        private:
            // REVIEW_START: finalize the circuit when it is asked for
            // Adds the circuit's initialization and measurements, once
            void finalize() const {
                mCircuit.initialize();
                mCircuit.measure();
            };

            //D5circuit mCircuit;           // Compiled Circuit
            mutable D5circuit mCircuit;   // Compiled Circuit, finalized by circuit()
            // REVIEW_END
            size_t    mStackedOpsCount = 0;       // Counter of operations on the stack
            Stage     mStage = cCompile;  // Compiler's stage
        };
    
        // A specialization of quantum operation compiler that translates the
        // operation definition into an array of inerdependent circuits
        class CircuitsCompiler : public Qcompiler
        {
        public:
            // Constructor sets the maximal number of qubits in superposition
            // that any circuit in the array can contain.
            // REVIEW_START: circuit paging
            // A page is measured by the qubits it puts in superposition and
            // not by all of its qubits: a circuit of k qubits in
            // superposition is run 2^k times, whatever else is in it, so
            // that is what a page costs and what the capacity of the solver
            // of the pages limits (D5circuit::superposedNo() and
            // Qsolver::capacity()). A page's qubits in superposition are its
            // own free inputs and the variables it shares with the pages
            // before it, which it takes as free inputs of its own.
            //CircuitsCompiler(size_t maxNoNodes) : mMaxNoNodes(maxNoNodes) {};
            CircuitsCompiler(size_t maxSuperposed)
                                        : mMaxSuperposed(maxSuperposed) {};
            // REVIEW_END

            // Compiles an operation into its circuits transalation where
            // each circuit has less or equal number of qubits in
            // superposition as specified by the maximal number of them.
            // REVIEW_START: circuit paging
            // An atom, i.e. a Q cell operation with the circuits of its
            // nested operations, is never split: a page is a circuit, which
            // is an ordered list of instructions on its own qubit registers,
            // so a gate split between two pages has no meaning. When an atom
            // puts more qubits in superposition than the maximum, it is a
            // page of its own, and largestAtom() reports its size, which is
            // the smallest maximum that this statement can be paged into.
            // Unlike a QUBO, which is a sum of independent tables, a circuit
            // has no part smaller than a cell to page by: the cell is the
            // only granularity (see QubosCompiler::Granularity).
            // REVIEW_END
            virtual void compile(const Qop&);

            // Returns a circuits representation of last compiled quantum
            // operation
            // REVIEW_START: circuit paging
            // The pages of a statement are circuits, not QUBOs: qubos() was
            // this method's name, and nothing called it.
            //const Circuits& qubos() const { return mCircuits; };
            const Circuits& circuits() const { return mCircuits; };
            // REVIEW_END

            // Resets the compiler into its initial state
            // REVIEW: circuit paging (the page under construction, too)
            void reset() {
                mCircuits.clear(); mPage = CircuitCompiler();
                mPageEmpty = true; mLargestAtom = 0;
                mInterfaces.clear(); mPagesNodes.clear(); mSeenNodes.clear();
            };

            // Returns the maximal number of qubits in superposition per
            // circuit in the list
            // REVIEW: circuit paging - maxNoNodes() was this method's name
            size_t maxSuperposed() const { return mMaxSuperposed; };

            // REVIEW_START: circuit paging
            // Returns the qubits in superposition of the biggest atom
            // compiled so far, i.e. the smallest maximal number of them
            // that the compiled operation can be paged into
            size_t largestAtom() const { return mLargestAtom; };

            // Returns, per page, the variables that the page shares with the
            // pages before it. The join of a page's evaluations with the
            // evaluations of the pages before it agrees on these variables.
            const Qinterfaces& interfaces() const { return mInterfaces; };

            // Returns the variables of each page, e.g. for Qjoin::order(...)
            const Qinterfaces& pagesNodes() const { return mPagesNodes; };
            // REVIEW_END

            // Changes the maximal number of qubits in superposition per
            // circuit in the list and rest the compiler object
            void maxSuperposed(size_t maxSuperposed) {
                mMaxSuperposed = maxSuperposed;
                reset();
            };

        protected:
            // REVIEW_START: circuit paging
            // Adds a Q cell operation, as one atom, to the page under
            // construction, starting a new page when the atom doesn't fit
            void add(const QcellOp& cellOp);

            // Adds the page under construction to the list of pages, unless
            // the page is empty
            void flush();
            // REVIEW_END
        private:
            Circuits mCircuits;       // Compiled array of circuit objects
            // REVIEW_START: circuit paging
            //size_t mMaxNoNodes;     // The maximum of number of nodes in any Circit
            size_t mMaxSuperposed;      // The maximum of qubits in
                                        // superposition in any circuit
            CircuitCompiler mPage;      // The page under construction
            bool   mPageEmpty = true;   // Nothing added to the page yet
            size_t mLargestAtom = 0;    // Qubits in superposition of the
                                        // biggest atom compiled
            Qinterfaces mInterfaces;    // Variables shared with the pages before
            Qinterfaces mPagesNodes;    // The variables of each page
            Qnames mSeenNodes;          // Variables of all the pages before
            // REVIEW_END
        };
    };
};
#endif /* CircuitCompiler_h */
