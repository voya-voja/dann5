#!/usr/bin/env bash
# Builds dann5 from this repository and installs it into the dann5
# environment, so that the environment holds the code you are working on.
#
#       scripts/pypi-install-local.sh [--no-build]
#
# --no-build installs what is already in pypi_package/dist.
set -euo pipefail

source "$(dirname "${BASH_SOURCE[0]}")/_dann5env.sh"

[ "${1:-}" = "--no-build" ] || "$DANN5_SCRIPTS/pypi-build.sh"

source "$DANN5_ACTIVATE"
cd "$DANN5_ROOT/pypi_package"

wheel="$(ls dist/dann5-*.whl 2>/dev/null | head -1 || true)"
[ -n "$wheel" ] || { echo "No wheel in $(pwd)/dist. Run pypi-build.sh." >&2; exit 1; }

python -m pip install --force-reinstall "$wheel"
echo
python -c "import dann5, dann5.d5, dann5.d5o, dann5.d5q; print('dann5', dann5.__file__); print('d5, d5o and d5q all import')"
