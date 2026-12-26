#include "UTest.h"

#include <fstream>
#include <thread>
#include <utility>
#include <future>
#include <string>
#include <filesystem>
// REVIEW_START: independent test sections
#include <vector>
#include <algorithm>
#include <sstream>
#include <Qop.h>
// REVIEW_END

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
	// REVIEW_START: per-section baseline comparison
	// the status now starts with "OK" and lists the sections on the lines
	// after it, so check only its beginning
	// mPassed = (status == "OK");
	mPassed = (status.rfind("OK", 0) == 0);
	// REVIEW_END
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
	// REVIEW_START: independent test sections
	// every test module starts its output ids from 0, so its baseline doesn't
	// depend on which modules ran before it in the same process
	dann5::Qop::ResetIds();
	// REVIEW_END
	runAll(outFstream);
	outFstream.close();
	return compareBaseline(filePath);
}

// REVIEW_START: independent test sections
void UTest::section(ostream& out, const string& title)
{
	// same header text as the suites wrote before
	out << endl << " --- " << title << " ----" << endl;
	dann5::Qop::ResetIds();
}
// REVIEW_END

// REVIEW_START: per-section baseline comparison
// The old comparison went line by line through the whole file, so one extra
// or missing line made every following line differ, mismatches at the end of
// the file were not reported (the last range was never added), and timing
// lines could never match. It is kept below, commented out.
namespace
{
	// a part of a test log: the lines from one " --- <title> ----" header to
	// the next, with the file line number of each line
	struct Section
	{
		string title;
		vector<string> lines;
		vector<size_t> lineNos;
	};

	// true for a section header line written by UTest::section()
	bool isHeader(const string& line)
	{
		return line.size() > 9 && line.compare(0, 5, " --- ") == 0
			&& line.compare(line.size() - 5, 5, " ----") == 0;
	}

	// true for lines that differ on every run, e.g. "Running time: 96.18s"
	bool isTiming(const string& line)
	{
		return line.rfind("Running time:", 0) == 0
			|| line.rfind("Preparation time:", 0) == 0;
	}

	// reads a file into sections; lines before the first header form a
	// section titled "(start)"; timing lines are skipped
	vector<Section> readSections(ifstream& file)
	{
		vector<Section> sections(1);
		sections[0].title = "(start)";
		string line;
		size_t lineNo = 0;
		while (getline(file, line))
		{
			lineNo++;
			if (!line.empty() && line.back() == '\r') line.pop_back();
			if (isHeader(line))
			{
				Section next;
				next.title = line.substr(5, line.size() - 10);
				sections.push_back(next);
			}
			else if (!isTiming(line))
			{
				sections.back().lines.push_back(line);
				sections.back().lineNos.push_back(lineNo);
			}
		}
		// drop an empty "(start)" section
		if (sections[0].lines.empty() ||
			(sections[0].lines.size() == 1 && sections[0].lines[0].empty()))
			sections.erase(sections.begin());
		return sections;
	}

	// shortens a line for the report
	string clip(const string& line)
	{
		const size_t cMax = 160;
		return line.size() <= cMax ? line : line.substr(0, cMax) + " ...";
	}

	// REVIEW_START: compare solution blocks by content
	// A solved statement prints its solutions in an order that depends on the
	// solver, and a corrected baseline lists only the variables that matter
	// (e.g. 'x\\3b:5\\; z\\3b:0\\' without the helper '_<0\\...'). So runs of
	// solution lines are compared as sets: every baseline solution line must
	// match one log solution line that contains all of its entries, and every
	// log solution line must be matched. Other lines are compared as they are.
	// Baseline lines that start with "#!" are reviewer comments and ignored.

	// splits a solution line into its entries 'name\\value\\', sorted;
	// entries are separated by "; " (some lines miss the ';' or end with a
	// space, so ';' and ' ' are both accepted); returns an empty list if the
	// line is not a solution line
	vector<string> entries(const string& line)
	{
		vector<string> result;
		if (line.empty() || line[0] == ' ' || line[0] == '\t') return result;
		size_t at = 0;
		while (at < line.size())
		{
			while (at < line.size() && (line[at] == ';' || line[at] == ' '))
				at++;
			if (at == line.size()) break;
			size_t open = line.find('\\', at);
			if (open == string::npos || open == at
				|| line.find_first_of(" ;()=", at) < open)
				return vector<string>();
			size_t close = line.find('\\', open + 1);
			if (close == string::npos) return vector<string>();
			result.push_back(line.substr(at, close + 1 - at));
			at = close + 1;
			if (at < line.size() && line[at] != ';' && line[at] != ' ')
				return vector<string>();
		}
		sort(result.begin(), result.end());
		return result;
	}

	bool isSolutionLine(const string& line) { return !entries(line).empty(); }

	// one comparable item of a section: a text line or a run of solutions
	struct Item
	{
		bool solutions = false;
		vector<string> lines;		// one line for text, the run for solutions
		size_t firstNo = 0, lastNo = 0;	// file line numbers
	};

	vector<Item> items(const Section& section, bool baseline)
	{
		vector<Item> result;
		for (size_t at = 0; at < section.lines.size(); at++)
		{
			const string& line = section.lines[at];
			if (baseline && line.rfind("#!", 0) == 0) continue;
			bool solution = isSolutionLine(line);
			if (!(solution && !result.empty() && result.back().solutions))
			{
				result.push_back(Item());
				result.back().solutions = solution;
				result.back().firstNo = section.lineNos[at];
			}
			result.back().lines.push_back(line);
			result.back().lastNo = section.lineNos[at];
		}
		return result;
	}

	// compares two runs of solutions; returns "" if they match
	string compareSolutions(const Item& expected, const Item& actual)
	{
		vector<vector<string>> want, got;
		for (const string& line : expected.lines) want.push_back(entries(line));
		for (const string& line : actual.lines) got.push_back(entries(line));
		// the solver may print the same solution more than once; a solution
		// is counted once
		vector<string> wantLines(expected.lines);
		for (size_t w = want.size(); w-- > 1; )
			for (size_t h = 0; h < w; h++)
				if (want[h] == want[w])
				{
					want.erase(want.begin() + w);
					wantLines.erase(wantLines.begin() + w);
					break;
				}
		vector<string> gotLines(actual.lines);
		for (size_t g = got.size(); g-- > 1; )
			for (size_t h = 0; h < g; h++)
				if (got[h] == got[g])
				{
					got.erase(got.begin() + g);
					gotLines.erase(gotLines.begin() + g);
					break;
				}
		vector<bool> matched(got.size(), false);
		for (size_t w = 0; w < want.size(); w++)
		{
			bool found = false;
			for (size_t g = 0; g < got.size() && !found; g++)
				if (!matched[g] && includes(got[g].begin(), got[g].end(),
											want[w].begin(), want[w].end()))
					matched[g] = found = true;
			if (!found)
				return "missing solution " + clip(wantLines[w]);
		}
		for (size_t g = 0; g < got.size(); g++)
			if (!matched[g])
				return "unexpected solution " + clip(gotLines[g]);
		return "";
	}

	// compares one section; returns "" if equal, otherwise a description
	string compareSection(const Section& expectedSection,
						  const Section& actualSection)
	{
		vector<Item> expected = items(expectedSection, true);
		vector<Item> actual = items(actualSection, false);
		size_t common = min(expected.size(), actual.size());
		size_t count = 0;
		string ranges, firstReport;
		for (size_t at = 0; at < common; at++)
		{
			const Item& e = expected[at];
			const Item& a = actual[at];
			string why;
			if (e.solutions != a.solutions)
				why = "expected: " + clip(e.lines[0]) + "\n        actual:   "
					+ clip(a.lines[0]);
			else if (e.solutions)
				why = compareSolutions(e, a);
			else if (e.lines[0] != a.lines[0])
				why = "expected: " + clip(e.lines[0]) + "\n        actual:   "
					+ clip(a.lines[0]);
			if (why.empty()) continue;
			count++;
			ranges += (ranges.empty() ? "" : ", ") + to_string(a.firstNo)
				+ (a.firstNo == a.lastNo ? "" : "-" + to_string(a.lastNo));
			if (firstReport.empty()) firstReport = why;
		}
		if (count == 0 && expected.size() == actual.size())
			return "";

		ostringstream report;
		report << "FAILED";
		if (count > 0)
			report << ", " << count << " item(s) differ (log lines " << ranges
				   << ")";
		if (expected.size() != actual.size())
			report << ", " << actual.size() << " items instead of "
				   << expected.size();
		if (!firstReport.empty())
			report << "\n        " << firstReport;
		else if (actual.size() > common)
			report << "\n        extra:    " << clip(actual[common].lines[0]);
		else
			report << "\n        missing:  " << clip(expected[common].lines[0]);
		return report.str();
	}
	// REVIEW_END

	/* REVIEW_START: compare solution blocks by content (line-by-line version)
	// compares one section; returns "" if equal, otherwise a description
	string compareSection(const Section& expected, const Section& actual)
	{
		size_t common = min(expected.lines.size(), actual.lines.size());
		string ranges;
		size_t first = common, start = 0, count = 0;
		bool inRange = false;
		for (size_t at = 0; at <= common; at++)
		{
			bool differs = at < common && expected.lines[at] != actual.lines[at];
			if (differs)
			{
				count++;
				if (first == common) first = at;
				if (!inRange) { start = at; inRange = true; }
			}
			else if (inRange)
			{
				size_t from = actual.lineNos[start], to = actual.lineNos[at - 1];
				ranges += (ranges.empty() ? "" : ", ") + to_string(from)
					+ (from == to ? "" : "-" + to_string(to));
				inRange = false;
			}
		}
		if (count == 0 && expected.lines.size() == actual.lines.size())
			return "";

		ostringstream report;
		report << "FAILED";
		if (count > 0)
			report << ", " << count << " line(s) differ (log lines " << ranges
				   << ")";
		if (expected.lines.size() != actual.lines.size())
			report << ", " << actual.lines.size() << " lines instead of "
				   << expected.lines.size();
		if (first < common)
			report << "\n        expected: " << clip(expected.lines[first])
				   << "\n        actual:   " << clip(actual.lines[first]);
		else if (actual.lines.size() > common)
			report << "\n        extra:    " << clip(actual.lines[common]);
		else
			report << "\n        missing:  " << clip(expected.lines[common]);
		return report.str();
	}
	REVIEW_END */
}

string UTest::compareBaseline(const string& filePath)
{
	string baselineFilePath("test//" + filePrefix() + "_baseline.txt");
	ifstream baselineFstream(baselineFilePath);
	// A missing baseline is an error; create the baseline by reviewing the
	// test log and copying it to the file.
	if (!baselineFstream.is_open())
		return "ERROR: baseline " + baselineFilePath + " not found! Review "
				+ filePath + " and copy it to the baseline file to create it.";
	ifstream logFstream(filePath);
	if (!logFstream.is_open())
		return "ERROR: input " + filePath + " could not opened!";

	vector<Section> expected = readSections(baselineFstream);
	vector<Section> actual = readSections(logFstream);

	// report every section of the log, matched to the baseline by its title
	ostringstream report;
	size_t failed = 0;
	vector<bool> used(expected.size(), false);
	for (const Section& section : actual)
	{
		string result = "FAILED, not in the baseline";
		for (size_t at = 0; at < expected.size(); at++)
		{
			if (used[at] || expected[at].title != section.title) continue;
			used[at] = true;
			result = compareSection(expected[at], section);
			if (result.empty()) result = "OK";
			break;
		}
		if (result != "OK") failed++;
		report << "\n    " << section.title << ": " << result;
	}
	for (size_t at = 0; at < expected.size(); at++)
		if (!used[at])
		{
			failed++;
			report << "\n    " << expected[at].title
				   << ": FAILED, missing from the test log";
		}

	size_t total = actual.size() + count(used.begin(), used.end(), false);
	string summary = failed == 0
		? "OK, all " + to_string(total) + " sections match the baseline"
		: "ERROR: " + to_string(failed) + " of " + to_string(total)
			+ " sections differ from " + baselineFilePath;
	return summary + report.str();
}
// REVIEW_END

/* REVIEW_START: per-section baseline comparison (old comparison)
string UTest::compareBaseline(const string& filePath)
{
	string baselineFilePath("test//" + filePrefix() + "_baseline.txt");
	ifstream baselineFstream;
	baselineFstream.open(baselineFilePath);
	// A missing baseline used to count as a pass, so a renamed or deleted
	// baseline file silently disabled the test. It's an error now; create
	// the baseline by reviewing the test log and copying it to the file.
	if(!baselineFstream.is_open())
		return "ERROR: baseline " + baselineFilePath + " not found! Review "
				+ filePath + " and copy it to the baseline file to create it.";
	else
	{
		ifstream logFstream;
		logFstream.open(filePath);
		if (!logFstream.is_open())
		{
			baselineFstream.close();
			return "ERROR: input " + filePath + " could not opened!";
		}
		string baseline, logline;
		size_t lineCounter = 0, previousCounter = -1, startCounter = -1;
		string errorLines("");
		while (getline(baselineFstream, baseline) && getline(logFstream, logline))
		{
			lineCounter++;
			if (baseline != logline)
			{
				previousCounter = lineCounter;
				if(startCounter == -1)
					startCounter = lineCounter;
			}
			else if (startCounter != -1)
			{
				if(previousCounter == startCounter)
					errorLines += to_string(startCounter) + ", ";
				else
					errorLines += to_string(startCounter) + "-" + to_string(previousCounter) + ", ";
				previousCounter = -1;
				startCounter = -1;
			}
		}
		if (errorLines != "")
			return "ERROR: lines " + errorLines;
		if(!baselineFstream.eof())
			return "ERROR: file " + baselineFilePath + " @ line " + to_string(lineCounter);
		else
		{
			getline(logFstream, logline);
			if (!logFstream.eof())
				return "ERROR: file " + filePath + " @ line " + to_string(lineCounter);
		}
	}

	return "OK";
}
REVIEW_END */
