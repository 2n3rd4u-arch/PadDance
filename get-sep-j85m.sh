#!/bin/bash
# ./get-sep-j85m.sh ECID [SEPNONCE]: makes boot/sep-firmware.img4 and boot/sep-restore.img4 for Touch ID on the iPad mini 3 Wi-Fi.
# SENDS THE ECID TO APPLE's signing server. 10.3.3 (14G60) is the last version Apple signs SEP tickets for this iPad with.
# Needs Legacy iOS Kit's saved iPad4,7 14G60 manifest + sep-firmware.j85m.RELEASE-14G60.im4p in $KIT/saved/iPad4,7/
# (Kit downloads them when it runs an iPad4,7 restore; the firmware also sits in the 10.3.3 iPad IPSW, Firmware/all_flash/).
set -euo pipefail; cd "$(dirname "$0")"
if [ -z "${KIT:-}" ]; then
  for d in "$HOME/Legacy-iOS-Kit" "$(dirname "$PWD")/Legacy-iOS-Kit-main" "$(dirname "$PWD")/Legacy-iOS-Kit" "$PWD/third_party/Legacy-iOS-Kit" "$PWD/../Legacy-iOS-Kit-main"; do
    [ -x "$d/bin/macos/img4" ] || [ -x "$d/bin/linux/x86_64/img4" ] && { KIT=$d; break; }; done
fi
K=${KIT:-$HOME/Legacy-iOS-Kit}; B=$K/bin/linux/x86_64; [ "$(uname -s)" = Darwin ] && B=${B%linux/x86_64}macos; F=$K/saved/iPad4,7; [ $# -ge 1 ] || { sed -n 2,4p "$0"; exit 1; }
[ -s "$F/14G60.plist" ] && [ -s "$F/sep-firmware.j85m.RELEASE-14G60.im4p" ] || { echo "Legacy iOS Kit has not downloaded the 10.3.3 files for iPad4,7 yet"; exit 1; }
D=$(mktemp -d); trap 'rm -rf "$D"' EXIT; umask 077
"$B/tsschecker" -d iPad4,7 -B j85map -e "$1" ${2:+-9 "$2"} -m "$F/14G60.plist" -o -b -s -E --save-path "$D" > "$D/log" || { tail -5 "$D/log"; exit 1; }
"$B/img4tool" -e -s "$D"/*.shsh* -m "$D/im4m" >/dev/null
cp "$F/sep-firmware.j85m.RELEASE-14G60.im4p" "$D/sepi"; "$B/img4tool" -n rsep -o "$D/rsep" "$D/sepi" >/dev/null
"$B/img4tool" -c boot/sep-firmware.img4 -m "$D/im4m" -p "$D/sepi" >/dev/null; "$B/img4tool" -c boot/sep-restore.img4 -m "$D/im4m" -p "$D/rsep" >/dev/null
"$B/img4tool" -a boot/sep-restore.img4 | grep -E '^(type|snon):'; ls -la boot/sep-*.img4
