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

    echo "Mixeer dev shell: RIOT $(git -C "$RIOTBASE" describe --tags 2>/dev/null || echo '?'), $(arm-none-eabi-gcc -dumpversion) (arm), $(xtensa-esp32-elf-gcc -dumpversion) (xtensa)"
  '';
}
