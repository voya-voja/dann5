#!/usr/bin/env bash
# Activates the dann5 environment.
#
#       source scripts/activate.sh
#
# It has to be SOURCED, not run: a script runs in a shell of its own, and
# activating an environment there leaves this shell untouched.
#
# Set DANN5_VENV to use an environment somewhere other than ~/Envs/dann5.

if [ "${BASH_SOURCE[0]}" = "$0" ]; then
    echo "activate.sh has to be sourced, not run:" >&2
    echo "    source ${0}" >&2
    exit 1
fi

source "$(dirname "${BASH_SOURCE[0]}")/_dann5env.sh"

if [ ! -f "$DANN5_ACTIVATE" ]; then
    echo "There is no dann5 environment at $DANN5_VENV." >&2
    echo "Create it with:  $DANN5_SCRIPTS/venv-create.sh" >&2
    return 1
fi

source "$DANN5_ACTIVATE"
echo "dann5 environment active: $DANN5_VENV"
python -c "import dann5" 2>/dev/null \
    || echo "    (dann5 is not installed yet: run scripts/pypi-install-local.sh)"
