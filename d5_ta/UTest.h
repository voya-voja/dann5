#pragma once
// 
//  UTest.h
//  d5o_ta
//
//  Created by Nebojsa Vojinovic on 2024-04-13.
//

#ifndef UTest_h
#define UTest_h

#include <iostream>
#include <vector>
#include "UTestSection.h"
#include "UTestBaseline.h" // REVIEW: report a section as soon as it has run

using namespace std;

namespace dann5test
{
    // Unit test base class runs tests within separate thread
    // and output is saved into a specific .log file.
    // The ouput is compared with a content of the file with extension 
    // _baseline.log, if present.
    class UTest
    {
    public:
        UTest();
        // Creates a running thread to run the test and returns the status
        // message at the end
        string run();

        // override to execute all unit tests
        //virtual void runAll(ostream& out) = 0;
        // Runs all test sections in the order they were added: writes each
        // section's " --- <title> ----" header (see section()) and runs it
        virtual void runAll(ostream& out);

        // Returns the test sections, e.g. to run a single one by its title
        const vector<UTestSection::Sp>& sections() const { return mSections; };

        // Returns true if the last run() finished with "OK", i.e. the test
        // log matched the baseline file. Used by d5_ut to set its exit code.
        bool passed() const { return mPassed; };

    protected:
        // Provides a unique prefix of the test file name
        virtual string filePrefix() = 0;

        // Starts a test section: writes the " --- <title> ----" header line
        // (preceded by an empty line, as before) and restarts the output ids
        // of operations (Qop::ResetIds), so the section's helper node ids
        // don't depend on the sections before it. compareBaseline() uses the
        // header lines to compare and report each section separately.
        void section(ostream& out, const string& title);

        // Adds a test section; suites add their sections in their constructor
        void add(const UTestSection::Sp& pSection) { mSections.push_back(pSection); };

    private:
        static string mFileDirectory;   // default is 'test//log//'
        bool mPassed = false;           // status of the last run()
        vector<UTestSection::Sp> mSections; // REVIEW: the test sections

        // Runs the test, writing the output into the file provided by filePath.
        // The ouput is compared with a content of the file with extension
        // _baseline.txt, which has to be present. Returns the status message.
        string runTest(const string& filePath);

        // Compares the test log with the baseline section by section and
        // returns "OK ..." or "ERROR ...", followed by one line per section
        // with its result. For a failing section it shows the differing line
        // ranges and the first expected and actual lines. Timing lines
        // ("Running time:", "Preparation time:") are not compared.
        string compareBaseline(const string& filePath);

        // REVIEW_START: report a section as soon as it has run
        // Returns the path of this suite's baseline file
        string baselineFilePath()
                        { return "test//" + filePrefix() + "_baseline.txt"; };

        // Returns the baseline's sections
        vector<Section> baselineSections();

        // Reports a section that has just run: OK, or how it differs from the
        // baseline
        void reportSection(const vector<Section>& baseline,
                           const Section& actual);
        // REVIEW_END
    };
};

#endif // UTest_h
