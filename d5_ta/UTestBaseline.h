#pragma once
//
//  UTestBaseline.h
//  d5_ta
//
// The comparison of a test log with its baseline, moved out of UTest.cpp into
// classes so it can be reused, e.g. by a future Python test runner.
//

#ifndef UTestBaseline_h
#define UTestBaseline_h

#include <iostream>
#include <string>
#include <vector>

using namespace std;

namespace dann5test
{
    // One section of a test log or baseline: the lines from one
    // " --- <title> ----" header line (written by UTest::section()) to the
    // next, with the file line number of each line. Timing lines are not kept.
    class Section
    {
    public:
        // Creates an empty section with a title
        Section(const string& title);

        // Reads a test log or baseline into sections. Lines before the first
        // header form a section titled "(start)", which is dropped if empty.
        static vector<Section> Read(istream& file);

        // Returns true for a section header line " --- <title> ----"
        static bool IsHeader(const string& line);

        // Returns true for a line that differs on every run, e.g.
        // "Running time: 96.18s"
        static bool IsTiming(const string& line);

        // Adds a line with its file line number
        void add(const string& line, size_t lineNo);

        // Returns the section's title
        const string& title() const { return mTitle; };

        // Returns the number of lines
        size_t size() const { return mLines.size(); };

        // Returns the line at a position
        const string& line(size_t at) const { return mLines[at]; };

        // Returns the file line number of the line at a position
        size_t lineNo(size_t at) const { return mLineNos[at]; };

    private:
        string          mTitle;     // section title
        vector<string>  mLines;     // section lines
        vector<size_t>  mLineNos;   // file line number of each line
    };

    // One comparable item of a section: a text line, or a run of solution
    // lines. A solved statement prints its solutions in an order that depends
    // on the solver, and a corrected baseline lists only the variables that
    // matter (e.g. 'x\3b:5\; z\3b:0\' without the helper '_<0\...'). So a run
    // of solution lines is compared as a set: every baseline solution line
    // must match one log solution line that contains all of its entries, and
    // every log solution line must be matched; a solution printed twice is
    // counted once. Text lines are compared as they are.
    // In a baseline, lines starting with "#!" are reviewer comments and are
    // ignored; after "#! NO EXACT SOLUTION" the next run of solutions is not
    // compared (the solver's best compromise depends on the solver).
    class SectionItem
    {
    public:
        // Splits a section into its items; isBaseline enables "#!" comments
        static vector<SectionItem> Items(const Section& section, bool isBaseline);

        // Returns the entries 'name\value\' of a solution line, sorted, or an
        // empty list if the line is not a solution line. Entries are separated
        // by "; " (some lines miss the ';' or end with a space, so ';' and ' '
        // are both accepted); solution lines of a multi-statement block start
        // with a space and separate the statements with two spaces.
        static vector<string> Entries(const string& line);

        // Returns a line shortened for a report
        static string Clip(const string& line);

        // Returns true if this item is a run of solution lines
        bool isSolutions() const { return mSolutions; };

        // Returns true if this run of solutions is not compared
        bool isUnchecked() const { return mUnchecked; };

        // Returns the first line of this item
        const string& firstLine() const { return mLines[0]; };

        // Returns the file line numbers of the first and the last line
        size_t firstLineNo() const { return mFirstNo; };
        size_t lastLineNo() const { return mLastNo; };

        // Compares this (expected) item with an actual item; returns "" if
        // they match, otherwise a description of the first difference
        string compare(const SectionItem& actual) const;

    private:
        // Compares this run of solutions with an actual run; "" if they match
        string compareSolutions(const SectionItem& actual) const;

        // Returns the entries of the lines, each solution once, and the lines
        static void Distinct(const vector<string>& lines,
                             vector<vector<string>>& entries,
                             vector<string>& distinctLines);

        bool            mSolutions = false; // a run of solution lines
        bool            mUnchecked = false; // solutions not compared
        vector<string>  mLines;             // one line, or the run of solutions
        size_t          mFirstNo = 0;       // file line number of the first line
        size_t          mLastNo = 0;        // file line number of the last line
    };

    // Compares a test log with its baseline section by section. Sections are
    // matched by title; for a failing section the report shows the differing
    // log line ranges and the first difference.
    class BaselineComparator
    {
    public:
        // Compares the test log file with the baseline file
        BaselineComparator(const string& logPath, const string& baselinePath);

        // Compares a test log with a baseline, both already read; the baseline
        // path is only used in the report
        BaselineComparator(istream& log, istream& baseline,
                           const string& baselinePath);

        // Returns true if no exact section differs from the baseline; a
        // difference in a compromise section is only a warning
        bool passed() const { return mPassed; };

        // Returns the number of compromise sections that differ (warnings)
        size_t warnings() const { return mWarnings; };

        // Returns true for the title of a compromise section, one ending with
        // ": compromise" (see UTestSection.h)
        static bool IsCompromise(const string& title);

        // Returns "OK, all N sections match the baseline", "OK, ... W
        // warning(s) in compromise sections" or "ERROR: ...", followed by one
        // line per section: OK, FAILED (an error) or WARNING
        const string& report() const { return mReport; };

        // Compares one expected section with an actual section; returns "" if
        // they match, otherwise "FAILED, ..." with the details
        static string CompareSection(const Section& expected, const Section& actual);

    private:
        // Compares the read sections and sets the report
        void compare(const vector<Section>& expected,
                     const vector<Section>& actual, const string& baselinePath);

        bool    mPassed = false;    // no exact section differs
        size_t  mWarnings = 0;      // compromise sections that differ
        string  mReport;            // the comparison report
    };
};

#endif // UTestBaseline_h
