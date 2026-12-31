#!/bin/bash
# Boot the iOS 12 SSH ramdisk on the iPad mini 3 Wi-Fi (j85map) and wait for SSH on localhost:2242 (root/alpine).
#   ./boot-ssh-j85m.sh check    storage forced read-only by the driver (nand-readonly=1)
#   ./boot-ssh-j85m.sh install  storage writable; booting alone writes nothing
set -euo pipefail
P=$(cd "$(dirname "$0")" && pwd)
if [ -z "${KIT:-}" ]; then
  for d in "$HOME/Legacy-iOS-Kit" "$(dirname "$P")/Legacy-iOS-Kit-main" "$(dirname "$P")/Legacy-iOS-Kit" "$P/third_party/Legacy-iOS-Kit" "$P/../Legacy-iOS-Kit-main"; do
    [ -x "$d/bin/macos/img4" ] || [ -x "$d/bin/linux/x86_64/img4" ] && { KIT=$d; break; }; done
fi
K=${KIT:-$HOME/Legacy-iOS-Kit}; B=$K/bin/linux/x86_64; [ "$(uname -s)" = Darwin ] && B=${B%linux/x86_64}macos; M=${1:-check}; cd "$P/boot/ssh-j85m"
[ -x "$B/irecovery" ] || { echo "irecovery not found at $B/irecovery - Legacy iOS Kit not found (set KIT=/path/to/Legacy-iOS-Kit). The iPad's DFU state cannot be checked without it."; exit 1; }
case $M in check|install) ;; *) echo "usage: $0 check|install"; exit 1;; esac
for f in iBSS iBEC.$M RestoreRamdisk DeviceTree Trustcache Kernelcache; do [ -s $f.img4 ] || { echo "missing boot/ssh-j85m/$f.img4"; exit 1; }; done
command -v lsmod >/dev/null && lsmod | grep -q '^apple_mfi_fastcharge' && { echo "run: sudo modprobe -r apple_mfi_fastcharge"; exit 1; }
"$P/usb-ssh-j85m.sh"   # ask for sudo now, not in the middle
q=$("$B/irecovery" -q 2>&1 || true); echo "$q" | grep -E '^(MODE|PRODUCT|MODEL|CPID):' || true
grep -q 'MODE: DFU' <<<"$q" || { echo "The iPad is not in DFU mode."; exit 1; }
grep -qi 'CPID: 0x8960' <<<"$q" && grep -qiE 'j85map|iPad4,7' <<<"$q" || { echo "Not an iPad mini 3 Wi-Fi (j85map/iPad4,7), refusing."; exit 1; }
"$B/gaster" pwn; "$B/gaster" reset
echo "[1/6] iBSS"; "$B/irecovery" -f iBSS.img4; sleep 3
echo "[2/6] iBEC ($M)"; "$B/irecovery" -f iBEC.$M.img4
for i in $(seq 60); do "$B/irecovery" -q 2>/dev/null | grep -q 'MODE: Recovery' && break; [ "$i" = 60 ] && { echo "iBEC did not come up; replug and retry from DFU"; exit 1; }; sleep 1; done; sleep 2
echo "[3/6] ramdisk (140 MB)"; "$B/irecovery" -f RestoreRamdisk.img4; "$B/irecovery" -c ramdisk
echo "[4/6] DeviceTree"; "$B/irecovery" -f DeviceTree.img4; "$B/irecovery" -c devicetree
echo "[5/6] Trustcache"; "$B/irecovery" -f Trustcache.img4; "$B/irecovery" -c firmware
echo "[6/6] kernel"; "$B/irecovery" -f Kernelcache.img4; "$B/irecovery" -c bootx || true
. "$P/tools/ssh-j85m.sh"; echo "waiting for SSH (replug the cable if nothing happens for a minute)"
for i in $(seq 90); do R 'echo ok' 2>/dev/null | grep -q ok && { echo "SSH is up"; exit 0; }; sleep 2; done; echo "SSH did not come up"; exit 1
