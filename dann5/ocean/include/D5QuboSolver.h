//
//  D5QuboSolver.h
//  d5o
//
//  Created by Nebojsa Vojinovic on 2023-11-12.
//

#ifndef D5QuboSolver_h
#define D5QuboSolver_h
#pragma once

#include <pybind11/pybind11.h>

#include <Qsolver.h>
#include <Qubo.h>
#include <QuboAnalyzer.h>
#include <QuboSolver.h> // REVIEW: paging, step 3

namespace dann5 {
	namespace ocean {
        // Qubo solver ia a quantum annealing simulator and a specialization of
        //  a Quantum analyzer. It evaluates solutions for a given QUBO.
		class D5QuboSolver : public Qsolver, public QuboAnalyzer,
                             public QuboSolver // REVIEW: paging, step 3
		{
		public:
            // a shared pointer to a specific dann5 qubo solver
            typedef shared_ptr<D5QuboSolver> Sp;

            // Defual construtor with optinal flag to process just evaluations
            // with the lowest energy. When lowest is 'false' the solver will
            // process all the evaluation regardless of their evaluated energy
            D5QuboSolver(bool lowest = true);
            
            // Initialize quantum solver simulator with a qubo problem to be
            // solved. Optionally specify if solver should return just the
            // qubo function minimum, i.e. quantum evaluations with lowest
            // assessed energy
			D5QuboSolver(const Qubo& qubo, bool lowest = true);

            // REVIEW_START: paging, step 3
            // An exhaustive search runs 2^nodes times, so what limits this
            // solver is the time a problem takes, and its capacity is the
            // nodes that fit into its time budget.
            //
            // Measured: 25 nodes take about 0.6 s, 29 about 13 s and 31
            // about 50 s, and every node doubles the time. So
            //      nodes = cBudgetNodes + log2(seconds / cBudgetSeconds)
            // The constants are a measurement, not a law: a machine twice as
            // fast solves one node more in the same time. The "Capacity"
            // section of the paging unit test prints this machine's curve, so
            // that they can be measured again.
            constexpr static const size_t cBudgetNodes = 29;
            constexpr static const double cBudgetSeconds = 13;

            // The nodes an exhaustive search gets through in the given time
            static size_t NodesFor(double seconds);

            // The time budget of a problem, in seconds; 15 s by default
            double timeBudget() const { return mTimeBudget; };
            void timeBudget(double seconds)
                        { mTimeBudget = seconds; mCapacity = cNoLimit; };

            // The biggest problem this solver takes: the nodes of its time
            // budget, unless a capacity was set
            virtual size_t capacity() const;
            void capacity(size_t nodesNo) { mCapacity = nodesNo; };

            // Reports the lowest energy of the last solution
            virtual string report() const;
            // REVIEW_END
            
            // destructor
			~D5QuboSolver();

            // Returns quantum evaluations for a given quantum statement,
            // Depending on the solver initialization, the returned quantum
            // evaluations can be just those with lowes assessed energy, or
            // the full set of all evaluations.
            virtual Qevaluations solution(const Qstatement&);

            // Returns quantum evaluations for a given QUBO,
            // Depending on the solver initialization, the returned quantum
            // evaluations can be just those with lowes assessed energy, or
            // the full set of all evaluations.
            virtual Qevaluations solution(const Qubo&);

            // Returns quantum evaluations
            const Qevaluations& solution() const { return mSolution; };

            // returns minimal evaluated energy
            double minEnergy() const { return mMinEnergy; };

            // "no valid solution" signal
            // Returns false when the last solved statement has no valid
            // solution, i.e. the lowest found energy is higher than the
            // energy every rule-satisfying assignment must have. The
            // lowest-energy samples are still returned by solution(), as
            // they are the best answer for optimization problems with soft
            // constraints; check valid() before treating them as exact.
            // Validity is known only when a statement is solved; for
            // solution(const Qubo&) it stays true, as the expected energy of
            // a raw qubo isn't known.
            virtual bool valid() const { return mValid; };

            // Returns the energy a valid solution of the last solved
            // statement must have, or max double when it isn't known
            double validEnergy() const { return mValidEnergy; };

            // reset solutions and assessed minimum energy, 
            // calls Qanalyzer::reset() to reset qubo, and nodes and branches
            // of analyses
            virtual void reset();

        protected:
            // runs solve algorith across multiple threads
			virtual void solve();

		private:
			static const double cMaxEnergy; // numeric_limits<double>::max()

            // SampleElement coresponds to a QUBO node
			struct SampleElement
			{
                // A coresponding a QUBO node, i.e. a QUBO linear element
                QuboAnalyzer::Node* pNode = nullptr;
                // The list of energies weights between this and all previous
                // elements (nodes) in a sample, i.e. a list of energy weight of
                // branches between this and all previous nodes concluding with
                // weight energy of this node
				vector<double>	nodesEnergy;
                // The SampleElement value in a sample
				Qvalue	value = 0;
                // The total energy of this element is calcualted based on
                // values of this and previous SampleElement's (nodes) within the
                // sample and coresponding energies contained in nodesEnergy
				double	valuesXenergySum = cMaxEnergy;
			};
            
            // Returns a pointer to a head SampleElement array (created sample),
            // where eachSampleElement instance corresponds to one of the nodes in
            // the assigned QUBO. The SampleElement value will be initialized to
            // provided init value.
			inline SampleElement* createSample(Qvalue init = 0);

            // implementation of quantume solve algorithm
			friend class Qsolve;

			bool	        mLowest;    // Return only evaluations with minimal energy
            // REVIEW_START: paging, step 3
            double          mTimeBudget = 15;      // seconds per problem
            size_t          mCapacity = cNoLimit;  // set, or from the budget
            // REVIEW_END
			double      	mMinEnergy; // Minimal evaluated energy
            Qevaluations	mSolution;  // Solution evaluations
            // "no valid solution" signal
            bool            mValid;       // false, if no valid solution found
            double          mValidEnergy; // energy of a valid solution, or
                                          // cMaxEnergy when it isn't known
		};
	};
};

#endif /* D5QuboSolver_h */
