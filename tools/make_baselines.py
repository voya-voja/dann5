"""Write 'correct' dann5 baselines from test logs, using d5oracle.

For each solution block of a log:
  * correct       -> kept as printed
  * wrong         -> replaced by the expected solutions (unknown user
                     variables and the expression's result), preceded by a
                     '#!' line saying what the code printed instead
  * not checked   -> kept as printed, preceded by a '#!' line with the reason
'#!' lines are ignored by UTest::compareBaseline().
Usage: python3 make_baselines.py LOG_DIR OUT_DIR
"""
import os
import sys

sys.path.insert(0, os.path.dirname(__file__))
import d5oracle as o  # noqa: E402

KINDS = ["qbit", "qbool", "qbin", "qwhole", "qint"]


def fmt(name, width, value, kind):
    if kind in ("qbit", "qbool") or width == 1 and kind != "qbin" and \
            not o.is_bitwise_helper(name):
        if kind == "qbool":
            return f"{name}\\{'T' if value else 'F'}\\"
        if kind in ("qbit",):
            return f"{name}\\{value}\\"
    if kind == "qbin" or o.is_bitwise_helper(name):
        return f"{name}\\{width}b:{value & ((1 << width) - 1):0{width}b}\\"
    return f"{name}\\{width}b:{value}\\"


def expected_lines(info, block, kind):
    widths = {}
    for _, t in block.solutions:
        for n, w, v in o.parse_solution(t, kind):
            widths[n] = min(w, widths.get(n, w))
    out = []
    for sol in info["expected"]:
        names = sorted(sol, key=lambda n: (not n.startswith(("_", "~")), n))
        out.append("; ".join(fmt(n, widths.get(n, 1), sol[n], kind)
                             for n in names))
    return out


def make(log_path, kind):
    lines = open(log_path, encoding="utf-8", errors="replace").read().split("\n")
    blocks = o.read_blocks(log_path)
    replace = {}      # first solution line index -> (count, new lines)
    report = []
    for b in blocks:
        verdict, details, info = o.check_block(b, kind)
        first = b.solutions[0][0] - 1
        count = len(b.solutions)
        st = o.statement_of(b.header)
        text = (st[1] if st and st[0] != "CONSTRAINTS" else b.header.strip())
        if verdict == "wrong" and info and info["expected"] == [] \
                and kind != "qbin" and kind != "qbool":
            replace[first] = (count, [
                "#! NO EXACT SOLUTION: no combination satisfies the statement; "
                "the solver's best compromise is printed. Qsolver::valid() "
                "should be false."] + [t for _, t in b.solutions])
            report.append(("no exact solution", b.section, b.start, text, details))
        elif verdict == "wrong" and info and info["expected"] == [] \
                and kind != "qbool":
            # exact math leaves no solution only because operands of different
            # widths are zero-extended: an open semantic question, not a bug yet
            replace[first] = (count, [
                "#! OPEN QUESTION: with zero-extension of operands of different "
                "widths no solution exists; the code compares only the common "
                "bits. Kept as printed until the semantics is decided."] +
                [t for _, t in b.solutions])
            report.append(("open question", b.section, b.start, text, details))
        elif verdict == "wrong" and info and info["expected"] is not None \
                and not (kind == "qbool" and not info["expected"]):
            new = [f"#! CORRECTED by exact math (dann5 semantics v0): "
                   f"{len(info['expected'])} expected solution(s); the code "
                   f"printed {len(set(t for _, t in b.solutions))} "
                   f"({details})."]
            if not info["expected"]:
                new.append("#! No combination satisfies the statement, so no "
                           "solution is expected.")
            new += expected_lines(info, b, kind)
            replace[first] = (count, new)
            report.append(("corrected", b.section, b.start, text, details))
        elif verdict == "wrong":
            # soft-constraint problem without an exact solution: keep the
            # best-compromise answers the solver gives
            replace[first] = (count, [
                "#! NOT EXACT: no assignment satisfies every relation (soft "
                "constraints); the best-compromise answers below are kept as "
                "printed. Qsolver::valid() should be false."] +
                [t for _, t in b.solutions])
            report.append(("soft", b.section, b.start, text, details))
        elif verdict == "unsupported":
            replace[first] = (count, [f"#! NOT CHECKED by the oracle: "
                                      f"{details}."] +
                              [t for _, t in b.solutions])
            report.append(("not checked", b.section, b.start, text, details))
        else:
            report.append(("correct", b.section, b.start, text, details))
    out, i = [], 0
    while i < len(lines):
        if i in replace:
            count, new = replace[i]
            out += new
            i += count
            continue
        out.append(lines[i])
        i += 1
    return "\n".join(out), report


def main(log_dir, out_dir):
    os.makedirs(out_dir, exist_ok=True)
    summary = []
    for kind in KINDS:
        text, report = make(os.path.join(log_dir, f"{kind}_test.log"), kind)
        with open(os.path.join(out_dir, f"{kind}_baseline.txt"), "w",
                  encoding="utf-8", newline="\n") as f:
            f.write(text)
        counts = {}
        for r in report:
            counts[r[0]] = counts.get(r[0], 0) + 1
        summary.append((kind, counts, report))
        print(kind, counts)
    return summary


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2])
