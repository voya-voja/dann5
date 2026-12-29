// REVIEW_START: exact variable elimination solver (new file)
#include <D5ElimSolver.h>
#include <QuboCompiler.h>
#include <D5QuboSolver.h>

#include <algorithm>
#include <limits>
#include <map>
#include <set>
#include <stdexcept>
#include <functional>

using namespace dann5;
using namespace dann5::ocean;

namespace
{
    // tolerance for floating point sums of QUBO coefficients
    const double cTolerance = 1e-7;

    // A table of energies over a set of nodes: bit k of a table index is the
    // value of node vars[k]
    struct Factor
    {
        vector<size_t> vars;
        vector<double> table;
    };

    // What eliminating one node leaves for the walk back: the node's
    // neighbours (scope, the node itself is the top bit of an index) and the
    // sum of all terms that contained the node
    struct Bucket
    {
        size_t node = 0;
        vector<size_t> scope;   // neighbours, then the node itself
        vector<double> table;   // 2^scope.size() energies
    };

    // Index of 'factor' for an assignment 'at' of 'scope' (bit k = scope[k])
    size_t indexIn(const Factor& factor, const vector<size_t>& positions, size_t at)
    {
        size_t index = 0;
        for (size_t k = 0; k < positions.size(); k++)
            if ((at >> positions[k]) & 1)
                index |= (size_t(1) << k);
        return index;
    }

    // Nodes in elimination order: the node with the fewest neighbours first,
    // ties broken by the fewest new couplings (fill-in) its elimination adds
    vector<size_t> eliminationOrder(vector<set<size_t>> adjacency)
    {
        size_t count = adjacency.size();
        vector<bool> done(count, false);
        vector<size_t> order;
        order.reserve(count);
        for (size_t step = 0; step < count; step++)
        {
            size_t best = count, bestDegree = 0, bestFill = 0;
            for (size_t node = 0; node < count; node++)
            {
                if (done[node]) continue;
                size_t degree = adjacency[node].size();
                if (best != count && degree > bestDegree) continue;
                size_t fill = 0;
                for (size_t a : adjacency[node])
                    for (size_t b : adjacency[node])
                        if (a < b && adjacency[a].count(b) == 0) fill++;
                if (best == count || degree < bestDegree
                    || (degree == bestDegree && fill < bestFill))
                {
                    best = node; bestDegree = degree; bestFill = fill;
                }
            }
            done[best] = true;
            order.push_back(best);
            // connect the neighbours, then remove the node
            for (size_t a : adjacency[best])
            {
                adjacency[a].erase(best);
                for (size_t b : adjacency[best])
                    if (a != b) adjacency[a].insert(b);
            }
            adjacency[best].clear();
        }
        return order;
    }
}

void dann5::ocean::RegisterSolvers()
{
    Qsolver::Register("exhaustive",
        []() { return Qsolver::Sp(new D5QuboSolver()); });
    Qsolver::Register("elim",
        []() { return Qsolver::Sp(new D5ElimSolver()); });
}

D5ElimSolver::D5ElimSolver(size_t capacity) // REVIEW: paging, step 3
    : mMinEnergy(numeric_limits<double>::max()), mValid(true),
      mValidEnergy(numeric_limits<double>::max()), mWidth(0),
      mCapacity(capacity) // REVIEW: paging, step 3
{
}

// REVIEW_START: paging, step 3
// Measured: 96 nodes in 0.5 s, 133 nodes in 3.5 s, i.e. the time doubles
// about every 14 nodes, as the elimination width grows with the problem
size_t D5ElimSolver::NodesFor(double seconds)
{
    if (seconds <= 0) return 0;
    double nodes = 133 + 14 * log2(seconds / 3.5);
    if (nodes < 1) return 1;
    return size_t(nodes);
}

string D5ElimSolver::report() const
{
    return "elimination width " + to_string(mWidth);
}
// REVIEW_END

D5ElimSolver::D5ElimSolver(const Qubo& qubo)
    : D5ElimSolver()
{
    solve(qubo);
}

D5ElimSolver::~D5ElimSolver()
{
}

Qevaluations D5ElimSolver::solution(const Qstatement& statement)
{
    reset();
    QuboCompiler compiler;
    statement.compile(compiler);
    solve(compiler.qubo());
    // same validity rule as D5QuboSolver: the finalized QUBO drops constant
    // terms, the compiler keeps the energy of an exact solution
    mValidEnergy = compiler.validEnergy();
    mValid = !mSolution.empty() && mMinEnergy <= mValidEnergy + 1e-6;
    compiler.addKnown(mSolution); // REVIEW: values of substituted nodes (bug 10)
    return mSolution;
}

Qevaluations D5ElimSolver::solution(const Qubo& qubo)
{
    reset();
    solve(qubo);
    return mSolution;
}

void D5ElimSolver::reset()
{
    mSolution.clear();
    mMinEnergy = numeric_limits<double>::max();
    mValid = true;
    mValidEnergy = numeric_limits<double>::max();
    mWidth = 0;
}

void D5ElimSolver::solve(const Qubo& qubo)
{
    // nodes and their indices
    vector<string> names;
    map<string, size_t> index;
    for (const auto& element : qubo)
        for (const string* pName : { &element.first.first, &element.first.second })
            if (index.find(*pName) == index.end())
            {
                index[*pName] = names.size();
                names.push_back(*pName);
            }
    size_t count = names.size();
    if (count == 0) throw logic_error("Error@D5ElimSolver: Nothing to solve!");

    // one factor per QUBO term, and the coupling graph
    vector<Factor> factors;
    vector<set<size_t>> adjacency(count);
    for (const auto& element : qubo)
    {
        size_t a = index[element.first.first], b = index[element.first.second];
        double weight = element.second;
        Factor factor;
        if (a == b)
        {
            factor.vars = { a };
            factor.table = { 0, weight };
        }
        else
        {
            factor.vars = { std::min(a, b), std::max(a, b) };
            factor.table = { 0, 0, 0, weight };
            adjacency[a].insert(b);
            adjacency[b].insert(a);
        }
        factors.push_back(factor);
    }

    // eliminate the nodes one by one
    vector<size_t> order = eliminationOrder(adjacency);
    vector<Bucket> buckets;
    buckets.reserve(count);
    double constant = 0;
    for (size_t node : order)
    {
        // all factors that contain the node
        vector<Factor> bucketFactors, rest;
        for (auto& factor : factors)
        {
            if (find(factor.vars.begin(), factor.vars.end(), node) != factor.vars.end())
                bucketFactors.push_back(std::move(factor));
            else
                rest.push_back(std::move(factor));
        }
        factors = std::move(rest);

        // the bucket's scope: the node's neighbours, then the node
        set<size_t> neighbours;
        for (const auto& factor : bucketFactors)
            for (size_t var : factor.vars)
                if (var != node) neighbours.insert(var);
        Bucket bucket;
        bucket.node = node;
        bucket.scope.assign(neighbours.begin(), neighbours.end());
        size_t width = bucket.scope.size();
        if (width > mWidth) mWidth = width;
        if (width > cMaxWidth)
            throw logic_error("Error@D5ElimSolver: elimination width "
                + to_string(width) + " exceeds " + to_string(cMaxWidth));
        bucket.scope.push_back(node);

        // the sum of the bucket's factors for every assignment of its scope
        size_t size = size_t(1) << bucket.scope.size();
        bucket.table.assign(size, 0);
        for (const auto& factor : bucketFactors)
        {
            vector<size_t> positions;
            for (size_t var : factor.vars)
                positions.push_back(size_t(find(bucket.scope.begin(),
                                    bucket.scope.end(), var) - bucket.scope.begin()));
            for (size_t at = 0; at < size; at++)
                bucket.table[at] += factor.table[indexIn(factor, positions, at)];
        }

        // the new factor over the neighbours: the lowest energy over the node
        Factor message;
        message.vars = vector<size_t>(bucket.scope.begin(), bucket.scope.end() - 1);
        size_t half = size >> 1;
        message.table.assign(half, 0);
        for (size_t at = 0; at < half; at++)
            message.table[at] = std::min(bucket.table[at], bucket.table[at | half]);
        if (message.vars.empty())
            constant += message.table[0];
        else
            factors.push_back(std::move(message));
        buckets.push_back(std::move(bucket));
    }
    for (const auto& factor : factors)     // factors without nodes, if any
        constant += factor.table[0];
    mMinEnergy = constant;

    // walk back: list every assignment that keeps the lowest energy in each
    // bucket (exactly the lowest-energy assignments)
    vector<Qvalue> values(count, 0);
    std::function<void(size_t)> walk = [&](size_t step)
    {
        if (step == 0)
        {
            Qevaluation evaluation;
            for (size_t node = 0; node < count; node++)
                evaluation.sample()[names[node]] = values[node];
            evaluation.energy() = mMinEnergy;
            mSolution.push_back(evaluation);
            return;
        }
        const Bucket& bucket = buckets[step - 1];
        size_t top = bucket.scope.size() - 1, context = 0;
        for (size_t k = 0; k < top; k++)
            if (values[bucket.scope[k]] == 1) context |= (size_t(1) << k);
        double e0 = bucket.table[context], e1 = bucket.table[context | (size_t(1) << top)];
        double lowest = std::min(e0, e1);
        if (e0 <= lowest + cTolerance)
        {
            values[bucket.node] = 0;
            walk(step - 1);
        }
        if (e1 <= lowest + cTolerance)
        {
            values[bucket.node] = 1;
            walk(step - 1);
        }
    };
    walk(buckets.size());
}
// REVIEW_END
