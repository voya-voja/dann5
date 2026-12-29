//
//  QuboCompiler.h
//  d5o_X
//
//  Created by Nebojsa Vojinovic on 2023-11-12.
//

#ifndef QuboCompiler_h
#define QuboCompiler_h
#pragma once

#include <pybind11/pybind11.h>

#include <Qcompiler.h>

#include <Qubo.h>
#include <Qjoin.h> // REVIEW: paging, interfaces() and pagesNodes()
#include <map> // REVIEW: known nodes
#include <set> // REVIEW: paging, step 1
#include <QnaryOp.h>
#include <QcellOps.h>

namespace dann5{
    namespace ocean {
        // A specialization of quantum operation compiler that translates the
        // operation definition into QUBO
        class QuboCompiler : public Qcompiler
        {
        public:
            // Constructor sets the QUBO compiler mode. If finalized, compiles
            // an quantum operation into an executable qubo format with all
            // constant variables substituted by their values and recalcualtes
            // parameters of linear nodes. If not finalized, creates a full
            // qubo translation without substitutions.
            // "no valid solution" signal
            // also initialize the ground and constant energy accumulators
            // QuboCompiler(bool finalized = true) : mFinalized(finalized) {};
            QuboCompiler(bool finalized = true) : mFinalized(finalized),
                                    mGroundEnergy(0), mConstantEnergy(0) {};
            
            // Compiles an operation into its QUBO transalation. When the
            // compiler is in finalized mode, creates an executable qubo format
            // with all constant variables substituted by their values and
            // recalcualtes parameters of linear nodes. Otherwise, creates a
            // full qubo translation without substitutions.
            virtual void compile(const Qop&);
            
            // Returns a qubo representation of last compiled quantum operation
            const Qubo& qubo() const { return mQubo; };
            
            // REVIEW_START: paging, step 4
            // Collects each QUBO table of the compiled operation, so that a
            // statement can be paged by table and not only by cell
            void collectTables(bool collect) { mCollectTables = collect; };
            const Qubos& tables() const { return mTables; };
            // REVIEW_END

            // Resets the compiler into its initial state
            // "no valid solution" signal
            // the energy accumulators belong to the compiled qubo, so they
            // are reset together with it
            void reset() {
                mQubo = Qubo();
                mTables.clear(); // REVIEW: paging, step 4
                mGroundEnergy = 0;
                mConstantEnergy = 0;
                mKnown.clear(); // REVIEW: known nodes
            };

            // Returns the energy that a valid solution of the last compiled
            // quantum operation has in the full (not finalized) qubo, i.e.
            // the sum of ground energies of all compiled Qubo tables
            double groundEnergy() const { return mGroundEnergy; };

            // Returns the constant energy removed from the compiled qubo by
            // finalization (substitution of deterministic nodes). It is 0
            // when the compiler is not in finalized mode.
            double constantEnergy() const { return mConstantEnergy; };

            // Returns the energy a valid solution must have when the compiled
            // qubo() is solved, i.e. groundEnergy() - constantEnergy().
            // A solver whose lowest sample energy is higher than this value
            // found no assignment that satisfies all rules of the statement.
            double validEnergy() const {
                return mGroundEnergy - mConstantEnergy;
            };

            // REVIEW_START: values of substituted nodes (bug 10)
            // Adds the nodes with a known value to every evaluation that
            // doesn't have them. A finalized compiler substitutes known nodes,
            // so they aren't in the qubo and the solver returns no value for
            // them; in { r = (x + y) * 2; r == m } r0 is known to be 0 in the
            // first statement and substituted in the second, whose Q cell r0
            // then had no solution and printed as 1.
            void addKnown(Qevaluations& evaluations) const;
            // REVIEW_END

            // Returns finalized status mode
            bool finalized() const { return mFinalized; };
            
            // Changes finalized status mode and resets the compiler object
            void finalized(bool fnlzd) {
                mFinalized = fnlzd;
                reset();
            };

        protected:
            // Returns QUBO object as a translation of parsed quantum operation
            void parse(const Qop&);
            
            // Returns QUBO object as a translation of parsed quantum cell
            // operation
            void parse(const QcellOp*);

            // Returns a QUBO object by translating the provided cell operation.
            // The provided operation should be a QcellOp, otherwise it throws
            // logical_error exception.
            void qubo(const QcellOp*);

            // Compiles quantum cell sub-operations to generate QUBO
            // Returns an IoPort entry for compiled sub-operations
            QuboTable::IoPort compile(const QcellOp::Sp&);

            // Compiles this Qnary operation to generate QUBO
            void compile(const QnaryOp*);
            
        private:
            Qubo mQubo;         // Compiled QUBO
            bool mFinalized;    // Finalized compiler mode
            // REVIEW_START: paging, step 4
            bool mCollectTables = false;// collect each QUBO table
            Qubos mTables;              // the QUBO tables, when collected
            // REVIEW_END
            // "no valid solution" signal
            double mGroundEnergy;   // Sum of compiled tables' ground energies
            double mConstantEnergy; // Sum of energies dropped by finalization
            // REVIEW_START: known nodes
            // Nodes with a known value (0 or 1) seen so far. Statements of a
            // block share variables by name, but each statement has its own
            // Q cells: in { p = 6 * s + 1; p == a * b } p0 is known to be 1
            // in the first statement and unknown in the second, so the second
            // statement's p0 was left free. A finalized compiler now uses a
            // known value for every node of the same name, also in tables
            // compiled before the value was seen.
            map<string, Qvalue> mKnown;
            // Substitutes a known node value into the compiled qubo
            void substitute(const string& name, Qvalue value);
            // REVIEW_END
        };
    
        // A specialization of quantum operation compiler that translates the
        // operation definition into an array of inerdependent QUBOs
        class QubosCompiler : public Qcompiler
        {
        public:
            // REVIEW_START: paging, step 4
            // What the smallest part of a statement is, i.e. what a page is
            // made of and what cannot be split:
            //  cCell - a Q cell operation with the QUBO tables of its nested
            //      operations, e.g. a column of a product, which has 6k+1
            //      nodes for column k and so grows with the operands' width;
            //  cTable - one QUBO table, i.e. one primitive operation, which
            //      is a handful of nodes whatever the operands' width.
            // The nodes of the nested operations are named (#[...]), so a
            // table's ports are shared with the tables around it the same way
            // as a cell's are, and the pages join on them.
            enum Granularity { cCell, cTable };
            // REVIEW_END
            // Constructor sets the maximal number of nodes that any QUBO in
            // the array can contain.
            QubosCompiler(size_t maxNoNodes,
                          Granularity granularity = cCell) // REVIEW: step 4
                : mMaxNoNodes(maxNoNodes), mGranularity(granularity) {};
            
            // Compiles an operation into its QUBOs transalation where each
            // QUBO has less or equal number of nodes as specified by the
            // maximal number of nodes.
            // REVIEW_START: paging, step 1
            // An atom is never split: when an atom has more nodes than the
            // maximum, it is a page of its own, and largestAtom() reports its
            // size, which is the smallest maximum that this statement can be
            // paged into. What an atom is, is the compiler's granularity.
            // REVIEW_END
            virtual void compile(const Qop&);
            
            // Returns a QUBOs representation of last compiled quantum
            // operation
            const Qubos& qubos() const { return mQubos; };
            
            // Resets the compiler into its initial state
            // REVIEW: paging, step 1 (the page under construction, too)
            void reset() {
                mQubos.clear(); mPage = Qubo(); mLargestAtom = 0;
                mInterfaces.clear(); mPagesNodes.clear();
                mPageNodes.clear(); mSeenNodes.clear();
            };

            // Returns the maximal number of nodes per QUBO in the list
            size_t maxNoNodes() const { return mMaxNoNodes; };
            
            // REVIEW_START: paging, step 1
            // Returns the number of nodes of the biggest atom compiled so far,
            // i.e. the smallest maximal number of nodes that the compiled
            // operation can be paged into
            size_t largestAtom() const { return mLargestAtom; };
            
            // Returns, per page, the nodes that the page shares with the
            // pages before it. The join of a page's evaluations with the
            // evaluations of the pages before it agrees on these nodes.
            const Qinterfaces& interfaces() const { return mInterfaces; };
            
            // Returns the nodes of each page, e.g. for Qjoin::order(...)
            const Qinterfaces& pagesNodes() const { return mPagesNodes; };
            // REVIEW_END
            
            // Changes the maximal number of nodes per QUBO in the list and
            // rest the compiler object
            void maxNoNodes(size_t maxNoNodes) {
                mMaxNoNodes = maxNoNodes;
                reset();
            };
            
        protected:
            // REVIEW_START: paging, step 1
            // Adds a Q cell operation, as one atom or as the atoms of its
            // QUBO tables, depending on the granularity
            void add(const QcellOp& cellOp);

            // Adds an atom to the page under construction, starting a new
            // page when the atom doesn't fit
            void addAtom(const Qubo& atom);
            
            // Adds the page under construction to the list of pages, unless
            // the page is empty
            void flush();
            // REVIEW_END
        private:
            Qubos mQubos;       // Compiled array of QUBO objects
            size_t mMaxNoNodes; // The maximum of number of nodes in any QUBO
            Granularity mGranularity = cCell; // REVIEW: paging, step 4
            // REVIEW_START: paging, step 1
            Qubo   mPage = Qubo();  // The page under construction
            size_t mLargestAtom = 0;// Nodes of the biggest atom compiled
            Qinterfaces mInterfaces;// Nodes shared with the pages before
            Qinterfaces mPagesNodes;// The nodes of each page
            Qnames mPageNodes;      // Nodes of the page under construction
            Qnames mSeenNodes;      // Nodes of all the pages before
            // REVIEW_END
        };
    };
};
#endif /* QuboCompiler_h */
