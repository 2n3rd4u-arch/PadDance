#!/bin/bash
# device/build.sh OUT: libA5sInstall.dylib (next to OUT; own IPAs, see a5s_install.c) and libA5sTouch.dylib, Skeuse's touch power fix alone. Their copy sits in the GPU library, which backboardd
# does not load with software rendering; without the fix touch dies after the screen has been locked.
set -euo pipefail; cd "$(dirname "$0")/.."; T=third_party/Skeuse/tools; B=${THEOS:-$HOME/theos}/toolchain/linux/iphone/bin; SDK=$(ls -d "$B"/../../../../sdks/iPhoneOS*.sdk | head -1); D=$(mktemp -d); trap 'rm -rf "$D"' EXIT
"$B/clang" -target armv7s-apple-ios6.0 -isysroot "$SDK" -O1 -fno-stack-protector -w -c $T/skeuse_mtpower.c -o "$D/t.o"
"$B/ld" -arch armv7s -dylib -ios_version_min 6.0 -install_name /usr/lib/libA5sTouch.dylib -undefined dynamic_lookup -o "$1" "$D/t.o" $T/ondevice/tbd/{CoreFoundation,IOKit,libSystem}.tbd 2>/dev/null
"$B/ldid" -S "$1"
# next to OUT: a5s_wifi_link, tells a5s_wifi_dhcp.sh whether Wi-Fi is joined
"$B/clang" -target armv7s-apple-ios6.0 -isysroot "$SDK" -O1 -fno-stack-protector -w -c device/a5s_wifi_link.c -o "$D/wl.o"
"$B/ld" -arch armv7s -ios_version_min 6.0 -syslibroot "$SDK" -e _main -o "$(dirname "$1")/a5s_wifi_link" "$D/wl.o" -lSystem 2>/dev/null; "$B/ldid" -S "$(dirname "$1")/a5s_wifi_link"
# next to OUT: a5s_oscar, loads the M7 motion coprocessor's firmware
"$B/clang" -target armv7s-apple-ios6.0 -isysroot "$SDK" -O1 -fno-stack-protector -w -c device/a5s_oscar.c -o "$D/o.o"
"$B/ld" -arch armv7s -ios_version_min 6.0 -syslibroot "$SDK" -e _main -o "$(dirname "$1")/a5s_oscar" "$D/o.o" -framework CoreFoundation -lSystem 2>/dev/null; "$B/ldid" -S "$(dirname "$1")/a5s_oscar"
# next to OUT: libA5sLocGuard.dylib, keeps locationd away from the modem's services
"$B/clang" -target armv7s-apple-ios6.0 -isysroot "$SDK" -O1 -fno-stack-protector -w -c device/a5s_locguard.c -o "$D/g.o"; O="$(dirname "$1")/libA5sLocGuard.dylib"
"$B/ld" -arch armv7s -dylib -ios_version_min 6.0 -install_name /usr/lib/libA5sLocGuard.dylib -undefined dynamic_lookup -syslibroot "$SDK" -o "$O" "$D/g.o" -lSystem 2>/dev/null; "$B/ldid" -S "$O"
openssl req -x509 -newkey rsa:2048 -nodes -keyout /dev/null -subj "/CN=Installed from your computer" -days 9000 -outform DER -out "$D/c.der" 2>/dev/null
{ echo "static const unsigned char a5s_cert[] = {"; od -An -v -tx1 "$D/c.der" | sed 's/ \([0-9a-f][0-9a-f]\)/0x\1,/g'; echo "};"; } > "$D/a5s_cert.h"
echo "--- !tapi-tbd
tbd-version: 4
targets: [ armv7s-ios ]
install-name: /usr/lib/libmis.dylib
exports:
  - targets: [ armv7s-ios ]
    symbols: [ _MISValidateSignatureAndCopyInfo, _kMISValidationInfoEntitlements, _kMISValidationInfoSignerCertificate, _kMISValidationInfoSigningID ]
..." > "$D/libmis.tbd"
"$B/clang" -target armv7s-apple-ios6.0 -isysroot "$SDK" -I"$D" -O1 -fno-stack-protector -w -c device/a5s_install.c -o "$D/i.o"; O="$(dirname "$1")/libA5sInstall.dylib"
"$B/ld" -arch armv7s -dylib -ios_version_min 6.0 -install_name /usr/lib/libA5sInstall.dylib -syslibroot "$SDK" -o "$O" "$D/i.o" "$D/libmis.tbd" -framework CoreFoundation -lSystem 2>/dev/null
"$B/ldid" -S "$O"
"$B/clang" -target armv7s-apple-ios6.0 -isysroot "$SDK" -O1 -fno-stack-protector -w -c device/a5s_lockbot.c -o "$D/l.o"; O="$(dirname "$1")/libA5sLockbot.dylib"
"$B/ld" -arch armv7s -dylib -ios_version_min 6.0 -install_name /usr/lib/libA5sLockbot.dylib -syslibroot "$SDK" -o "$O" "$D/l.o" -lSystem 2>/dev/null
"$B/ldid" -S "$O"
"$B/clang" -target armv7s-apple-ios6.0 -isysroot "$SDK" -O1 -marm -fno-stack-protector -w -c device/a5s_clock.c -o "$D/k.o"; O="$(dirname "$1")/a5s_clock"
"$B/ld" -arch armv7s -ios_version_min 6.0 -syslibroot "$SDK" -e _main -o "$O" "$D/k.o" -framework CoreFoundation -framework IOKit -lSystem 2>/dev/null
"$B/ldid" -S "$O"
# a5s_backboardd: backboardd launch wrapper honoring the GPU settings pane pref (j85m only installs it)
"$B/clang" -target armv7s-apple-ios6.0 -isysroot "$SDK" -O1 -fno-stack-protector -w -c device/a5s_backboardd.c -o "$D/bbw.o"; O="$(dirname "$1")/a5s_backboardd"
"$B/ld" -arch armv7s -ios_version_min 6.0 -syslibroot "$SDK" -e _main -o "$O" "$D/bbw.o" -framework CoreFoundation -lSystem 2>/dev/null
"$B/ldid" -S "$O"
# libA5sDisplayPrefs: top-level Settings > GPU settings pane controller (MobileSubstrate tweak for Preferences)
"$B/clang" -target armv7s-apple-ios6.0 -isysroot "$SDK" -O1 -fno-stack-protector -w -c device/a5s_displayprefs.c -o "$D/adp.o"; O="$(dirname "$1")/libA5sDisplayPrefs.dylib"
"$B/ld" -arch armv7s -dylib -ios_version_min 6.0 -install_name /usr/lib/libA5sDisplayPrefs.dylib -undefined dynamic_lookup -o "$O" "$D/adp.o" $T/ondevice/tbd/{CoreFoundation,IOKit,libSystem}.tbd 2>/dev/null
"$B/ldid" -S "$O"
