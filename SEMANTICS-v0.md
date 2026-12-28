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
intermediate `_+` helpers are not sub-sums in the QUBO. Since 28 Dec their
printed values are computed from the operands' solutions after solving
(section 10, bug 9), so every intermediate result is printed right and can be
checked.

**Derived operations** (`-`, `/`; 28 Dec, section 10, bug 11). `a - b = d`
means `a == d + b` and `a / b = q` means `a == q * b`, over all Q bits of both
sides. A result without a declared width gets the width its values need: a
quotient a's width (Qint: one more, so -4 / -1 = 4 fits), a Qwhole difference
a's width, a Qint difference the wider operand's width + 1. An assigned
result keeps the assignee's width. `0 / 0` allows every quotient; add
`divisor != 0` where needed.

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

**Decided 27 Dec 2026:** zero-extension, like Qwhole (sections 8 and 10); a comparison
with no exact solution is a compromise example (`valid: false`).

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

## 8. Fixes on 26 Dec 2026 (evening), and what is still open

Fixed (verified on Linux, Clang 18):
- **Multi-bit NOR** (committed `2c89ca7`): the auxiliary node no longer inherits a known output value.
- **Variables silently widened**: new `Qnary::extend()` (0 for Qbin/Qwhole) and
  `Qint::extend()` (repeat the sign qubit) replace `resize()` with unknown qubits in
  assignment binding (`Qassign.cpp`), function operands (`Qfunc.cpp`) and existing
  operation outputs (`QnaryOp.cpp`). `r = r + x` now keeps r at 2 qubits.
- **Comparisons**: one plain-operand path in `QnaryOps.cpp` for `!=, <, <=, >, >=`;
  the expression branches used the wrong carry; `aux` is as wide as the wider operand.
  Qint operands are compared as signed (sign extended, top bit inverted).
- **Qint addition** is exact two's complement: sign extension, sum width from the
  operands' value ranges; `Qexpr<Qint>` now uses the Qint operations; `QaddQints::clone()`
  added (a copy used to be an unsigned `Qadd`). Qint subtraction width from ranges.
- **Qint multiplication**: Baugh-Wooley (`QmultiplyQints`, `QdivideQints`).
- **Nested Qwhole subtraction** `z - (y - x)`: the inner equation is now compiled.

Result: ut_qbit, ut_qbool, ut_qbin, ut_qwhole pass against baselines rebuilt from the
new logs (qwhole 155 s).

Open on 26 Dec, and how each was closed:
- ~~**ut_qint runtime**~~: exact signed arithmetic needs more qubits; the local
  exhaustive solver (2^n) could not finish the qint suite. **Closed 27 Dec** by the exact
  elimination solver (section 9); all suites together run in under a second.
- ~~**Nested Qint subtraction**~~ was wrong; its equation compilation was disabled for
  Qint. **Fixed 27 Dec** (section 10, bug 2).
- ~~**Derived-operation width**~~: the equation of a subtraction could cover fewer bits
  than its sum when the minuend is narrow (e.g. 1-qubit z in `z - (y - x)`). **Fixed
  28 Dec** (section 10, bug 11): the result and the operation's Q cells have the width
  the result's values need, and the equation covers all Q bits of both sides.
- ~~Qbin `==` with different widths~~ (open question, above). **Decided 27 Dec**: Qbin
  operands are zero-extended, like Qwhole; a comparison of different widths with no
  exact solution is a compromise (`valid: false`).

## 9. Exact elimination solver (27 Dec 2026)

`D5ElimSolver` (`dann5/ocean/D5ElimSolver.h/.cpp`) is a second local solver next to
`D5QuboSolver`, which is unchanged. It returns the same results, all lowest-energy
evaluations plus `valid()`, `minEnergy()` and `validEnergy()`, using variable (bucket)
elimination instead of trying all 2^n samples. Its work grows with 2^width (largest
number of neighbours of a node when it is eliminated, at most 24), and gate-based QUBOs
have small widths.

Switching: `Qsolver::Active(solver)` as before; by name with
`Qsolver::Active("elim")` / `"exhaustive"` after `dann5::ocean::RegisterSolvers()`;
default name from `Qsolver::Default(name)`, else env `DANN5_SOLVER`, else `exhaustive`
(used by `Qsolver::Active()` when no solver was set). `d5_ut --solver elim|exhaustive`.
CTest runs `--solver elim`. Python: `Qsolver.Active(D5ElimSolver())`.

Verification: all 149 qwhole, 53 qbin, 45 qbit, 39 qbool blocks give the same solution
sets with both solvers, except one block without an exact solution, where both return the
same 18 lowest-energy samples but print them in a different order. Baselines mark such
blocks `#! NO EXACT SOLUTION`, and their solution lines are not compared. All five suites
together: 0.17 s (exhaustive: qwhole alone 155-192 s, qint infeasible).

Qint with the new solver: 60 of 65 checked blocks correct. Open: nested Qint subtraction;
`r = r * x` (11 missing); `_3_ = x + y` with x, y of 2 qubits; Factorial (2 missing);
`x == (y + z)` is right when solved directly but printed wrong in the unit test.
Also fixed today: Qint prints its declared width (repeated sign Q bits not counted); a
Qint input of `==` is sign extended; the Qint comparison helper had one Q bit too many.

## 10. Fixes and decisions on 27–28 Dec 2026

Decisions (Voya):
- **Qbin widths**: zero-extended, like Qwhole; Qint is sign extended.
- **0 / 0**: `a / b` stays `a == q * b`, so 0 / 0 allows every quotient; the user adds
  `divisor != 0` where needed.
- **Statements mean "there exist"**: a "for all" condition (e.g. primality) can't be one
  statement; use the `valid()` of the opposite (e.g. `p == a * b, a > 1, b > 1`).
- **Exact and compromise test sections**: every group of operations has `<Kind>UTest`
  (exact: a difference is an error) and `<Kind>CompromiseUTest` (statements with no exact
  solution: the baseline compares only their `valid: false`; a difference is a warning).

Code bugs fixed (each verified by the checker and, from bug 9 on, by a script that
recomputes every intermediate result in the solution rows):
1. A subtraction or division whose first operand is an operation (`p = 6 * s - 1`) used
   the operation where its result was needed.
2. Nested Qint subtraction `z - (y - x)`: the inner equation was not compiled and the
   outer sum used the wrong width.
3. (A test typo, not a code bug.)
4. and 5. Carries of additions that share a repeated sign Q bit got one name and merged
   (`r = r * x`, `-4 = p * q * r`).
6. A new statement didn't clear results left in shared Q cells by an earlier solve.
7. Carries of two additions into the same user variable got one name and merged
   (`{ p % 3 != 0; p % 5 != 0 }`); also fixed Qint `y / x` (-1 / -1).
8. A node known in one statement of a block was free in the others
   (`{ p = 6s + 1; p == a * b; a > 1; b > 1 }` gave 6s as well as 25).
9. Nested sums: the inner sum of a fused addition had no solution and printed as 1s.
   `Qadd::add()` now computes it from the operands' solutions; a value whose Q bits have
   no solution prints as U. The old baselines had 170 (qwhole) and 304 (qint) wrong
   intermediate values.
10. A node the finalized compiler substituted had no solution in later statements
    (`{ r = (x + y) * 2; r == m }` printed r = 7). `QuboCompiler::addKnown()` adds known
    node values to every evaluation; `D5ElimSolver` and `D5QuboSolver` call it
    (`DwaveSolver` not yet).
11. Derived-operation widths (rule in section 2): a 1-qubit divisor crashed; quotients
    and differences were too narrow, so solutions were missing (`5 - x` gave 2 of 4);
    every Qint division compared with `==` crashed. Every changed statement only gained
    rows.

New types: **Qufixed** and **Qfixed**, quantum fixed-point numbers (`Qufixed.h`,
`Qfixed.h`, `Qfixedpoint.h`; rules in `Qufixed.h`).

Result: all seven suites (qbit, qbool, qbin, qwhole, qint, qufixed, qfixed) pass on Linux
(Clang) and Windows (MSVC v145) with the elimination solver. Checker verdicts: qbit 42
correct; qbool 25 correct, 1 compromise; qbin 36 / 2; qwhole 83 / 2; qint 82.
