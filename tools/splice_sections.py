"""Replace or add sections of a baseline with sections of a test log.
usage: splice_sections.py BASELINE LOG "Title 1" "Title 2" ...
A section is the text from its ' --- <title> ----' header line to the next
header. Sections are written in the log's order. In a compromise section
(title ends with ': compromise') the first line of each run of solution
lines gets a '#! NO EXACT SOLUTION' note before it.
"""
import re, sys

NOTE = ("#! NO EXACT SOLUTION: no combination satisfies the statement; the "
        "solver's best compromise is printed. Qsolver::valid() should be false.")
SOL = re.compile(r'^\s*([^\s;\\()=]+\\[^\\]*\\[ ;]*)+$')

def sections(path):
    lines = open(path, encoding="utf-8").read().split("\n")
    out, title = [("(start)", [])], "(start)"
    for l in lines:
        m = re.match(r'^ --- (.*) ----$', l)
        if m:
            out.append((m.group(1), [l]))
        else:
            out[-1][1].append(l)
    return out

def annotate(lines):
    res, prev_sol = [], False
    for l in lines:
        sol = bool(SOL.match(l)) and "valid:" not in l
        if sol and not prev_sol:
            res.append(NOTE)
        res.append(l)
        prev_sol = sol
    return res

base, log, titles = sys.argv[1], sys.argv[2], sys.argv[3:]
B, L = sections(base), dict(sections(log))
order = [t for t, _ in sections(log)]
result, done = [], set()
for t, lines in B:
    if t in titles:
        continue
    result.append((t, lines))
# insert the replaced/new sections at the log's position
for t in titles:
    lines = L[t]
    if t.endswith(": compromise"):
        lines = annotate(lines)
    # position: after the section that precedes it in the log
    idx = order.index(t)
    prev = order[idx - 1]
    pos = next(i for i, (bt, _) in enumerate(result) if bt == prev) + 1
    result.insert(pos, (t, lines))
open(base, "w", encoding="utf-8", newline="\n").write(
    "\n".join(l for _, ls in result for l in ls))
print("spliced", titles)
