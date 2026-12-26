"""dann5 unit-test oracle: checks solved statements in a test log against math.

Semantics v0 ("exact math"), agreed with Voya on 26 Dec 2026 as a starting
point:
  * Qbit / Qbool: ordinary Boolean logic.
  * Multi-bit bitwise operations (Qbin, Qwhole, Qint): operands are extended
    to the result's width (zero-extended for Qbin/Qwhole, sign-extended for
    Qint) and combined bit by bit.
  * Arithmetic (+, -, *): every operation's result is the exact integer value
    of its operands. A combination is a solution only if every operation's
    exact result fits the bit width of its output (unsigned for Qwhole,
    two's complement for Qint).
For each solved block the oracle enumerates all values of the unknown inputs,
computes the expected set of solutions (user variables + result) and compares
it with the solutions in the log.
"""
import itertools
import re
import sys
from dataclasses import dataclass, field

# --------------------------------------------------------------------------
# values and types


def to_signed(v, w):
    v &= (1 << w) - 1
    return v - (1 << w) if w and v >> (w - 1) else v


def bits_to_int(bits, signed):
    v = int(bits, 2) if bits else 0
    return to_signed(v, len(bits)) if signed else v


def fits(v, w, signed):
    if signed:
        return -(1 << (w - 1)) <= v < (1 << (w - 1))
    return 0 <= v < (1 << w)


@dataclass
class Leaf:
    name: str
    width: int            # number of qbits
    value: object         # None if unknown, else int
    bits: str = ""        # bit pattern if printed as bits


@dataclass
class Op:
    op: str
    args: list
    out: object = None    # helper entry mapped to this op


# --------------------------------------------------------------------------
# parsing expressions like (((x\3q:U\ + y\3q:-2\) + z\2q:U\) + _3\3q:3\)

LEAF = re.compile(r'([~A-Za-z_0-9][\w~!&|^+*%<>=/-]*?)\\(?:(\d+)q:)?([^\\]*)\\')
BINOPS = ["!&", "!|", "!^", "==", "!=", "<=", ">=", "&", "|", "^", "+", "-",
          "*", "/", "%", "<", ">"]


class Parser:
    def __init__(self, text, kind):
        self.t = text.strip()
        self.i = 0
        self.kind = kind

    def ws(self):
        while self.i < len(self.t) and self.t[self.i] == " ":
            self.i += 1

    def parse(self):
        e = self.expr()
        self.ws()
        return e

    def expr(self):
        self.ws()
        if self.t[self.i] == "(":
            self.i += 1
            left = self.expr()
            self.ws()
            # invert printed as (~x ~ x)
            if self.t[self.i] == "~":
                self.i += 1
                right = self.expr()
                self.ws()
                assert self.t[self.i] == ")", self.t[self.i:]
                self.i += 1
                return Op("~", [right], None)
            op = next(o for o in BINOPS if self.t.startswith(o, self.i))
            self.i += len(op)
            right = self.expr()
            self.ws()
            assert self.t[self.i] == ")", (self.t, self.i)
            self.i += 1
            return Op(op, [left, right])
        m = LEAF.match(self.t, self.i)
        assert m, self.t[self.i:]
        self.i = m.end()
        name, width, val = m.group(1), m.group(2), m.group(3)
        return make_leaf(name, width, val, self.kind)


def make_leaf(name, width, val, kind):
    if kind in ("qbit", "qbool") or width is None:
        v = {"S": None, "1": 1, "0": 0, "T": 1, "F": 0}.get(val)
        return Leaf(name, 1, v)
    w = int(width)
    if val == "U":
        return Leaf(name, w, None)
    signed = kind == "qint"
    if kind == "qbin" or (re.fullmatch(r'[01]+', val) and len(val) == w
                          and kind != "qwhole" and len(val) > 1):
        return Leaf(name, w, bits_to_int(val, signed), val)
    return Leaf(name, w, int(val))


# --------------------------------------------------------------------------
# solution lines

ENTRY = re.compile(r'([^\s;\\]+)\\(?:(\d+)[bq]:)?([^\\]*)\\')


def parse_solution(line, kind):
    """returns list of (id, width, value) in printed order. Multi-bit values
    of bitwise helpers (_&, _|, _^, ~...) and of Qbin variables are bit
    patterns (returned as unsigned ints); other values are decimal."""
    out = []
    for m in ENTRY.finditer(line):
        name, w, val = m.group(1), m.group(2), m.group(3)
        if w is None:                       # 1-bit Qbit/Qbool entry
            if val == "S":
                continue
            out.append((name, 1, {"1": 1, "0": 0, "T": 1, "F": 0}[val]))
            continue
        w = int(w)
        if val == "U":
            continue
        if kind == "qbin" or is_bitwise_helper(name):
            out.append((name, w, int(val, 2)))
        else:
            out.append((name, w, int(val)))
    return out


def is_bitwise_helper(name):
    return bool(re.match(r'^(~|_!?[&|^]\d)', name))


# --------------------------------------------------------------------------
# evaluation


def width_of(node):
    if isinstance(node, Leaf):
        return node.width
    if node.op in CMP:
        return width_of(node.args[0])
    if node.out:
        return node.out[1]
    ws = [width_of(a) for a in node.args]
    if node.op == "+":
        return max(ws) + 1
    if node.op == "*":
        return sum(ws)
    return max(ws)


def ext(v, w_from, w_to, signed):
    """value v (already a Python int) as a bit pattern of width w_to"""
    return v & ((1 << w_to) - 1)


CMP = {"==": lambda a, b: a == b, "!=": lambda a, b: a != b,
       "<": lambda a, b: a < b, "<=": lambda a, b: a <= b,
       ">": lambda a, b: a > b, ">=": lambda a, b: a >= b}


def evaluate(node, env, kind, check, constraints=None):
    """returns exact value; appends (node, value) to check list for ops.
    A comparison (a op b) has the value of a and adds the constraint
    'a op b' to constraints (dann5's meaning of relations in expressions)."""
    if isinstance(node, Leaf):
        return env[node.name] if node.value is None else node.value
    vals = [evaluate(a, env, kind, check, constraints) for a in node.args]
    op = node.op
    if op in CMP:
        if constraints is not None:
            constraints.append(CMP[op](vals[0], vals[1]))
        return vals[0]
    w = width_of(node)
    signed = kind == "qint"
    if kind in ("qbit", "qbool"):
        a = vals[0]
        b = vals[1] if len(vals) > 1 else None
        r = {"~": lambda: 1 - a, "&": lambda: a & b, "|": lambda: a | b,
             "^": lambda: a ^ b, "!&": lambda: 1 - (a & b),
             "!|": lambda: 1 - (a | b), "!^": lambda: 1 - (a ^ b)}[op]()
        check.append((node, r))
        return r
    if op in ("~", "&", "|", "^", "!&", "!|", "!^"):
        mask = (1 << w) - 1
        a = vals[0] & mask
        b = vals[1] & mask if len(vals) > 1 else 0
        r = {"~": ~a, "&": a & b, "|": a | b, "^": a ^ b, "!&": ~(a & b),
             "!|": ~(a | b), "!^": ~(a ^ b)}[op] & mask
        check.append((node, r))
        # the helper shows the bit pattern; as an operand of a further
        # Qint operation the pattern is a two's complement number
        return r
    a, b = vals
    if op == "+":
        r = a + b
    elif op == "-":
        r = a - b
    elif op == "*":
        r = a * b
    elif op == "/":
        if b == 0 or a % b != 0:
            check.append((node, None))    # no exact quotient
            return 0
        r = a // b
    else:
        raise NotImplementedError(op)
    check.append((node, r))
    return r


def op_nodes(node):
    """operation nodes in post order"""
    if isinstance(node, Leaf):
        return []
    out = []
    for a in node.args:
        out += op_nodes(a)
    return out + [node]


def leaves(node):
    if isinstance(node, Leaf):
        return [node]
    out = []
    for a in node.args:
        out += leaves(a)
    return out


HELPER_OP = re.compile(r'^(~|_(?:!?[&|^]|[+*/%-]|!=|==|<=?|>=?))(\d+)$')


def helper_op(name):
    m = HELPER_OP.match(name)
    if not m:
        return None, None
    op = m.group(1)
    op = "~" if op == "~" else op[1:]
    return op, int(m.group(2))


# --------------------------------------------------------------------------
# blocks

SOLUTION_LINE = re.compile(r'^\s*(?:[^\s;\\]+\\[^\\]*\\\s*;?\s*)+$')
SKIP = ("Qubo", "qubo", "QUBO", "virtual code", "resulting in", "# of nodes")


@dataclass
class Block:
    section: str
    start: int                  # line number of first solution line
    header: str                 # the line holding the statement
    solutions: list = field(default_factory=list)   # (lineno, text)
    fixed_bits: dict = field(default_factory=dict)  # var -> 'S1S0' pattern


def read_blocks(path):
    lines = open(path, encoding="utf-8", errors="replace").read().split("\n")
    blocks, section, i = [], "(start)", 0
    fixed = {}
    BITS = re.compile(r'^\s*decomposed: (\w+)\\\d+q:((?:\w+\\[01S]\\;)+)\\\s*$')
    while i < len(lines):
        l = lines[i]
        if l.startswith(" --- ") and l.endswith(" ----"):
            section = l[5:-5]
            fixed = {}
        mb = BITS.match(l)
        if mb:
            fixed[mb.group(1)] = "".join(
                re.findall(r'\\([01S])\\', mb.group(2)))
        if SOLUTION_LINE.match(l) and "\\" in l:
            # statement: closest earlier line with a parenthesised statement
            j = i - 1
            header = ""
            while j >= 0 and i - j <= 15:
                cand = lines[j]
                if cand.startswith(" --- ") and cand.endswith(" ----"):
                    break
                if cand.strip().startswith("decomposed:") and j > 0:
                    cand = lines[j - 1] + " " + cand.strip()
                if not any(k in cand for k in SKIP) and \
                        not re.match(r'^\s*\(\S+, \S+\): ', cand) and \
                        statement_of(cand) is not None:
                    header = cand
                    break
                j -= 1
            sols = []
            while i < len(lines) and SOLUTION_LINE.match(lines[i]) \
                    and "\\" in lines[i]:
                sols.append((i + 1, lines[i]))
                i += 1
            blocks.append(Block(section, sols[0][0], header, sols,
                                dict(fixed)))
            continue
        i += 1
    return blocks


def statement_of(header):
    """returns (lhs or None, expression text) or None if no statement"""
    s = header.strip()
    for marker in (" decomposed:",):
        if marker in s:
            s = s[:s.index(marker)].strip()
    for marker in ("=> ", "' is ", ": ("):
        if marker in s:
            s = s[s.index(marker) + len(marker) - (1 if marker == ": (" else 0):]
            break
    s = s.strip()
    m = re.search(r'([^\s(:]+\\[^\\]*\\)\s*=\s*(\(.*\))\s*;?\s*$', s)
    if m:
        return m.group(1), m.group(2)
    if s.startswith("("):
        return None, s
    if "decomposed:" in header:
        # only constraints between variables, e.g. x == z; x != y;
        items = [c.strip() for c in header.split("decomposed:", 1)[1].split(";")
                 if c.strip()]
        expr = None
        for c in items:
            m = re.fullmatch(r'(\S+\\[^\\]*\\)\s*(==|!=|<=|>=|<|>)\s*(\S+\\[^\\]*\\)', c)
            if not m:
                return None
            term = f"({m.group(1)} {m.group(2)} {m.group(3)})"
            expr = term if expr is None else f"({expr} == {expr})" if False else (
                term if expr is None else f"({term} == {term})")
        if items:
            return "CONSTRAINTS", ";".join(items)
    return None


def check_block(block, kind):
    """returns (verdict, details, expected) where expected is a list of
    solutions, each a list of (name, width, value), or None"""
    st = statement_of(block.header)
    if st is None:
        return "unsupported", "no statement found", None
    lhs_text, text = st
    h = block.header
    if h.rstrip().endswith(";") and "decomposed:" not in h and "=>" not in h \
            and (h.startswith("\t") or h.startswith("    ")):
        return "unsupported", "one statement of a multi-statement block", None
    if lhs_text == "CONSTRAINTS":
        return check_constraints(block, kind, text)
    try:
        tree = Parser(text, kind).parse()
        lhs = None
        if lhs_text:
            lm = LEAF.match(lhs_text)
            lhs = make_leaf(lm.group(1), lm.group(2), lm.group(3), kind)
    except Exception as e:  # noqa
        return "unsupported", f"parse: {e}", None
    if isinstance(tree, Leaf):
        return "unsupported", "no operation", None
    sols = [parse_solution(t, kind) for _, t in block.solutions]
    ops = [o for o in op_nodes(tree) if o.op not in CMP]
    no_helpers = not any(helper_op(n)[0] for sol in sols for n, w, v in sol)
    root_op_node = tree if tree.op not in CMP else None
    if lhs is not None and root_op_node is not None:
        root_op_node.out = (lhs.name, lhs.width)
    elif root_op_node is not None and not (no_helpers and kind in ("qbit", "qbool")):
        # the expression's result: first printed helper of the root operation
        first = None
        for name, w, v in sols[0] if sols else []:
            op, n = helper_op(name)
            if op == root_op_node.op or (root_op_node.op == "~"
                                         and name.startswith("~")):
                first = (name, w)
                break
        if first is None:
            return "unsupported", f"no helper for root '{root_op_node.op}'", None
        # a Qint result grows when it needs to (e.g. _+0\3b:-2\, _+0\4q:-6\)
        widest = max([w for sol in sols for n, w, v in sol if n == first[0]]
                     + [first[1]])
        root_op_node.out = (first[0], widest)
    # intermediate subtractions/divisions hold real values: map them in
    # creation order (post order of the expression)
    for op in ("-", "/"):
        mine = [o for o in ops if o.op == op and o is not root_op_node]
        if not mine:
            continue
        ids = sorted(set((helper_op(n)[1], n, w) for sol in sols
                         for n, w, v in sol if helper_op(n)[0] == op
                         and (root_op_node is None or n != (root_op_node.out or ("",))[0])))
        if len(ids) != len(mine):
            return "unsupported", f"cannot map '{op}' ops to helpers", None
        for o, (k, n, w) in zip(mine, ids):
            o.out = (n, w)
    signed = kind == "qint"
    unknown, seen = [], set()
    for lf in ([lhs] if lhs else []) + leaves(tree):
        if lf.value is None and lf.name not in seen:
            unknown.append(lf)
            seen.add(lf.name)
    # a variable's real width is the one its solutions show; statements show
    # the widths of resized function inputs (e.g. x\4q for a 3-qbit x)
    shown = {}
    for sol in sols:
        for name, w, v in sol:
            # a variable printed with two widths was resized (binding issue);
            # its real width is the smaller one
            shown[name] = min(w, shown.get(name, w))
    for lf in leaves(tree) + ([lhs] if lhs else []):
        if lf.value is None and lf.name in shown and kind not in ("qbit", "qbool"):
            lf.width = shown[lf.name]
    fixed = block.fixed_bits or {}

    def domain(lf):
        if kind in ("qbit", "qbool") or lf.width == 1 and lf.name not in fixed:
            if kind not in ("qbit", "qbool"):
                vals = [0, 1] if not signed else [0, -1]
            else:
                vals = [0, 1]
            return vals
        if signed:
            vals = range(-(1 << (lf.width - 1)), 1 << (lf.width - 1))
        else:
            vals = range(1 << lf.width)
        pat = fixed.get(lf.name)
        if pat:
            vals = [v for v in vals if all(
                c == "S" or ((v >> (len(pat) - 1 - k)) & 1) == int(c)
                for k, c in enumerate(pat))]
        return vals

    root = tree
    root_name = None
    if lhs is None and root_op_node is not None and root.out:
        root_name = root.out[0]
    expected = {}
    for combo in itertools.product(*[domain(u) for u in unknown]):
        env = {u.name: v for u, v in zip(unknown, combo)}
        check, cons = [], []
        val = evaluate(root, env, kind, check, cons)
        if not all(cons):
            continue
        ok = True
        for node, v in check:
            if node.op == "/" and v is None:
                ok = False
                break
            if node.op in ("+", "-", "*", "/") and node.out is not None and (
                    v is None or not fits(v, node.out[1], signed)):
                ok = False
                break
        if not ok:
            continue
        if lhs is not None:
            lv = env[lhs.name] if lhs.value is None else lhs.value
            if lv != val:
                continue
        key = dict(env)
        if root_name:
            key[root_name] = val
        expected[tuple(sorted(key.items()))] = key
    names = {u.name for u in unknown} | ({root_name} if root_name else set())
    actual = set()
    for sol in sols:
        d = {name: v for name, w, v in sol if name in names}
        actual.add(tuple(sorted(d.items())))
    exp = set(expected)
    if actual == exp:
        return "correct", f"{len(exp)} solutions", None
    extra, missing = actual - exp, exp - actual
    return "wrong", (f"{len(actual)} given, {len(exp)} expected: "
                     f"{len(extra)} wrong, {len(missing)} missing"), \
        dict(expected=[expected[k] for k in sorted(exp)], extra=extra,
             missing=missing, names=names, root=root_name)


def check_constraints(block, kind, text):
    cons = []
    for c in text.split(";"):
        m = re.fullmatch(r'(\S+\\[^\\]*\\)\s*(==|!=|<=|>=|<|>)\s*(\S+\\[^\\]*\\)', c.strip())
        a, b = (LEAF.match(m.group(i)) for i in (1, 3))
        cons.append((make_leaf(*a.groups(), kind), m.group(2),
                     make_leaf(*b.groups(), kind)))
    unknown = []
    for a, op, b in cons:
        for lf in (a, b):
            if lf.value is None and lf.name not in [u.name for u in unknown]:
                unknown.append(lf)
    expected = set()
    for combo in itertools.product(*[[0, 1] for u in unknown]):
        env = {u.name: v for u, v in zip(unknown, combo)}
        val = lambda lf: env[lf.name] if lf.value is None else lf.value
        if all(CMP[op](val(a), val(b)) for a, op, b in cons):
            expected.add(tuple(sorted(env.items())))
    names = {u.name for u in unknown}
    actual = set(tuple(sorted((n, v) for n, w, v in parse_solution(t, kind)
                              if n in names)) for _, t in block.solutions)
    if actual == expected:
        return "correct", f"{len(expected)} solutions", None
    return "wrong", f"{len(actual)} given, {len(expected)} expected", dict(
        expected=[dict(k) for k in sorted(expected)], extra=actual - expected,
        missing=expected - actual, names=names, root=None)


def main(path, kind, verbose=False):
    counts = {}
    for b in read_blocks(path):
        verdict, details, info = check_block(b, kind)
        counts[verdict] = counts.get(verdict, 0) + 1
        st = statement_of(b.header)
        text = (st[0] + " = " if st and st[0] else "") + (st[1] if st else b.header.strip())
        print(f"[{verdict}] {b.section} @{b.start}: {text[:90]} -- {details}")
        if verbose and info:
            for e in sorted(info["extra"])[:4]:
                print("      wrong:  ", e)
            for e in sorted(info["missing"])[:4]:
                print("      missing:", e)
    print(counts)


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2], len(sys.argv) > 3)
