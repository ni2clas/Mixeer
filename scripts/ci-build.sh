#!/usr/bin/env bash
# Build every supported firmware configuration, or only those of the given
# boards. Needs the dev shell:
#
#   nix-shell --run 'scripts/ci-build.sh'                  # all
#   nix-shell --run 'scripts/ci-build.sh esp32s3-devkit'   # one board
#   nix-shell --run 'scripts/ci-build.sh examples'         # examples/*
#   scripts/ci-build.sh --boards-json                      # list for the CI matrix
#
# Every directory in firmware/targets/ must have at least one entry in
# CONFIGS, so a new target can't silently go untested. Every examples/*/
# with a Makefile is built as it is, under the pseudo board "examples".
set -uo pipefail

# BOARD  MIXEER_CHANNELS  [extra make variables...]
# For each target: the smallest and largest channel count, faders mixed
# with encoders (MIXEER_ENCODERS: comma separated, no spaces), and every
# non-default component the target supports.
CONFIGS=(
    "native64          1  MIXEER_ENCODERS="
    "native64          8"
    "native64          8  MIXEER_ENCODERS= MIXEER_STORAGE=none"
    "esp32s3-devkit    1"
    "esp32s3-devkit    8"
    "esp32s3-devkit    8  MIXEER_ENCODERS=4,5,6,7"
    "esp32s3-devkit    8  MIXEER_ENCODERS=0,1,2,3,4,5,6,7"
    "esp32s3-devkit    4  MIXEER_MOTOR=riot MIXEER_ENCODERS=1"
    "esp32-wroom-32    1  MIXEER_DISPLAY=none"
    "esp32-wroom-32    6"
    "esp32-wroom-32    6  MIXEER_ENCODERS=0,5"
    "mixeer-nrf52840dk 1"
    "mixeer-nrf52840dk 8"
    "mixeer-nrf52840dk 8  MIXEER_ENCODERS=1,2,7"
)

root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"

examples=()
for mk in "$root"/examples/*/Makefile; do
    [ -f "$mk" ] && examples+=("$(dirname "$mk")")
done

all_boards() {
    for c in "${CONFIGS[@]}"; do
        read -r board _ <<<"$c"
        echo "$board"
    done | awk '!seen[$0]++'
    [ ${#examples[@]} -eq 0 ] || echo examples
}

if [ "${1:-}" = "--boards-json" ]; then
    all_boards | python3 -c 'import json,sys; print(json.dumps(sys.stdin.read().split()))'
    exit 0
fi

# every target needs CI coverage (grep without -q: with pipefail, an early
# exit would fail the pipe through SIGPIPE)
missing=0
for dir in "$root"/firmware/targets/*/; do
    target="$(basename "$dir")"
    if ! all_boards | grep -x "$target" >/dev/null; then
        echo "error: firmware/targets/$target has no entry in CONFIGS of $0" >&2
        missing=1
    fi
done
[ "$missing" -eq 0 ] || exit 1

boards=("$@")
[ ${#boards[@]} -gt 0 ] || mapfile -t boards < <(all_boards)
selected() { printf '%s\n' "${boards[@]}" | grep -x "$1" >/dev/null; }

in_ci() { [ -n "${GITHUB_ACTIONS:-}" ]; }
logdir="$(mktemp -d)"
results=()
failed=0

# build <name> <make arguments...>
build() {
    local name="$1" log
    shift
    log="$logdir/$(echo "$name" | tr ' =/' '___').log"
    in_ci && echo "::group::$name"
    echo "=== $name"

    if make "$@" -j"$(nproc)" all >"$log" 2>&1; then
        size="$(grep -E '^ +[0-9]+' "$log" | awk '{print $1 + $2 " B flash"}' | tail -n1)"
        results+=("ok    $name  ($size)")
    else
        results+=("FAIL  $name")
        failed=1
        tail -n 40 "$log"
        in_ci && echo "::error title=Build failed::$name"
    fi
    in_ci && echo "::endgroup::"
}

for c in "${CONFIGS[@]}"; do
    read -r board channels extra <<<"$c"
    selected "$board" || continue
    # shellcheck disable=SC2086  # $extra holds several make arguments
    build "$board MIXEER_CHANNELS=$channels${extra:+ $extra}" \
        -C "$root/firmware" BOARD="$board" MIXEER_CHANNELS="$channels" $extra
done

if selected examples; then
    for dir in "${examples[@]}"; do
        build "examples/$(basename "$dir")" -C "$dir"
    done
fi

echo
echo "=== Summary"
printf '%s\n' "${results[@]}"
rm -rf "$logdir"
exit "$failed"
