#!/usr/bin/env bash
# Validate the SDF models in this directory against RFC 9880.
#
#   nix-shell --run model/validate.sh        # all *.sdf.json here
#   model/validate.sh path/to/other.sdf.json
#
# The CDDL grammar is RFC 9880 Appendix A. It isn't stored in the repo:
# the RFC is downloaded once into model/.cache/. As the RFC describes, the
# strict "validation syntax" (which catches typos such as "writeable") is
# the grammar without all lines that contain EXTENSION-POINT.
set -euo pipefail

here="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cache="$here/.cache"
rfc="$cache/rfc9880.txt"
grammar="$cache/sdf-validation.cddl"

command -v cddl >/dev/null || { echo "error: cddl not found, run inside nix-shell" >&2; exit 1; }

if [ ! -s "$rfc" ]; then
    mkdir -p "$cache"
    echo "Downloading RFC 9880 ..."
    curl -fsSL --retry 3 -o "$rfc.tmp" https://www.rfc-editor.org/rfc/rfc9880.txt
    mv "$rfc.tmp" "$rfc"
fi

# Appendix A: from "start = sdf-syntax" up to the heading of Appendix B,
# without the heading and the 3 spaces of RFC indentation
sed -n '/^   start = sdf-syntax$/,/^Appendix B\./p' "$rfc" \
    | sed '$d' | sed 's/^   //' | grep -v 'EXTENSION-POINT' > "$grammar"

# Removing the EXTENSION-POINT lines also removes the definition of
# sdftype-name (its line ends in "; EXTENSION-POINT"), but the remaining
# "$SDF-EXTENSION-SDFTYPE .within sdftype-name" still refers to it.
grep -q '^sdftype-name = ' "$grammar" ||
    grep '^   sdftype-name = ' "$rfc" | sed 's/^   //; s/ *;.*$//' >> "$grammar"

if ! grep -q '^start = sdf-syntax$' "$grammar" || [ "$(wc -l < "$grammar")" -lt 150 ]; then
    echo "error: could not extract the CDDL grammar from $rfc" >&2
    exit 1
fi

if [ $# -eq 0 ]; then
    set -- "$here"/*.sdf.json
fi

failed=0
for model in "$@"; do
    # cddl prints the mismatch on failure; Ruby deprecation noise is dropped
    if out="$(cddl "$grammar" validate "$model" 2>&1)"; then
        echo "ok    $(basename "$model")"
    else
        echo "FAIL  $(basename "$model")"
        grep -v -e 'warning: .* was loaded from the standard library' \
                -e 'You can add .* to your Gemfile' \
                -e $'^\tfrom ' -e '^\*\*\* Unused rule' <<<"$out" \
            | cut -c1-300 | sed 's/^/      /'
        failed=1
    fi
done
exit "$failed"
