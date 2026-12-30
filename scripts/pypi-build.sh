#!/usr/bin/env bash
# Builds the dann5 source distribution and wheel into pypi_package/dist.
#
#       scripts/pypi-build.sh
#
#       scripts/pypi-build.sh [--no-stage]
#
# The modules this build produced are staged into pypi_package/dann5 first
# (stage-modules.sh), so the wheel holds the code you just built and not
# whatever was left there. --no-stage packages what is already there, which
# is what CI does when it has staged them itself.
#
# dist/ is EMPTIED first. It is in .gitignore, so it survives branch
# switches, and an old wheel left in it would be installed or uploaded
# along with the new one: 'twine upload dist/*' uploads every file there.
#
# The wheel is tagged for the Python that builds it, e.g.
# cp313-cp313-linux_x86_64: see BinaryDistribution in setup.py. One wheel
# is one platform and one Python version; the nine of a release are built
# by .github/workflows/wheels.yml.
set -euo pipefail

source "$(dirname "${BASH_SOURCE[0]}")/_dann5env.sh"

[ "${1:-}" = "--no-stage" ] || "$DANN5_SCRIPTS/stage-modules.sh"

[ -f "$DANN5_ACTIVATE" ] || {
    echo "There is no dann5 environment at $DANN5_VENV." >&2
    echo "Create it with:  $DANN5_SCRIPTS/venv-create.sh" >&2
    exit 1
}
source "$DANN5_ACTIVATE"

cd "$DANN5_ROOT/pypi_package"
version="$(python -c "import re,io;print(re.search(r'version\s*=\s*[\"\x27]([^\"\x27]+)',io.open('setup.py',encoding='utf-8').read()).group(1))")"
echo "Building dann5 $version"

if [ -d dist ] && [ -n "$(ls -A dist 2>/dev/null)" ]; then
    echo "Emptying $(pwd)/dist:"
    ls dist | sed 's/^/    /'
    rm -rf dist
fi
rm -rf build *.egg-info

python -m build --sdist
python -m build --wheel
twine check dist/*

echo
echo "Built into $(pwd)/dist:"
ls dist | sed 's/^/    /'
echo
echo "Next:  $DANN5_SCRIPTS/pypi-install-local.sh   (install it here)"
echo "   or:  $DANN5_SCRIPTS/pypi-deploy.sh $version  (upload it to PyPI)"
