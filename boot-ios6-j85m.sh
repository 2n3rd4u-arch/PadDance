#!/bin/bash
# iPad mini 3 Wi-Fi (iPad4,7 / j85map) tethered boot of the patched 10.2.1 kernel. Nothing is written to the iPad.
#   ./boot-ios6.sh [ios6|screen|full|stage1|stage2|stage3|stock]
#   full = installed iOS 6 from flash (disk0s2), stage3 kernel, after flash-ios6.sh
#   screen = stage2 kernel (all driver patches) + the same ramdisk: display test (ramdisk/fbtest)
#   ios6 = stage1 kernel + iOS 6 test ramdisk (build-ramdisk.sh); the others stop at "md0 has not been configured"
# Phone must be in DFU: hold Power+Home 10 s, release Power, keep Home ~10 s more; the screen stays black.
set -euo pipefail
P=$(cd "$(dirname "$0")" && pwd); cd "$P/boot"
if [ -z "${KIT:-}" ]; then
  for d in "$HOME/Legacy-iOS-Kit" "$(dirname "$P")/Legacy-iOS-Kit-main" "$(dirname "$P")/Legacy-iOS-Kit" "$P/third_party/Legacy-iOS-Kit" "$P/../Legacy-iOS-Kit-main"; do
    [ -x "$d/bin/macos/img4" ] || [ -x "$d/bin/linux/x86_64/img4" ] && { KIT=$d; break; }; done
fi
B=${KIT:-$HOME/Legacy-iOS-Kit}/bin/linux/x86_64; [ "$(uname -s)" = Darwin ] && B=${B%linux/x86_64}macos
[ -x "$B/irecovery" ] || { echo "irecovery not found at $B/irecovery - Legacy iOS Kit not found (set KIT=/path/to/Legacy-iOS-Kit). The iPad's DFU state cannot be checked without it."; exit 1; }
M=${1:-ios6}; RD=; IB=iBEC.j85m.img4; case $M in ios6) M=stage1; RD=ramdisk.img4;; screen) M=stage2; RD=ramdisk.img4;; full) M=stage3; IB=iBEC.j85m.full.img4;; esac; KC=kernel.j85m.$M.img4
for f in iBSS.j85m.img4 $IB DeviceTree.j85m.img4 "$KC" $RD; do [ -s "$f" ] || { echo "missing boot/$f"; exit 1; }; done
command -v lsmod >/dev/null && lsmod | grep -q '^apple_mfi_fastcharge' && { echo "run: sudo modprobe -r apple_mfi_fastcharge"; exit 1; }
q=$("$B/irecovery" -q 2>&1 || true); echo "$q" | grep -E '^(MODE|PRODUCT|MODEL|CPID):' || true
grep -q 'MODE: DFU' <<<"$q" || { echo "The iPad is not in DFU mode."; exit 1; }
grep -qi 'CPID: 0x8960' <<<"$q" && grep -qiE 'j85map|iPad4,7' <<<"$q" || { echo "Not an iPad mini 3 Wi-Fi (j85map/iPad4,7), refusing."; exit 1; }
"$B/gaster" pwn; "$B/gaster" reset
echo "[1/4] iBSS"; "$B/irecovery" -f iBSS.j85m.img4; sleep 3
echo "[2/4] iBEC"; "$B/irecovery" -f $IB
for i in $(seq 60); do "$B/irecovery" -q 2>/dev/null | grep -q 'MODE: Recovery' && break; [ "$i" = 60 ] && { echo "iBEC did not come up; replug the cable and retry from DFU"; exit 1; }; sleep 1; done; sleep 2
# The SEP nonce (iPad mini 3 has the same Mesa SEP flow as the 5s) of this boot: get-sep-j85m.sh needs it for a ticket that is valid until the phone restarts (Touch ID).
sn=$("$B/irecovery" -q 2>/dev/null | sed -n 's/^SNON: *//p' | tr -d ' \r') || sn=; [ -z "$sn" ] || { (umask 077; echo "$sn" > sep-nonce.txt); echo "SEP nonce saved to boot/sep-nonce.txt"; }
[ -z "$RD" ] || { echo "[3/4] iOS 6 ramdisk"; "$B/irecovery" -f "$RD"; "$B/irecovery" -c ramdisk; }
echo "[3/4] DeviceTree"; "$B/irecovery" -f DeviceTree.j85m.img4; "$B/irecovery" -c devicetree
echo "[4/4] $KC"; "$B/irecovery" -f "$KC"; "$B/irecovery" -c bootx || true
echo ">> Sent. Photograph the text on the phone's screen. To exit: hold Power+Home until the Apple logo."
