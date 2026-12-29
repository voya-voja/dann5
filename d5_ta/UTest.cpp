#include "UTest.h"
#include "UTestBaseline.h"
 
#include <fstream>
#include <thread>
#include <utility>
#include <future>
#include <string>
#include <filesystem>
#include <vector>
#include <algorithm>
#include <sstream>
#include <Qop.h>

using namespace std;
using namespace dann5test;

string UTest::mFileDirectory = "test//log//";

UTest::UTest()
{
}

string UTest::run()
{
	// REVIEW: report a section as soon as it has run
	cout << filePrefix() << "-test: running " << mSections.size()
	     << " section(s) ..." << endl << flush;
	string filePath = mFileDirectory + filePrefix() +"_test.log";
	future<string> ret = async(&UTest::runTest, this, filePath);
	// keep the pass/fail status, so the caller doesn't have to parse text
	// return filePrefix() + "-test: " + ret.get();
	string status = ret.get();
	// the status now starts with "OK" and lists the sections on the lines
	// after it, so check only its beginning
	mPassed = (status.rfind("OK", 0) == 0);
	// REVIEW_START: report a section as soon as it has run
	// Every section has been reported already, so only the status of the
	// whole suite is returned, which is the report's first line
	size_t endOfStatus = status.find('\n');
	if (endOfStatus != string::npos) status = status.substr(0, endOfStatus);
	// REVIEW_END
	return filePrefix() + "-test: " + status;
}

// REVIEW_START: report a section as soon as it has run
// Returns the baseline's sections, so that a test section can be compared and
// reported as soon as it has run, rather than when the whole suite has
vector<Section> UTest::baselineSections()
{
    vector<Section> sections;
    ifstream baseline(baselineFilePath());
    if (baseline.is_open())
    {
        sections = Section::Read(baseline);
        baseline.close();
    }
    return sections;
}

// Reports a section that has just run: OK, or how it differs from the
// baseline. A section that the baseline doesn't have is reported, too, as the
// baseline then has to be regenerated.
void UTest::reportSection(const vector<Section>& baseline,
                          const Section& actual)
{
    string report("not in the baseline");
    for (const Section& expected : baseline)
        if (expected.title() == actual.title())
        {
            report = BaselineComparator::CompareSection(expected, actual);
            break;
        }
    bool compromise = BaselineComparator::IsCompromise(actual.title());
    cout << "    " << actual.title() << ": "
         << (report.empty() ? string("OK")
                            : (compromise ? "WARNING, " + report : report))
         << endl << flush;
}
// REVIEW_END

string UTest::runTest(const string& filePath)
{
	// the 'test//log//' directory is not in git (*.log files are ignored),
	// so create it, otherwise a fresh clone or CI can't write test logs
	std::error_code noThrow;
	std::filesystem::create_directories(mFileDirectory, noThrow);
	ofstream outFstream;
	outFstream.open(filePath);
	bool fo = outFstream.is_open();
	if (!fo)
		return "ERROR: " + filePath + " could not create!";
	// every test module starts its output ids from 0, so its baseline doesn't
	// depend on which modules ran before it in the same process
	dann5::Qop::ResetIds();
	// REVIEW_START: report a section as soon as it has run
	// Each section is written to the log and reported right away, so that a
	// long suite shows where it is; the status of the whole suite is still
	// the comparison of the whole log with the baseline.
	//runAll(outFstream);
	vector<Section> baseline = baselineSections();
	for (size_t at = 0; at < mSections.size(); at++)
	{
		const UTestSection::Sp& pSection = mSections[at];
		stringstream sectionStream;
		section(sectionStream, pSection->title());
		(*pSection)(sectionStream);
		outFstream << sectionStream.str() << flush;
		// a section read from the whole log ends with the empty line that
		// precedes the next section's header, so every section but the
		// last gets that line, too, and the two compare the same way
		bool isLast = at + 1 == mSections.size();
		stringstream readStream(sectionStream.str()
								+ (isLast ? "" : "\n"));
		vector<Section> ran = Section::Read(readStream);
		if (ran.size() == 1)
			reportSection(baseline, ran[0]);
	}
	// REVIEW_END
	outFstream.close();
	return compareBaseline(filePath);
}

void UTest::runAll(ostream& out)
{
	for (const UTestSection::Sp& pSection : mSections)
	{
		section(out, pSection->title());
		(*pSection)(out);
	}
}

void UTest::section(ostream& out, const string& title)
{
	// same header text as the suites wrote before
	out << endl << " --- " << title << " ----" << endl;
	dann5::Qop::ResetIds();
}

// The comparison moved into the classes Section, SectionItem and
// BaselineComparator in UTestBaseline.h/.cpp, so it can be reused, e.g. by a
// future Python test runner.
string UTest::compareBaseline(const string& filePath)
{
	string baselineFilePath(this->baselineFilePath()); // REVIEW: one source
	BaselineComparator comparator(filePath, baselineFilePath);
	return comparator.report();
}