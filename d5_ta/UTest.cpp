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
	string filePath = mFileDirectory + filePrefix() +"_test.log";
	future<string> ret = async(&UTest::runTest, this, filePath);
	// keep the pass/fail status, so the caller doesn't have to parse text
	// return filePrefix() + "-test: " + ret.get();
	string status = ret.get();
	// the status now starts with "OK" and lists the sections on the lines
	// after it, so check only its beginning
	mPassed = (status.rfind("OK", 0) == 0);
	return filePrefix() + "-test: " + status;
}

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
	runAll(outFstream);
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
	string baselineFilePath("test//" + filePrefix() + "_baseline.txt");
	BaselineComparator comparator(filePath, baselineFilePath);
	return comparator.report();
}