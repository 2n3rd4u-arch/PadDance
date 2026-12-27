#!/bin/sh
# Builds A5sCTCalls.dylib next to its source (needs Theos). Use: device/calls/build.sh OUTDIR
set -eu
cd "$(dirname "$0")"; out=${1:-.}; T=${THEOS:-$HOME/theos}; B=$T/toolchain/linux/iphone/bin; SDK=$(ls -d "$T"/sdks/iPhoneOS*.sdk | head -1)
"$B/clang" -target armv7s-apple-ios6.0 -isysroot "$SDK" -O1 -Wall -fblocks -fno-stack-protector -c A5sCTCalls.c -o "$out/A5sCTCalls.o"
"$B/ld" -arch armv7s -ios_version_min 6.0 -syslibroot "$SDK" -dylib -install_name /Library/MobileSubstrate/DynamicLibraries/A5sCTCalls.dylib -o "$out/A5sCTCalls.dylib" "$out/A5sCTCalls.o" -framework CoreFoundation -lSystem
"$B/ldid" -S "$out/A5sCTCalls.dylib"; rm -f "$out/A5sCTCalls.o"
