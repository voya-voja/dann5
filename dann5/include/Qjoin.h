//
//  Qjoin.h
//  d5
//
//  Created by Nebojsa Vojinovic on 2026-12-29.
//

#ifndef Qjoin_h
#define Qjoin_h
#pragma once

#include <cstdint>
#include <set>
#include <vector>

#include <Qevaluation.h>

using namespace std;

namespace dann5 {
    // A set of node names, e.g. the nodes of one page of a paged statement
    typedef set<string> Qnames;

    // The node names of each page of a paged statement
    typedef vector<Qnames> Qinterfaces;

    // Joins the evaluations of the pages of a paged statement into the
    // evaluations of the whole statement.
    //
    // A quantum statement that doesn't fit a solver is split into pages, i.e.
    // sub-QUBOs of a limited number of nodes (QubosCompiler). Each page is
    // solved on its own and its evaluations are added here, one page at a
    // time: two evaluations join when they give the same value to every node
    // their pages share, and the joined evaluation's energy is the sum of
    // their energies (Qevaluation::operator+).
    //
    // When every page is solved for its lowest energy the join is exact: a
    // page of whole QUBO tables is at its lowest energy exactly when the page
    // is satisfied, so the join keeps the assignments that satisfy every page,
    // and its energy is the statement's valid energy. An empty join therefore
    // means the statement has no solution, and compromise() is then the best
    // the pages before it could do.
    //
    // A page solved by a quantum processor returns more than its lowest
    // energy, because an annealer's lowest sample is not always the ground
    // state. Such pages need a tolerance, i.e. an energy window to keep. The
    // join is then a best-first search rather than an exact method, as a
    // partial join of a higher energy is dropped before the pages that follow
    // it could show that it leads to the lowest total energy.
    class Qjoin
    {
    public:
        // No limit on the number of evaluations that a join keeps. Never
        // add to it: it is the biggest size there is, the same convention as
        // Qsolver::cNoLimit.
        constexpr static const size_t cNoLimit = SIZE_MAX;

        // Initializes a join with a limit on the number of evaluations it
        // keeps, and an energy window to keep above the lowest energy
        Qjoin(size_t limit = cNoLimit, double tolerance = 0)
            : mLimit(limit), mTolerance(tolerance) {};

        // Joins the evaluations of a page with the evaluations joined so far
        void add(const Qevaluations& page);

        // Returns the joined evaluations, i.e. the solutions of the whole
        // statement once every page has been added
        const Qevaluations& evaluations() const { return mJoined; };

        // Returns the last join that wasn't empty: the solutions of the whole
        // statement, or the best the pages could do when there is no solution
        const Qevaluations& compromise() const { return mCompromise; };

        // Returns true when the pages added so far still have solutions in
        // common
        bool solved() const { return mPages > 0 && mJoined.size() > 0; };

        // Returns the number of pages added
        size_t pages() const { return mPages; };

        // Returns the ordinal of the page that left the join empty, i.e. the
        // page with no solution in common with the pages before it, or 0 when
        // every page added so far joined
        size_t emptyAt() const { return mEmptyAt; };

        // Returns the number of evaluations of the biggest join so far, which
        // is what joining the pages in this order costs
        size_t peak() const { return mPeak; };

        // Returns true when a join was bigger than the limit, so evaluations
        // of a higher energy were dropped and a solution can be missing
        bool overflowed() const { return mOverflowed; };

        // Returns the lowest energy of the joined evaluations, or the out of
        // range energy when the join is empty
        double energy() const;

        // Resets the join into its initial state, keeping its settings
        void reset();

        // The number of evaluations that a join keeps; cNoLimit for all
        size_t limit() const { return mLimit; };
        void limit(size_t limit) { mLimit = limit; };

        // The energy window above the lowest energy that a join keeps
        double tolerance() const { return mTolerance; };
        void tolerance(double tolerance) { mTolerance = tolerance; };

        // Returns the order in which the pages with the given nodes should be
        // joined: the smallest page first, and then always the page sharing
        // the most nodes with the pages already joined, so that the joins
        // stay as small as they can. Two pages that share no node multiply,
        // while two that share nodes join only where they agree on them.
        static vector<size_t> order(const Qinterfaces& pagesNodes);

    protected:
        // Removes the evaluations with the same sample as one before them
        void dedup();

        // Removes the evaluations with an energy above the lowest energy of
        // the join plus the tolerance
        void prune();

    private:
        Qevaluations mJoined;     // the evaluations joined so far
        Qevaluations mCompromise; // the last join that wasn't empty
        size_t mPages = 0;        // the number of pages added
        size_t mEmptyAt = 0;      // the page that left the join empty
        size_t mPeak = 0;         // the evaluations of the biggest join
        size_t mLimit;            // the evaluations that a join keeps
        double mTolerance;        // the energy window that a join keeps
        bool   mOverflowed = false; // a join was bigger than the limit
    };
};

#endif /* Qjoin_h */