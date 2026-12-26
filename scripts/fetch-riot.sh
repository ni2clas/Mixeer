#!/usr/bin/env bash
# Fetch the pinned RIOT release into ./RIOT (shallow clone, ~150 MB).
#
# RIOT is not a git submodule because this repository uses SHA-256 object
# IDs and RIOT's uses SHA-1; git can't mix the two.
#
# To move to another release, update RIOT_TAG and RIOT_COMMIT together,
# then delete ./RIOT and run this script again.
set -euo pipefail

RIOT_URL="https://github.com/RIOT-OS/RIOT.git"
RIOT_TAG="2026.10"
RIOT_COMMIT="78acd33c53c0148496dfc0112c00404f838c4ef7"

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
dest="$root/RIOT"

if [ -d "$dest/.git" ]; then
    have="$(git -C "$dest" rev-parse HEAD)"
    if [ "$have" = "$RIOT_COMMIT" ]; then
        echo "RIOT $RIOT_TAG already present"
        exit 0
    fi
    echo "error: $dest is at $have, expected $RIOT_COMMIT ($RIOT_TAG)." >&2
    echo "       Delete it and run this script again to fetch the pinned release." >&2
    exit 1
fi

if [ -e "$dest" ]; then
    echo "error: $dest exists but is no git checkout, delete it first." >&2
    exit 1
fi

echo "Fetching RIOT $RIOT_TAG ..."
# RIOT tags are annotated, which makes a shallow clone print a harmless
# "refs/tags/... is not a commit!" warning; drop just that line.
git -c advice.detachedHead=false clone --quiet --depth 1 --branch "$RIOT_TAG" \
    "$RIOT_URL" "$dest" 2> >(grep -v 'is not a commit!' >&2)

have="$(git -C "$dest" rev-parse HEAD)"
if [ "$have" != "$RIOT_COMMIT" ]; then
    echo "error: tag $RIOT_TAG resolved to $have, expected $RIOT_COMMIT." >&2
    echo "       The upstream tag changed; check before trusting it." >&2
    exit 1
fi
echo "RIOT $RIOT_TAG fetched"
