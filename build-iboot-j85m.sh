#!/bin/bash
# Patch j85m iBSS/iBEC (decrypted in boot/) and set the kernel boot-args. Same 4K-page args as build-iboot.sh:
# iOS 10.2.1 on this 1 GB A7 device gives 32-bit programs 16K pages and iOS 6 dyld fails with mmap() error 22.
set -euo pipefail; cd "$(cd "$(dirname "$0")" && pwd)"
if [ -z "${KIT:-}" ]; then
  for d in "$HOME/Legacy-iOS-Kit" "$(dirname "$PWD")/Legacy-iOS-Kit-main" "$(dirname "$PWD")/Legacy-iOS-Kit" "$PWD/third_party/Legacy-iOS-Kit" "$PWD/../Legacy-iOS-Kit-main"; do
    [ -x "$d/bin/macos/img4" ] || [ -x "$d/bin/linux/x86_64/img4" ] && { KIT=$d; break; }; done
fi
KIT=${KIT:-$HOME/Legacy-iOS-Kit}; K=$KIT; B=$K/bin/linux/x86_64; [ "$(uname -s)" = Darwin ] && B=${B%linux/x86_64}macos; M=$K/resources/sshrd/IM4M7
ARGS=${ARGS:-"rd=md0 -v debug=0x14e wdt=-1 radar_20804515=0 -use_hwpagesize cs_enforcement_disable=1 amfi_get_out_of_my_way=1"}
"$B/iBoot64Patcher" boot/iBSS.j85m.dec boot/iBSS.j85m.patched >/dev/null; "$B/iBoot64Patcher" boot/iBEC.j85m.dec boot/iBEC.j85m.patched -b "$ARGS" >/dev/null
"$B/img4" -i boot/iBSS.j85m.patched -o boot/iBSS.j85m.img4 -M "$M" -T ibss -A >/dev/null; "$B/img4" -i boot/iBEC.j85m.patched -o boot/iBEC.j85m.img4 -M "$M" -T ibec -A >/dev/null
python3 - "$ARGS" <<'PY'
import sys
a=sys.argv[1].encode(); d=open("boot/iBEC.j85m.patched","rb").read(); o=open("boot/iBEC.j85m.dec","rb").read(); p=d.find(a+b"\0"); assert p>0, "boot-args not found in iBEC"
print("boot-args at", hex(p), "length", len(a))
PY
"$B/iBoot64Patcher" boot/iBEC.j85m.dec boot/iBEC.j85m.patched.full -b "${ARGS/rd=md0/rd=disk0s2}" >/dev/null; "$B/img4" -i boot/iBEC.j85m.patched.full -o boot/iBEC.j85m.full.img4 -M "$M" -T ibec -A >/dev/null
