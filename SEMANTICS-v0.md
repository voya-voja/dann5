# dann5 semantics v0 and the corrected baselines

Status: first proposal (26 Dec 2026). It is a baseline to improve on, not a
final answer: for Qint in particular there is more than one defensible
choice, and the choice should be backed by a review of the literature. That
review, and the comparison of choices, is the seed of a paper.

## 1. Why a written semantics

Until now a baseline was "the output we got and looked at". That records what
the code does, not what it should do, so a wrong result that was once
accepted stays accepted. The corrected baselines record what each statement
should produce by exact arithmetic on the declared types. Where the code
disagrees, the test fails and the failure points at the statement.

## 2. The rules (v0)

**Qbit, Qbool.** Boolean logic on one bit. Comparisons (`==`, `!=`, `>`, ...)
between bits are Boolean relations.

**Widths.** A variable's width is the one it was declared with (the smallest
width printed for it). A multi-bit operand is extended to the width of the
result: zero-extended for Qbin and Qwhole, sign-extended for Qint.

**Bitwise operators** (`&`, `|`, `^`, `!&`, `!|`, `~`) work bit by bit on the
extended operands. `x !| y` is `~(x | y)` on the result width.

**Arithmetic** is exact. A combination of inputs is a solution only if every
result fits its output bits: unsigned for Qwhole, two's complement for Qint
(a 3-bit Qint holds -4..3). Division `a / b = q` means `b * q == a` exactly.

**Comparisons inside expressions** keep dann5's documented meaning: the
comparison adds the constraint, and its value is the value of its left
operand. So `((x != z) == y)` means `x != z` and `x == y`.

**Assignment** `lhs = expr` means `lhs == expr`; it does not change the width
of `lhs` (see binding below).

**Nested operations.** dann5 fuses `a + b + c` into one adder chain, so
intermediate `_+` helpers are not sub-sums and are not checked. The root
result, and the results of `-` and `/`, are checked.

## 3. What the code does differently (found by the checker)

1. **Multi-bit NOR** (`!|`, all of Qbin, Qwhole, Qint): when an operand bit is
   a known 1, the penalty still forces the other operand's bit to 0, so
   solutions are missing (4 printed, 16 expected).
2. **`!=` with operands of different widths** (Qbin) is wrong, also inside
   assignments (Voya had marked one of these WRONG!!! in the old baseline).
3. **A comparison with an expression on its right is reversed** (Qwhole,
   Qint): `x > (y + z)` is solved as `(y + z) > x`. All 10 such blocks in
   qwhole differ.
4. **Nested subtraction** `z - (y - x)` (Qwhole): 1 of 16 printed rows is
   right; 8 correct solutions exist.
5. **Binding resizes the assigned variable** (Qbin, Qwhole, Qint): in
   `r = r | x`, `r = r + x`, `r = r * x` the 2-bit `r` is treated as 3- or
   4-bit, so extra solutions appear.
6. **Qint arithmetic and comparisons are unsigned on the bit patterns**: e.g.
   `0 + (-2) + (-2) + 3` gives 11 (0+6+2+3), `-2 * -2` gives -28 (6*6 = 36 =
   100100). Signed `<`, `>` return `x = -4 > z = 0`. This affects 45 qint
   blocks; it is the main open design question (section 5).
7. **Qbool pentagon (vertex problem)** has no assignment that satisfies all
   relations; the solver returns its best compromise. Kept as printed, with a
   note; `Qsolver` should say the result is not exact.
8. **Duplicate solutions**: the local solver sometimes prints the same
   solution twice (qint Factorial). The comparison counts it once.

## 4. Open question kept as printed

Qbin `==` between operands of different widths (`(bn2 ^ bn3) == bn4`, 4-bit
vs 2-bit): with zero-extension no solution exists; the code compares only the
common low bits. Both blocks in "Equal Expressions vs. Assignments" are kept
as printed with an `#! OPEN QUESTION` note until we decide.

## 5. Qint: choices to compare (paper seed)

* Two's complement with fixed width, overflow = no solution (v0).
* Two's complement with result width grown to hold any result (what dann5
  already does for `_+` widths), overflow impossible.
* Modular (wrap-around) arithmetic: every combination is a solution, results
  wrap. Matches hardware, but makes `x + y == c` have many "solutions".
* Sign-magnitude or offset encodings, which change the QUBO size and the
  penalty landscape.
To compare: number of qubits and couplers per operation, penalty gap, how
solutions map back, and which choice matches the users' intuition in the
textbook examples. Literature to review: QUBO formulations of signed integer
arithmetic and factoring (multiplier circuits), and gate-model signed adders.

## 6. Baseline file conventions

* Lines starting with `#!` are reviewer comments; the test ignores them.
* `#! CORRECTED ...` precedes expected solutions computed by the checker; only
  the unknown variables and the result are listed. A log line matches if it
  contains all listed entries (extra helper entries are ignored).
* `#! NOT CHECKED ...` precedes blocks the checker cannot evaluate yet
  (single statements inside multi-statement blocks, or no statement found);
  they are kept as printed.
* Solution blocks are compared as sets: order does not matter.

## 7. Result of running the tests against the corrected baselines (Linux)

| suite  | blocks | correct | corrected | open | not checked | test |
|--------|-------:|--------:|----------:|-----:|------------:|------|
| qbit   | 39 | 39 | 0 | 0 | 0 | PASSED |
| qbool  | 22 | 21 | 0 | 1 (pentagon) | 0 | PASSED |
| qbin   | 34 | 23 | 7 | 2 | 2 | FAILED, 3 of 8 sections |
| qwhole | 74 | 45 | 17 | 0 | 12 | FAILED, 4 of 8 sections |
| qint   | 73 | 19 | 45 | 0 | 9 | FAILED, 5 of 6 sections |

The failures are the code bugs above, not the comparison: the same suites
pass when their own (shuffled) log is used as the baseline.
