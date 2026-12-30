#!/usr/bin/env bash
# Uploads one version of dann5 to PyPI.
#
#       scripts/pypi-deploy.sh <version>
#
# The version has to be named, and only that version's files are uploaded:
# 'twine upload dist/*' would send up every file in dist, old ones too.
#
# The PyPI token is NOT in this repository and never should be. twine reads
# it from ~/.pypirc or from TWINE_USERNAME=__token__ and TWINE_PASSWORD.
set -euo pipefail

source "$(dirname "${BASH_SOURCE[0]}")/_dann5env.sh"

version="${1:-}"
[ -n "$version" ] || {
    echo "usage: pypi-deploy.sh <version>      e.g. pypi-deploy.sh 4.0.0" >&2
    exit 2
}

source "$DANN5_ACTIVATE"
cd "$DANN5_ROOT/pypi_package"

files=(dist/dann5-"$version".tar.gz dist/dann5-"$version"-*.whl)
for f in "${files[@]}"; do
    [ -f "$f" ] || { echo "missing: $(pwd)/$f -- run pypi-build.sh" >&2; exit 1; }
done

twine check "${files[@]}"
echo
echo "About to upload dann5 $version to PyPI:"
printf '    %s\n' "${files[@]}"
echo "A version on PyPI cannot be replaced or re-used, only yanked."
read -r -p "Upload (y/n)? [n]: " deploy
[ "${deploy:-n}" = "y" ] || { echo "Not uploaded."; exit 0; }

twine upload "${files[@]}"
