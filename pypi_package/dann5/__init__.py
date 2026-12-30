# -*- coding: utf-8 -*-
"""dann5: a quantum programming platform.

Created on Wed Dec 22 22:02:12 2021

@author: Nebojsa.Vojinovic
"""

# The three compiled modules are imported here, in this order, because they
# build on one another: d5o's and d5q's classes derive from d5's, and
# pybind11 can only find a base class that is already registered. Without
# this, 'import dann5.d5q' on its own fails with
#       generic_type: type "CircuitCompiler" referenced unknown base type
#       "dann5::Qcompiler"
# while 'import dann5.d5' followed by 'import dann5.d5q' works. Importing
# the package first makes the order the same either way.
from . import d5
from . import d5o
from . import d5q

# The solvers are registered with d5, and that is deliberate.
#
# Each of the three modules carries its own copy of the dann5 core, so each
# has a registry of its own. A statement's classes are bound in d5, so d5's
# code runs its solve(), and d5's registry is the one it reads: a solver
# registered inside d5o does not reach it. Without this, solve() found no
# solver and crashed the interpreter rather than saying so.
#
# This is why 'import dann5' is the supported way in. Importing d5 on its
# own still works, but nothing has wired a solver to it, and solve() then
# says which solvers are registered -- none.
#
# A solver object itself crosses module boundaries without trouble, so
# d5.Qsolver.Active(d5o.D5ElimSolver()) works whether or not any name is
# registered. The one real fix for the split registry is to build the dann5
# core as one shared library that all three modules link; see
# dann5/17-python-packaging.md in the project notes.
d5.Qsolver.Register("exhaustive", d5o.D5QuboSolver)
d5.Qsolver.Register("elim", d5o.D5ElimSolver)
d5.Qsolver.Register("circuit", d5q.CircuitSolver)

__all__ = ["d5", "d5o", "d5q"]
