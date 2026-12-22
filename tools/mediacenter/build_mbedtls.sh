#!/bin/sh
# Cross-compiles a static Mbed TLS (Apache-2.0, https://www.trustedfirmware.org/projects/mbed-tls/)
# for the DE10-Nano HPS. FFmpeg uses it for https: the IPTV channel lists and
# streams. Install it into the FFmpeg prefix before build_ffmpeg.sh, which
# then turns https on.
#
# usage: build_mbedtls.sh <mbedtls source dir> <install prefix> [cross prefix]
#   cross prefix defaults to arm-none-linux-gnueabihf- (the CI toolchain)
set -e

SRC=$(cd "$1" && pwd)
PREFIX=$2
CROSS=${3:-arm-none-linux-gnueabihf-}
mkdir -p "$PREFIX/lib" "$PREFIX/include"
PREFIX=$(cd "$PREFIX" && pwd)

BUILD=$(mktemp -d)
cp -R "$SRC/." "$BUILD/"
make -C "$BUILD/library" -j"$(nproc)" \
	CC="${CROSS}gcc" AR="${CROSS}ar" \
	CFLAGS="-O2 -mcpu=cortex-a9 -mfpu=neon -mfloat-abi=hard -fPIC" \
	libmbedcrypto.a libmbedx509.a libmbedtls.a
cp "$BUILD/library/libmbedcrypto.a" "$BUILD/library/libmbedx509.a" "$BUILD/library/libmbedtls.a" "$PREFIX/lib/"
rm -rf "$PREFIX/include/mbedtls" "$PREFIX/include/psa"
cp -R "$BUILD/include/mbedtls" "$BUILD/include/psa" "$PREFIX/include/"
echo "mbedtls: $PREFIX/lib/libmbedtls.a libmbedx509.a libmbedcrypto.a"
rm -rf "$BUILD"
