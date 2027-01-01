#!/usr/bin/env bash
# Copies the d5, d5o and d5q modules this build produced into
# pypi_package/dann5, so that the package holds the code you just built.
#
#       scripts/stage-modules.sh [build-folder]
#
# The folder is EMPTIED of modules first. A wheel carries one platform's
# modules for one Python version, and setup.py names them by pattern, so a
# module left over from another build would be packaged along with them.
#
# The modules keep the names CMake gave them, e.g.
# d5.cpython-313-x86_64-linux-gnu.so: that name carries the Python version
# and the platform, and Python only imports the one that matches.
set -euo pipefail

source "$(dirname "${BASH_SOURCE[0]}")/_dann5env.sh"

build="${1:-$DANN5_ROOT/build}"
dest="$DANN5_ROOT/pypi_package/dann5"

[ -d "$build" ] || { echo "no build folder: $build" >&2; exit 1; }

modules=()
while IFS= read -r m; do modules+=("$m"); done < <(
    find "$build" -maxdepth 3 \
         \( -name 'd5*.so' -o -name 'd5*.pyd' -o -name 'd5*.dylib' \) \
         -not -path '*/CMakeFiles/*' | sort)

[ ${#modules[@]} -gt 0 ] || {
    echo "no d5, d5o or d5q module under $build -- build them first:" >&2
    echo "    cmake --build \"$build\"" >&2
    exit 1
}

old=$(find "$dest" -maxdepth 1 \
      \( -name '*.so' -o -name '*.pyd' -o -name '*.dylib' \) | sort)
if [ -n "$old" ]; then
    echo "Removing the modules already in pypi_package/dann5:"
    echo "$old" | sed "s|$dest/|    |"
    echo "$old" | xargs rm -f
fi

echo "Staging into pypi_package/dann5:"
for m in "${modules[@]}"; do
    cp -p "$m" "$dest/"
    echo "    $(basename "$m")"
done
