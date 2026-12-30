#!/usr/bin/env bash
# Creates the dann5 environment and installs what the library, the tests
# and the notebooks need (scripts/requirements.txt). dann5 itself is built
# from this repository afterwards, by pypi-install-local.sh.
#
#       scripts/venv-create.sh [python]
#
# 'python' is the interpreter to build the environment with, e.g. python3.12;
# dann5 4.0 supports 3.11 to 3.13. Set DANN5_VENV to put the environment
# somewhere other than ~/Envs/dann5.
set -euo pipefail

source "$(dirname "${BASH_SOURCE[0]}")/_dann5env.sh"

PY="${1:-python3}"
command -v "$PY" >/dev/null || { echo "no such interpreter: $PY" >&2; exit 1; }

"$PY" - <<'PYEOF'
import sys
if sys.version_info < (3, 11) or sys.version_info >= (3, 14):
    sys.exit("dann5 4.0 supports Python 3.11 to 3.13, this is %d.%d"
             % sys.version_info[:2])
PYEOF

if [ -d "$DANN5_VENV" ]; then
    echo "An environment already exists at $DANN5_VENV."
    read -r -p "Delete it and start again (y/n)? [n]: " again
    [ "${again:-n}" = "y" ] || { echo "Keeping it."; exit 0; }
    rm -rf "$DANN5_VENV"
fi

echo "Creating $DANN5_VENV with $("$PY" --version) ..."
mkdir -p "$(dirname "$DANN5_VENV")"
"$PY" -m venv "$DANN5_VENV"

source "$DANN5_ACTIVATE"
python -m pip install --upgrade pip
python -m pip install -r "$DANN5_SCRIPTS/requirements.txt"
python -m ipykernel install --user --name dann5 --display-name "dann5"

echo
echo "Done. Next:"
echo "    source $DANN5_SCRIPTS/activate.sh"
echo "    $DANN5_SCRIPTS/pypi-install-local.sh     # build and install dann5"
echo "    $DANN5_SCRIPTS/jupyter.sh                # open the notebooks"
