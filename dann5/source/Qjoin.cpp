#include <Qjoin.h>

#include <algorithm>

using namespace dann5;

/**** Qjoin ****/
void Qjoin::add(const Qevaluations& page)
{
    mPages++;
    if (mPages == 1)
        mJoined = page;         // the first page is the join
    else if (mJoined.size() == 0)
        return;                 // nothing is left to join the page with
    else
    {
        Qevaluations joined = mJoined + page;
        if (joined.size() == 0)
        {   // the page has no solution in common with the pages before it, so
            // the statement has no solution: keep the best they could do
            mEmptyAt = mPages;
            mJoined.clear();
            return;
        }
        mJoined = joined;
    }
    dedup();
    prune();
    if (mJoined.size() > mPeak)
        mPeak = mJoined.size();
    if (mJoined.size() > mLimit)
    {   // keep the evaluations of the lowest energy; a solution can be lost
        sort(mJoined.begin(), mJoined.end(),
             [](const Qevaluation& left, const Qevaluation& right)
                { return left.energy() < right.energy(); });
        mJoined.resize(mLimit);
        mOverflowed = true;
    }
    if (mJoined.size() == 0)
        mEmptyAt = mPages;      // a page without evaluations of its own
    else
        mCompromise = mJoined;
}

void Qjoin::dedup()
{
    Qevaluations evaltns;
    set<string> samples;
    for (auto evltn : mJoined)
    {
        string sample("");
        for (auto element : evltn.sample())
            sample += element.first + "="
                        + to_string(int(element.second)) + ";";
        if (samples.find(sample) != samples.end())
            continue;           // the same assignment has been joined already
        samples.insert(sample);
        evaltns.push_back(evltn);
    }
    mJoined = evaltns;
}

void Qjoin::prune()
{
    double lowest = energy();
    if (lowest == Qevaluation::cOoRenergy)
        return;
    // the energies are sums of the pages' energies, so compare them with a
    // tolerance for the rounding of their additions
    double limit = lowest + mTolerance + 1e-9;
    Qevaluations evaltns;
    for (auto evltn : mJoined)
        if (evltn.energy() <= limit)
            evaltns.push_back(evltn);
    mJoined = evaltns;
}

double Qjoin::energy() const
{
    double lowest = Qevaluation::cOoRenergy;
    for (auto evltn : mJoined)
        if (evltn.energy() < lowest)
            lowest = evltn.energy();
    return lowest;
}

void Qjoin::reset()
{
    mJoined.clear(); mCompromise.clear();
    mPages = 0; mEmptyAt = 0; mPeak = 0; mOverflowed = false;
}

vector<size_t> Qjoin::order(const Qinterfaces& pagesNodes)
{
    size_t size = pagesNodes.size();
    vector<size_t> order;
    vector<bool> joined(size, false);
    if (size == 0) return order;
    // A compiler emits the pages of a statement in the order of its cells,
    // e.g. the columns of a product, and a column shares its carries with the
    // column after it. That order is already a good one, so it is kept: the
    // next page is the first one that still shares a node with the pages
    // joined, and only when none of them does, i.e. when a statement of a
    // block has ended, does the first page that is left start a new chain.
    order.push_back(0);
    joined[0] = true;
    Qnames nodes = pagesNodes[0];
    for (size_t added = 1; added < size; added++)
    {
        size_t next = size;
        for (size_t at = 0; at < size && next == size; at++)
        {
            if (joined[at]) continue;
            for (auto node : pagesNodes[at])
                if (nodes.find(node) != nodes.end())
                {
                    next = at;  // the first page that shares a node
                    break;
                }
        }
        if (next == size)
            for (size_t at = 0; at < size && next == size; at++)
                if (!joined[at]) next = at; // a page that shares nothing
        order.push_back(next);
        joined[next] = true;
        nodes.insert(pagesNodes[next].begin(), pagesNodes[next].end());
    }
    return order;
}
