# Development shell for Mixeer (RIOT OS firmware + Linux companion app).
#
#   nix-shell                 # enter the shell
#   make -C firmware          # build for the default board (weact-f411ce)
#   make -C firmware BOARD=native64 all term   # run the simulator on the host
{ pkgs ? import <nixpkgs> { } }:

let
  python = pkgs.python3.withPackages (ps: with ps; [
    pyserial   # RIOT's pyterm + companion app serial transport
    psutil     # used by some RIOT tooling
    pexpect    # RIOT test scripts (make test)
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
    gcc-arm-embedded    # arm-none-eabi-* (STM32, RP2040 ARM, nRF, SAM, ...)
    # The host gcc from stdenv is used for BOARD=native64.

    # --- flashing / debugging -----------------------------------------------
    openocd
    dfu-util            # default programmer for the WeAct Black Pill boards
    stlink
    picotool            # Raspberry Pi Pico boards
    tio                 # serial terminal (alternative to `make term`)

    # --- editor support -------------------------------------------------------
    clang-tools         # clangd, clang-format; use `make compile-commands`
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

    if [ ! -f "$RIOTBASE/Makefile.include" ]; then
      echo "RIOT submodule missing, run: git submodule update --init --depth 1"
    fi

    echo "Mixeer dev shell: RIOT $(git -C "$RIOTBASE" describe --tags 2>/dev/null || echo '?'), $(arm-none-eabi-gcc --version | head -n1)"
  '';
}
