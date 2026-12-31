//
//  PageSolver.cpp
//  d5
//
//  Created by Nebojsa Vojinovic on 2026-12-29.
//

#include <PageSolver.h>

#include <chrono>
#include <stdexcept>

using namespace dann5;
using namespace std::chrono;

/**** Page solver ****/
void PageSolver::reset()
{
    mPages.clear();
    mJoin.reset();
    mJoinTime = 0;
    mValid = true;
    mRefused = false;
    mRefusal.clear();
}

Qevaluations PageSolver::solution(const Qstatement& statement)
{
    reset();
    mRepagings = 0;
    size_t capacity = pageCapacity();
    while (true)
    {
        solvePages(page(statement, capacity));
        if (!mRefused)
            break;
        // The solver of the pages refused a page, e.g. a quantum processor
        // could not embed it. A page is not cut, as a branch split between
        // two pages has no meaning, so the statement is paged again with a
        // smaller capacity - unless its pages are already single atoms.
        size_t smaller = capacity / 2;
        if (smaller < largestAtom())
            smaller = largestAtom();
        if (smaller >= capacity)
            throw logic_error("ERROR @PageSolver: the smallest page of this"
                " statement has " + to_string(largestAtom())
                + " " + unit() + ", which is above the page capacity of "
                + to_string(capacity)
                + (mRefusal.empty() ? string("") : ". " + mRefusal));
        capacity = smaller;
        size_t repagings = mRepagings + 1;
        reset();
        mRepagings = repagings;
    }
    return mJoin.evaluations();
}

void PageSolver::solvePages(size_t pagesNo)
{
    vector<size_t> order = this->order();
    if (order.size() != pagesNo)
    {   // without an order of its own, the pages are solved as they are split
        order.clear();
        for (size_t at = 0; at < pagesNo; at++) order.push_back(at);
    }
    for (size_t at = 0; at < order.size(); at++)
    {
        if (!solvePage(order[at]))
        {   // the page was refused, or it has no solution of its own
            mValid = false;
            return;
        }
        if (!mJoin.solved())
        {   // the page has no solution in common with the pages before it, so
            // the statement has no solution; Qjoin::compromise() is the best
            // the pages before it could do
            mValid = false;
            return;
        }
    }
    mValid = mJoin.solved();
}

bool PageSolver::solvePage(size_t at)
{
    Qpage page;
    page.nodesNo = pageNodesNo(at);
    // REVIEW: circuit paging - what an empty page is, is the page's to say
    //if (page.nodesNo == 0)
    if (pageIsEmpty(at))
        return true;            // an empty page has nothing to solve
    if (!pageFits(at))
    {   // the solver of the pages tells that it cannot solve the page
        mRefused = true;
        return false;
    }
    page.branchesNo = pageBranchesNo(at);
    Qevaluations evaluations;
    auto started = steady_clock::now();
    try
    {
        evaluations = pageSolution(at);
    }
    catch (const exception& refused)
    {   // a solver that can refuse a page only by throwing, e.g.
        // D5ElimSolver when the page's elimination width is above cMaxWidth
        mRefused = true;
        mRefusal = refused.what();
        return false;
    }
    page.milliseconds = size_t(duration_cast<milliseconds>(
                                    steady_clock::now() - started).count());
    page.evaluationsNo = evaluations.size();
    page.energy = evaluations.size() > 0 ? evaluations[0].energy() : 0;
    page.report = pageReport();
    mPages.push_back(page);
    if (evaluations.size() == 0)
        return false;
    auto joining = steady_clock::now();
    mJoin.add(evaluations);
    mJoinTime += size_t(duration_cast<milliseconds>(
                                    steady_clock::now() - joining).count());
    return true;
}

size_t PageSolver::pagesTime() const
{
    size_t milliseconds = 0;
    for (auto& page : mPages) milliseconds += page.milliseconds;
    return milliseconds;
}

string PageSolver::report() const
{
    size_t biggest = 0;
    for (auto& page : mPages)
        if (page.nodesNo > biggest) biggest = page.nodesNo;
    // REVIEW: circuit paging - a page is measured in this solver's unit
    string report = to_string(mPages.size()) + " page(s) of no more than "
                    + to_string(pageCapacity() == cNoLimit
                                ? biggest : pageCapacity()) + " " + unit()
                    + ", the biggest of " + to_string(biggest) + " " + unit()
                    + ", joined in " + to_string(mJoin.peak())
                    + " evaluation(s)";
    if (mJoin.overflowed()) report += " (the join overflowed)";
    if (!mValid && mJoin.emptyAt() > 0)
        report += ", no solution: the join was empty at page "
                  + to_string(mJoin.emptyAt());
    if (mRepagings > 0)
        report += ", paged again " + to_string(mRepagings) + " time(s)";
    // REVIEW_START: durations out of the report
    //report += ", " + to_string(pagesTime()) + " ms solving and "
    //          + to_string(mJoinTime) + " ms joining";
    // REVIEW_END
    return report;
}

// REVIEW_START: durations out of the report
string PageSolver::timing() const
{
    return to_string(pagesTime()) + " ms solving and "
           + to_string(mJoinTime) + " ms joining";
}
// REVIEW_END
