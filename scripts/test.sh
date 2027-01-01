#!/usr/bin/env bash
# Runs the dann5 tests.
#
#       scripts/test.sh [cpp|py|all] [suite ...]
#
#   cpp   the C++ unit tests (ctest, one test per suite), built in build/
#   py    the Python unit tests, which exercise the d5, d5o and d5q modules
#   all   both (the default)
#
# A suite name, e.g. qwhole or paging, runs only that one.
set -euo pipefail

source "$(dirname "${BASH_SOURCE[0]}")/_dann5env.sh"

what="${1:-all}"; [ $# -gt 0 ] && shift || true
status=0

run_cpp() {
    local build="$DANN5_ROOT/build"
    [ -d "$build" ] || {
        echo "No build folder. Configure it first:" >&2
        echo "    cmake -S \"$DANN5_ROOT\" -B \"$build\"" >&2
        return 1
    }
    cmake --build "$build" -j"$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 2)"
    if [ $# -gt 0 ]; then
        ( cd "$DANN5_ROOT/d5_ta" && "$build/d5_ta/d5_ut" "$@" )
    else
        ctest --test-dir "$build" --output-on-failure
    fi
}

run_py() {
    [ -f "$DANN5_ACTIVATE" ] || {
        echo "There is no dann5 environment at $DANN5_VENV." >&2
        echo "Create it with:  $DANN5_SCRIPTS/venv-create.sh" >&2
        return 1
    }
    source "$DANN5_ACTIVATE"
    python -c "import dann5.d5, dann5.d5o, dann5.d5q" || {
        echo "The dann5 modules do not import." >&2
        echo "Build and install them:  $DANN5_SCRIPTS/pypi-install-local.sh" >&2
        return 1
    }
    local tests="$DANN5_ROOT/d5_ta/d5_py"
    [ -d "$tests" ] || { echo "No Python tests in $tests yet."; return 0; }
    ( cd "$tests" && python -m pytest -q "$@" )
}

case "$what" in
    cpp) run_cpp "$@" || status=$? ;;
    py)  run_py "$@"  || status=$? ;;
    all) run_cpp || status=$?; echo; run_py || status=$? ;;
    *)   echo "usage: test.sh [cpp|py|all] [suite ...]" >&2; exit 2 ;;
esac
exit $status
