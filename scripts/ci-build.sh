#!/usr/bin/env bash
# Build every supported firmware configuration, or only those of the given
# boards. Needs the dev shell:
#
#   nix-shell --run 'scripts/ci-build.sh'                  # all
#   nix-shell --run 'scripts/ci-build.sh esp32s3-devkit'   # one board
#   scripts/ci-build.sh --boards-json                      # list for the CI matrix
#
# Every directory in firmware/targets/ must have at least one entry in
# CONFIGS, so a new target can't silently go untested.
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

all_boards() {
    for c in "${CONFIGS[@]}"; do
        read -r board _ <<<"$c"
        echo "$board"
    done | awk '!seen[$0]++'
}

if [ "${1:-}" = "--boards-json" ]; then
    all_boards | python3 -c 'import json,sys; print(json.dumps(sys.stdin.read().split()))'
    exit 0
fi

# every target needs CI coverage
missing=0
for dir in "$root"/firmware/targets/*/; do
    target="$(basename "$dir")"
    if ! all_boards | grep -qx "$target"; then
        echo "error: firmware/targets/$target has no entry in CONFIGS of $0" >&2
        missing=1
    fi
done
[ "$missing" -eq 0 ] || exit 1

boards=("$@")
[ ${#boards[@]} -gt 0 ] || mapfile -t boards < <(all_boards)

in_ci() { [ -n "${GITHUB_ACTIONS:-}" ]; }
logdir="$(mktemp -d)"
results=()
failed=0

for c in "${CONFIGS[@]}"; do
    read -r board channels extra <<<"$c"
    printf '%s\n' "${boards[@]}" | grep -qx "$board" || continue

    name="$board MIXEER_CHANNELS=$channels${extra:+ $extra}"
    log="$logdir/$(echo "$name" | tr ' =' '__').log"
    in_ci && echo "::group::$name"
    echo "=== $name"

    # shellcheck disable=SC2086  # $extra holds several make arguments
    if make -C "$root/firmware" BOARD="$board" MIXEER_CHANNELS="$channels" $extra \
            -j"$(nproc)" all >"$log" 2>&1; then
        size="$(grep -E '^ +[0-9]+' "$log" | awk '{print $1 + $2 " B flash"}' | tail -n1)"
        results+=("ok    $name  ($size)")
    else
        results+=("FAIL  $name")
        failed=1
        tail -n 40 "$log"
        in_ci && echo "::error title=Build failed::$name"
    fi
    in_ci && echo "::endgroup::"
done

echo
echo "=== Summary"
printf '%s\n' "${results[@]}"
rm -rf "$logdir"
exit "$failed"
