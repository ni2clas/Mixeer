# Espressif's prebuilt Xtensa GCC (ESP32, ESP32-S2, ESP32-S3), patched to run
# on NixOS. Version pinned to what RIOT expects, see
# RIOT/dist/tools/esptools/install.sh (ESP32_GCC_RELEASE).
{ stdenv, fetchurl, autoPatchelfHook, zlib }:

stdenv.mkDerivation rec {
  pname = "xtensa-esp-elf";
  version = "14.2.0_20241119";

  src = fetchurl {
    url = "https://github.com/espressif/crosstool-NG/releases/download/esp-${version}/xtensa-esp-elf-${version}-x86_64-linux-gnu.tar.xz";
    sha256 = "0xn6810mpnf9fq2lcdfl6p0fzrqhzn9rv2jc1smwkhvmsbrxrrp3";
  };

  nativeBuildInputs = [ autoPatchelfHook ];
  buildInputs = [ stdenv.cc.cc.lib zlib ];

  dontConfigure = true;
  dontBuild = true;
  dontStrip = true;   # target libraries must stay untouched

  installPhase = ''
    runHook preInstall
    cp -r . $out
    runHook postInstall
  '';
}
