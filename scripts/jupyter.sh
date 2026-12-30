#!/usr/bin/env bash
# Opens the dann5 notebooks in JupyterLab.
#
#       scripts/jupyter.sh [notebook]
#
# It starts in the repository's notebooks folder, so the chapters are the
# first thing you see, and it stays in the foreground: Ctrl-C stops the
# server. Give a file name to open that chapter straight away.
set -euo pipefail

source "$(dirname "${BASH_SOURCE[0]}")/_dann5env.sh"

[ -f "$DANN5_ACTIVATE" ] || {
    echo "There is no dann5 environment at $DANN5_VENV." >&2
    echo "Create it with:  $DANN5_SCRIPTS/venv-create.sh" >&2
    exit 1
}
source "$DANN5_ACTIVATE"

cd "$DANN5_ROOT/notebooks"
echo "JupyterLab in $(pwd) -- Ctrl-C to stop"
exec jupyter lab "$@"
