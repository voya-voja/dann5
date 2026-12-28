#include "UTestBaseline.h"

#include <algorithm>
#include <fstream>
#include <sstream>

using namespace std;
using namespace dann5test;

/**** Section ****/

Section::Section(const string& title)
    : mTitle(title)
{
}

bool Section::IsHeader(const string& line)
{
    return line.size() > 9 && line.compare(0, 5, " --- ") == 0
        && line.compare(line.size() - 5, 5, " ----") == 0;
}

bool Section::IsTiming(const string& line)
{
    return line.rfind("Running time:", 0) == 0
        || line.rfind("Preparation time:", 0) == 0;
}

void Section::add(const string& line, size_t lineNo)
{
    mLines.push_back(line);
    mLineNos.push_back(lineNo);
}

vector<Section> Section::Read(istream& file)
{
    vector<Section> sections(1, Section("(start)"));
    string line;
    size_t lineNo = 0;
    while (getline(file, line))
    {
        lineNo++;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (IsHeader(line))
            sections.push_back(Section(line.substr(5, line.size() - 10)));
        else if (!IsTiming(line))
            sections.back().add(line, lineNo);
    }
    // drop an empty "(start)" section
    const Section& start = sections[0];
    if (start.size() == 0 || (start.size() == 1 && start.line(0).empty()))
        sections.erase(sections.begin());
    return sections;
}

/**** SectionItem ****/

vector<string> SectionItem::Entries(const string& line)
{
    vector<string> result;
    if (line.empty()) return result;
    size_t at = line.find_first_not_of(" \t");
    if (at == string::npos) return result;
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

string SectionItem::Clip(const string& line)
{
    const size_t cMax = 160;
    return line.size() <= cMax ? line : line.substr(0, cMax) + " ...";
}

vector<SectionItem> SectionItem::Items(const Section& section, bool isBaseline)
{
    vector<SectionItem> result;
    bool noExactSolution = false;
    for (size_t at = 0; at < section.size(); at++)
    {
        const string& line = section.line(at);
        // a statement without an exact solution prints the solver's best
        // compromise, whose printout depends on the solver: not compared
        if (isBaseline && line.rfind("#! NO EXACT SOLUTION", 0) == 0)
            noExactSolution = true;
        if (isBaseline && line.rfind("#!", 0) == 0) continue;
        bool solution = !Entries(line).empty();
        if (!(solution && !result.empty() && result.back().mSolutions))
        {
            SectionItem item;
            item.mSolutions = solution;
            item.mUnchecked = solution && noExactSolution;
            item.mFirstNo = section.lineNo(at);
            if (solution) noExactSolution = false;
            result.push_back(item);
        }
        result.back().mLines.push_back(line);
        result.back().mLastNo = section.lineNo(at);
    }
    return result;
}

void SectionItem::Distinct(const vector<string>& lines,
                           vector<vector<string>>& entries,
                           vector<string>& distinctLines)
{
    entries.clear();
    distinctLines.clear();
    for (const string& line : lines)
    {
        vector<string> lineEntries = Entries(line);
        if (find(entries.begin(), entries.end(), lineEntries) != entries.end())
            continue;   // the solver may print the same solution more than once
        entries.push_back(lineEntries);
        distinctLines.push_back(line);
    }
}

string SectionItem::compareSolutions(const SectionItem& actual) const
{
    vector<vector<string>> want, got;
    vector<string> wantLines, gotLines;
    Distinct(mLines, want, wantLines);
    Distinct(actual.mLines, got, gotLines);
    vector<bool> matched(got.size(), false);
    for (size_t w = 0; w < want.size(); w++)
    {
        bool found = false;
        for (size_t g = 0; g < got.size() && !found; g++)
            if (!matched[g] && includes(got[g].begin(), got[g].end(),
                                        want[w].begin(), want[w].end()))
                matched[g] = found = true;
        if (!found)
            return "missing solution " + Clip(wantLines[w]);
    }
    for (size_t g = 0; g < got.size(); g++)
        if (!matched[g])
            return "unexpected solution " + Clip(gotLines[g]);
    return "";
}

string SectionItem::compare(const SectionItem& actual) const
{
    if (mSolutions != actual.mSolutions)
        return "expected: " + Clip(firstLine()) + "\n        actual:   "
            + Clip(actual.firstLine());
    if (mSolutions && mUnchecked)
        return "";
    if (mSolutions)
        return compareSolutions(actual);
    if (firstLine() != actual.firstLine())
        return "expected: " + Clip(firstLine()) + "\n        actual:   "
            + Clip(actual.firstLine());
    return "";
}

/**** BaselineComparator ****/

BaselineComparator::BaselineComparator(const string& logPath,
                                       const string& baselinePath)
{
    ifstream baseline(baselinePath);
    // A missing baseline is an error; create the baseline by reviewing the
    // test log and copying it to the file.
    if (!baseline.is_open())
    {
        mReport = "ERROR: baseline " + baselinePath + " not found! Review "
                + logPath + " and copy it to the baseline file to create it.";
        return;
    }
    ifstream log(logPath);
    if (!log.is_open())
    {
        mReport = "ERROR: input " + logPath + " could not opened!";
        return;
    }
    compare(Section::Read(baseline), Section::Read(log), baselinePath);
}

BaselineComparator::BaselineComparator(istream& log, istream& baseline,
                                       const string& baselinePath)
{
    compare(Section::Read(baseline), Section::Read(log), baselinePath);
}

string BaselineComparator::CompareSection(const Section& expectedSection,
                                          const Section& actualSection)
{
    vector<SectionItem> expected = SectionItem::Items(expectedSection, true);
    vector<SectionItem> actual = SectionItem::Items(actualSection, false);
    size_t common = min(expected.size(), actual.size());
    size_t count = 0;
    string ranges, firstReport;
    for (size_t at = 0; at < common; at++)
    {
        string why = expected[at].compare(actual[at]);
        if (why.empty()) continue;
        count++;
        size_t from = actual[at].firstLineNo(), to = actual[at].lastLineNo();
        ranges += (ranges.empty() ? "" : ", ") + to_string(from)
            + (from == to ? "" : "-" + to_string(to));
        if (firstReport.empty()) firstReport = why;
    }
    if (count == 0 && expected.size() == actual.size())
        return "";

    ostringstream report;
    report << "FAILED";
    if (count > 0)
        report << ", " << count << " item(s) differ (log lines " << ranges << ")";
    if (expected.size() != actual.size())
        report << ", " << actual.size() << " items instead of " << expected.size();
    if (!firstReport.empty())
        report << "\n        " << firstReport;
    else if (actual.size() > common)
        report << "\n        extra:    " << SectionItem::Clip(actual[common].firstLine());
    else
        report << "\n        missing:  " << SectionItem::Clip(expected[common].firstLine());
    return report.str();
}

void BaselineComparator::compare(const vector<Section>& expected,
                                 const vector<Section>& actual,
                                 const string& baselinePath)
{
    // report every section of the log, matched to the baseline by its title;
    // a difference in an exact section is an error, in a compromise section
    // (title ending with ": compromise") a warning
    ostringstream report;
    size_t errors = 0, warnings = 0;
    vector<bool> used(expected.size(), false);
    for (const Section& section : actual)
    {
        string result = "FAILED, not in the baseline";
        for (size_t at = 0; at < expected.size(); at++)
        {
            if (used[at] || expected[at].title() != section.title()) continue;
            used[at] = true;
            result = CompareSection(expected[at], section);
            if (result.empty()) result = "OK";
            break;
        }
        if (result != "OK")
        {
            if (IsCompromise(section.title()))
            {
                warnings++;
                result = "WARNING" + result.substr(string("FAILED").size());
            }
            else
                errors++;
        }
        report << "\n    " << section.title() << ": " << result;
    }
    for (size_t at = 0; at < expected.size(); at++)
        if (!used[at])
        {
            bool compromise = IsCompromise(expected[at].title());
            (compromise ? warnings : errors)++;
            report << "\n    " << expected[at].title() << ": "
                   << (compromise ? "WARNING" : "FAILED")
                   << ", missing from the test log";
        }

    size_t total = actual.size() + count(used.begin(), used.end(), false);
    mPassed = (errors == 0);
    mWarnings = warnings;
    string warningText = warnings == 0 ? ""
        : ", " + to_string(warnings) + " warning(s) in compromise sections";
    string summary = mPassed
        ? (warnings == 0
            ? "OK, all " + to_string(total) + " sections match the baseline"
            : "OK, " + to_string(total - warnings) + " of " + to_string(total)
                + " sections match the baseline" + warningText)
        : "ERROR: " + to_string(errors) + " of " + to_string(total)
            + " sections differ from " + baselinePath + warningText;
    mReport = summary + report.str();
}

bool BaselineComparator::IsCompromise(const string& title)
{
    const string suffix = ": compromise";
    return title.size() >= suffix.size()
        && title.compare(title.size() - suffix.size(), suffix.size(), suffix) == 0;
}
