# Examples

Small Mixeer builds on hardware of their own. Each example is the regular
firmware in [`firmware/`](../firmware) with its own pin tables
(`target/`, passed as `MIXEER_TARGET_DIR`), so it speaks the same
[protocol](../docs/protocol.md) and has the same shell.

| Example | Board | Channels |
|---|---|---|
| [`xiao-two-encoders`](xiao-two-encoders/README.md) | Seeed XIAO SAMD21 | 2 rotary encoders with push buttons, 2 mute LEDs |

Build one with `make -C examples/<name>` in the dev shell; CI builds every
example (`scripts/ci-build.sh examples`).
