# Development shell for Mixeer (RIOT OS firmware and its test tools).
#
#   nix-shell                 # enter the shell
#   make -C firmware          # build for the default board (esp32s3-devkit)
#   make -C firmware BOARD=native64 all term   # run the simulator on the host
{ pkgs ? import (import ./nix/nixpkgs.nix) { } }:

let
  xtensa-esp-elf = pkgs.callPackage ./nix/xtensa-esp-elf.nix { };

  python = pkgs.python3.withPackages (ps: with ps; [
    pyserial   # RIOT's pyterm + protocol test tool (tools/protocol)
    psutil     # used by some RIOT tooling
    pexpect    # RIOT test scripts (make test)
    cbor2      # protocol test tool (tools/protocol)
    pytest     # protocol tests (tools/protocol/tests)
  ]);
in
pkgs.mkShell {
  name = "mixeer";

  packages = with pkgs; [
    # --- build tooling ---------------------------------------------------
    gnumake
    git
    unzip
    wget
    curl
    which
    pkg-config
    python

    # --- toolchains --------------------------------------------------------
    gcc-arm-embedded    # arm-none-eabi-* (nRF52840, STM32, ...)
    xtensa-esp-elf      # xtensa-esp32{,s3}-elf-* (ESP32, ESP32-S3)
    # The host gcc from stdenv is used for BOARD=native64.

    # --- flashing / debugging -----------------------------------------------
    openocd
    esptool             # ESP32 / ESP32-S3 flashing
    dfu-util            # WeAct Black Pill boards
    stlink
    picotool            # Raspberry Pi Pico boards
    bossa               # SAMD21 boards with the Arduino bootloader (XIAO)
    tio                 # serial terminal (alternative to `make term`)

    # --- editor support -------------------------------------------------------
    clang-tools         # clangd, clang-format; use `make compile-commands`
    cddl                # validates the SDF device model, model/validate.sh
  ];

  # Nix' default hardening flags (fortify, PIE, ...) break RIOT's native
  # builds and are irrelevant for bare-metal targets.
  hardeningDisable = [ "all" ];

  shellHook = ''
    # stdenv exports host tool names (OBJCOPY=objcopy, ...), which would
    # override RIOT's per-architecture toolchain selection.
    unset CC CXX CPP LD AR AS NM OBJCOPY OBJDUMP RANLIB READELF SIZE STRIP STRINGS

    export MIXEER_ROOT="$PWD"
    export RIOTBASE="$PWD/RIOT"

    # RIOT is pinned and fetched by a script (no submodule, see the script)
    if [ ! -f "$RIOTBASE/Makefile.include" ]; then
      ./scripts/fetch-riot.sh || echo "warning: fetching RIOT failed, run ./scripts/fetch-riot.sh"
    fi

    # RIOT's ESP32 build runs esptool from a pip venv it creates in
    # RIOT/dist/tools/esptools/venv. That venv points at the Nix store path of
    # this shell's Python, so it breaks whenever shell.nix changes or the store
    # is garbage collected (and in CI, whose cached RIOT/ keeps the old one).
    # Put nixpkgs' esptool there instead, with the marker RIOT checks for.
    esp_venv="$RIOTBASE/dist/tools/esptools/venv"
    esp_ver=$(sed -n 's/^ESPTOOL_VERSION = //p' "$RIOTBASE/makefiles/tools/esptool.inc.mk" 2>/dev/null)
    if [ -n "$esp_ver" ] && \
       [ "$(readlink "$esp_venv/bin/esptool" 2>/dev/null)" != "${pkgs.esptool}/bin/esptool" -o \
         ! -f "$esp_venv/.version_$esp_ver" ]; then
      rm -rf "$esp_venv"
      mkdir -p "$esp_venv/bin"
      ln -s "${pkgs.esptool}/bin/esptool" "$esp_venv/bin/esptool"
      touch "$esp_venv/.version_$esp_ver"
    fi
    unset esp_venv esp_ver

    echo "Mixeer dev shell: RIOT $(git -C "$RIOTBASE" describe --tags 2>/dev/null || echo '?'), $(arm-none-eabi-gcc -dumpversion) (arm), $(xtensa-esp32-elf-gcc -dumpversion) (xtensa)"
  '';
}
