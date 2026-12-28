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
            # a chain such as (p % 3_ != 0_) is printed without inner
            # parentheses: combine it by C++ operator precedence
            items = [left]
            while True:
                op = next(o for o in BINOPS if self.t.startswith(o, self.i))
                self.i += len(op)
                items += [op, self.expr()]
                self.ws()
                if self.t[self.i] == ")":
                    break
            self.i += 1
            return combine(items)
        m = LEAF.match(self.t, self.i)
        assert m, self.t[self.i:]
        self.i = m.end()
        name, width, val = m.group(1), m.group(2), m.group(3)
        return make_leaf(name, width, val, self.kind)


PRECEDENCE = {"*": 5, "/": 5, "%": 5, "+": 4, "-": 4, "<": 3, "<=": 3, ">": 3,
              ">=": 3, "==": 2, "!=": 2, "&": 1, "!&": 1, "^": 0, "!^": 0,
              "|": -1, "!|": -1}


def combine(items):
    """[a, op, b, op, c, ...] -> one tree, by precedence, left to right"""
    while len(items) > 1:
        ops = items[1::2]
        best = max(PRECEDENCE[o] for o in ops)
        k = next(i for i in range(1, len(items), 2) if PRECEDENCE[items[i]] == best)
        items = items[:k - 1] + [Op(items[k], [items[k - 1], items[k + 1]])] + items[k + 2:]
    return items[0]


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
    # a Q whole constant in a bitwise statement is printed as bits, e.g.
    # 7_\3q:111\ or 3_\5q:00011\: a 0/1 pattern of the full width that is
    # not a decimal value of that width (too big, or with a leading 0)
    if kind == "qwhole" and re.fullmatch(r'[01]+', val) and len(val) == w \
            and w > 1 and (val[0] == "0" or int(val) >= (1 << w)):
        return Leaf(name, w, int(val, 2), val)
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
        # dann5: a / b = q means a == q * b, so 0 / 0 holds for every q in
        # the quotient's width (decided by Voya, 27 Dec 2026). The quotient
        # is enumerated as an unknown when the caller provides it.
        qkey = ("#q", id(node))
        if qkey in env:
            if a != env[qkey] * b:
                check.append((node, None))
                return 0
            r = env[qkey]
        else:
            if b == 0 or a % b != 0:
                check.append((node, None))    # no exact quotient
                return 0
            r = a // b
    elif op == "%":
        if b == 0:
            check.append((node, None))    # no remainder of a division by 0
            return 0
        r = a % b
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
# A declaration or statement prints widths as '\<n>q:' (x\3q:U\), a solution
# as '\<n>b:' (x\3b:5\) or a bit value (a\T\): a line with a '\<n>q:' entry is
# never a solution (e.g. the declaration 'x\3q:U\' in the qint Assignments)
DECLARATION = re.compile(r'\\\d+q:')
SKIP = ("Qubo", "qubo", "QUBO", "virtual code", "resulting in", "# of nodes")


@dataclass
class Block:
    section: str
    start: int                  # line number of first solution line
    header: str                 # the line holding the statement
    solutions: list = field(default_factory=list)   # (lineno, text)
    fixed_bits: dict = field(default_factory=dict)  # var -> 'S1S0' pattern
    known_tokens: list = field(default_factory=list)  # (cell name, 0/1)
    statements: list = field(default_factory=list)  # lines of a { } block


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
        if SOLUTION_LINE.match(l) and "\\" in l and not DECLARATION.search(l):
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
                    and not DECLARATION.search(lines[i]) \
                    and "\\" in lines[i]:
                sols.append((i + 1, lines[i]))
                i += 1
            # cells shown with a known value between the statement and the
            # solutions, e.g. x3\0\ when a 3-qubit x is extended with 0
            known = []
            for t in lines[max(j, 0):sols[0][0] - 1]:
                if "Qubo" in t:
                    continue
                known += [(n, int(v)) for n, v in
                          re.findall(r'(?<![\w#\[])([A-Za-z_][A-Za-z0-9_]*)\\([01])\\', t)]
            blocks.append(Block(section, sols[0][0], header, sols,
                                dict(fixed), known,
                                block_statements(lines, sols[0][0] - 1)))
            continue
        i += 1
    return blocks


def block_statements(lines, first):
    """statement lines of the { ... } block printed before the solution line
    at index 'first' (nested blocks included), or [] if there is none"""
    i, depth, out = first - 1, 0, []
    while i >= 0 and first - i <= 60:
        t = lines[i].strip()
        if lines[i].startswith(" --- ") and lines[i].endswith(" ----"):
            break
        if depth == 0 and out == [] and SOLUTION_LINE.match(lines[i]) \
                and "\\" in lines[i] and not DECLARATION.search(lines[i]):
            break                       # solutions of the block before
        if t in ("}", "};"):
            depth += 1
        elif t == "{" or t.endswith(": {"):     # also 'prime : {'
            depth -= 1
            if depth == 0:
                return list(reversed(out))
        elif depth > 0 and t.endswith(";") and "\\" in t:
            out.append(t)
        i -= 1
    return []


def statement_of(header):
    """returns (lhs or None, expression text) or None if no statement"""
    s = header.strip()
    # factoring check of a prime candidate: ' 9 = a * b, a > 1, b > 1: composite'
    mf = re.fullmatch(r'(\d+) = a \* b, a > 1, b > 1: composite', s)
    if mf:
        return "FACTOR", mf.group(1)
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


# Declared widths the log cannot show: these variables are only ever printed
# extended (e.g. r in the Assignments sections, declared Qwhole r(2, "r")).
DECLARED = {("qbin", "Assignments"): {"r": 2},
            ("qwhole", "Assignments"): {"r": 2},
            ("qint", "Assignments"): {"r": 3}}


def quotient_domains(trees, kind):
    """(key, values) for the quotient of every division in the trees"""
    signed = kind == "qint"
    out = []
    for tree in trees:
        for node in op_nodes(tree):
            if node.op != "/":
                continue
            w = node.out[1] if node.out else width_of(node)
            vals = range(-(1 << (w - 1)), 1 << (w - 1)) if signed else range(1 << w)
            out.append((("#q", id(node)), vals))
    return out


def check_block(block, kind):
    """returns (verdict, details, expected) where expected is a list of
    solutions, each a list of (name, width, value), or None"""
    st = statement_of(block.header)
    if st is None:
        return "unsupported", "no statement found", None
    lhs_text, text = st
    h = block.header
    if block.statements:
        return check_multi(block, kind)
    if h.rstrip().endswith(";") and "decomposed:" not in h and "=>" not in h \
            and (h.startswith("\t") or h.startswith("    ")):
        return "unsupported", "one statement of a multi-statement block", None
    if lhs_text == "CONSTRAINTS":
        return check_constraints(block, kind, text)
    if lhs_text == "FACTOR":
        n = int(text)
        sols = [parse_solution(t, kind) for _, t in block.solutions]
        w = {name: wd for sol in sols for name, wd, v in sol}
        expected = {(("a", a), ("b", n // a)) for a in range(2, 1 << w.get("a", 1))
                    if n % a == 0 and 2 <= n // a < (1 << w.get("b", 1))}
        actual = {tuple(sorted((nm, v) for nm, wd, v in sol)) for sol in sols}
        if actual == expected:
            return "correct", f"{len(expected)} factorizations of {n}", None
        return "wrong", f"{len(actual)} given, {len(expected)} expected", None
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
    for lf in leaves(tree) + ([lhs] if lhs else []):
        w = DECLARED.get((kind, block.section), {}).get(lf.name)
        if w and lf.value is None:
            lf.width = w
    fixed = dict(block.fixed_bits or {})
    # known bits of unknown variables shown in the statement's decomposition
    # (e.g. x3\0\: a 3-qubit x extended with a 0 Q bit to 4 Q bits)
    unknown_names = {u.name: u for u in leaves(tree) + ([lhs] if lhs else [])
                     if u.value is None}
    known_bits = {}
    for cell, v in block.known_tokens:
        for name in unknown_names:
            rest = cell[len(name):]
            if cell.startswith(name) and rest.isdigit():
                known_bits.setdefault(name, {})[int(rest)] = v
    for name, bits in known_bits.items():
        if name in fixed or kind in ("qbit", "qbool"):
            continue
        # only a run of known 0 Q bits at the top is an extension
        w = unknown_names[name].width
        top = w - 1
        if top not in bits:
            continue
        low = top
        while low - 1 in bits and bits[low - 1] == 0:
            low -= 1
        if any(bits[b] != 0 for b in range(low, top + 1)) or low == 0:
            continue
        unknown_names[name].width = low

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
    quotients = quotient_domains([root], kind)
    for combo in itertools.product(*[domain(u) for u in unknown],
                                   *[vals for k, vals in quotients]):
        env = {u.name: v for u, v in zip(unknown, combo)}
        env.update({k: v for (k, _), v in zip(quotients, combo[len(unknown):])})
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
        key = {k: v for k, v in env.items() if isinstance(k, str)}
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


def check_multi(block, kind):
    """checks a block of statements { s1; s2; ... }: a combination of the
    unknown variables is a solution if every statement holds. Compares the
    user variables (not helpers) of the printed solutions."""
    signed = kind == "qint"
    stmts = []
    for line in block.statements:
        st = statement_of(line)
        if st is None:
            return "unsupported", f"block statement not understood: {line[:40]}", None
        lhs_text, text = st
        try:
            tree = Parser(text, kind).parse()
            lhs = None
            if lhs_text:
                lm = LEAF.match(lhs_text)
                lhs = make_leaf(lm.group(1), lm.group(2), lm.group(3), kind)
        except Exception as e:  # noqa
            return "unsupported", f"parse: {e}", None
        stmts.append((lhs, tree))
    sols = [parse_solution(t, kind) for _, t in block.solutions]
    shown = {}
    for sol in sols:
        for name, w, v in sol:
            shown[name] = min(w, shown.get(name, w))
    # unknown variables, with the width their solutions show
    unknown = {}
    for lhs, tree in stmts:
        for lf in ([lhs] if lhs else []) + leaves(tree):
            if lf.value is None and lf.name not in unknown:
                unknown[lf.name] = lf.width
    # a cell of a multi-bit variable, e.g. sean1 = bit 1 of sean
    bits_of = {}
    for name in list(unknown):
        for var in unknown:
            rest = name[len(var):]
            if var != name and name.startswith(var) and rest.isdigit() \
                    and unknown[var] > 1:
                bits_of[name] = (var, int(rest))
    for name in bits_of:
        del unknown[name]
    for name in unknown:
        if name in shown and kind not in ("qbit", "qbool"):
            unknown[name] = shown[name]
        w = DECLARED.get((kind, block.section), {}).get(name)
        if w:
            unknown[name] = w

    def domain(w):
        if kind in ("qbit", "qbool"):
            return [0, 1]
        if signed:
            return range(-(1 << (w - 1)), 1 << (w - 1))
        return range(1 << w)

    names = list(unknown)
    size = 1
    for n in names:
        size *= len(domain(unknown[n]))
    if size > 2_000_000:
        return "unsupported", f"too many combinations ({size})", None
    # the result width of an expression statement { (r - x); } is the
    # width of its printed helper (e.g. _-4\2b), in the order of the roots
    helpers = {}
    for sol in sols:
        for name, w, v in sol:
            op, k = helper_op(name)
            if op in ("-", "/") and (op, k, name) not in helpers:
                helpers[(op, k, name)] = w
    by_op = {}
    for (op, k, name), w in sorted(helpers.items()):
        by_op.setdefault(op, []).append((name, w))
    for lhs, tree in stmts:
        if lhs is None and not isinstance(tree, Leaf) and tree.op in ("-", "/") \
                and by_op.get(tree.op):
            tree.out = by_op[tree.op].pop(0)
    expected = set()
    quotients = quotient_domains([t for l, t in stmts if not isinstance(t, Leaf)], kind)
    for combo in itertools.product(*[domain(unknown[n]) for n in names],
                                   *[vals for k, vals in quotients]):
        env = dict(zip(names, combo))
        env.update({k: v for (k, _), v in zip(quotients, combo[len(names):])})
        for cell, (var, b) in bits_of.items():
            env[cell] = (env[var] >> b) & 1
        ok = True
        for lhs, tree in stmts:
            check, cons = [], []
            if lhs is not None and not isinstance(tree, Leaf) \
                    and tree.op not in CMP:
                tree.out = (lhs.name, lhs.width)
            val = evaluate(tree, env, kind, check, cons)
            if not all(cons):
                ok = False
            for node, v in check:
                if node.op == "/" and v is None:
                    ok = False
                if node.op in ("+", "-", "*", "/") and node.out is not None \
                        and (v is None or not fits(v, node.out[1], signed)):
                    ok = False
            if not isinstance(tree, Leaf) and tree.op in ("-", "/") \
                    and lhs is None and tree.out is None \
                    and not fits(val, width_of(tree), signed):
                ok = False
            if kind == "qwhole" and not isinstance(tree, Leaf) \
                    and tree.op in ("-", "/") and val is not None and val < 0:
                ok = False
            if lhs is not None:
                lv = env[lhs.name] if lhs.value is None else lhs.value
                if kind not in ("qbit", "qbool") and lhs.width:
                    mask = (1 << lhs.width) - 1
                    if kind == "qbin" and lv & mask != val & mask:
                        ok = False
                    elif kind != "qbin" and lv != val:
                        ok = False
                elif lv != val:
                    ok = False
            if not ok:
                break
        if ok:
            expected.add(tuple(sorted((n, env[n]) for n in names)))
    actual = set()
    for sol in sols:
        d, conflict = {}, False
        for name, w, v in sol:
            if name in unknown:
                if name in d and d[name] != v:
                    conflict = True
                d[name] = v
        key = tuple(sorted(d.items()))
        actual.add(key + ((("#conflict", 1),) if conflict else ()))
    # only the variables printed in the solutions are compared
    printed = {n for sol in sols for n, w, v in sol if n in unknown}
    exp = set(tuple((n, v) for n, v in k if n in printed) for k in expected)
    if actual == exp:
        return "correct", f"{len(exp)} solutions (block of {len(stmts)})", None
    extra, missing = actual - exp, exp - actual
    return "wrong", (f"{len(actual)} given, {len(exp)} expected: "
                     f"{len(extra)} wrong, {len(missing)} missing "
                     f"(block of {len(stmts)})"), \
        dict(expected=[dict(k) for k in sorted(exp)], extra=extra,
             missing=missing, names=printed, root=None)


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
        # a block in a compromise section is meant to have no exact solution
        if (verdict == "wrong" and b.section.endswith(": compromise")
                and " 0 expected" in details):
            verdict = "compromise"
            details = "no exact solution, as intended; " + details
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
