#!/bin/bash
# tools/sshrd_j85m.sh: the installer's boot files (boot/ssh-j85m/) for the iPad mini 3 Wi-Fi (j85map),
# from Apple's iOS 12.0 (16A366) iPad IPSW. j85map identity: iBSS/iBEC ipad4bm, kernelcache.release.ipad4bm,
# DeviceTree.j85map, ramdisk 048-08497-242.dmg (Erase) - all read out of that IPSW's BuildManifest.
# Same recipe as tools/sshrd.sh. Legacy iOS Kit Linux binaries: run on Linux x86_64.
set -euo pipefail; P=$(cd "$(dirname "$0")/.." && pwd); cd "$P"
if [ -z "${KIT:-}" ]; then
  for d in "$HOME/Legacy-iOS-Kit" "$(dirname "$PWD")/Legacy-iOS-Kit-main" "$(dirname "$PWD")/Legacy-iOS-Kit" "$PWD/third_party/Legacy-iOS-Kit" "$PWD/../Legacy-iOS-Kit-main"; do
    [ -x "$d/bin/macos/img4" ] || [ -x "$d/bin/linux/x86_64/img4" ] && { KIT=$d; break; }; done
fi
KIT=${KIT:-$HOME/Legacy-iOS-Kit}; K=$KIT; B=$K/bin/linux/x86_64; [ "$(uname -s)" = Darwin ] && B=${B%linux/x86_64}macos; M=$K/resources/sshrd/IM4M7; D=$P/work/sshrd-j85m; mkdir -p "$D" boot/ssh-j85m
URL=https://updates.cdn-apple.com/2018FallFCS/fullrestores/091-63139/11A3DDE8-AC8E-11E8-BBBB-EAD81D048BD9/iPad_64bit_TouchID_12.0_16A366_Restore.ipsw
R=048-08497-242.dmg; TAR=https://raw.githubusercontent.com/LukeZGD/sshtars/eed9dcb6aa7562c185eb8b3b66c6035c0b026d47/ssh.tar.gz
venv/bin/python -I - "$URL" "$D" Firmware/dfu/iBSS.ipad4bm.RELEASE.im4p Firmware/dfu/iBEC.ipad4bm.RELEASE.im4p Firmware/all_flash/DeviceTree.j85map.im4p Firmware/$R.trustcache kernelcache.release.ipad4bm $R <<'P'
import os, shutil, sys
from remotezip import RemoteZip
url, out, *names = sys.argv[1:]; todo = [n for n in names if not os.path.exists(f"{out}/{os.path.basename(n)}")]
if todo:
    with RemoteZip(url, support_suffix_range=False) as z:
        for n in todo:
            p = f"{out}/{os.path.basename(n)}"; print("downloading", os.path.basename(n), z.getinfo(n).file_size, flush=True)
            with z.open(n) as s, open(p + ".part", "wb") as d: shutil.copyfileobj(s, d, 1 << 20)
            os.replace(p + ".part", p)
P
ok() { [ "$(sha1sum "$D/ssh.tar.gz" 2>/dev/null | cut -d" " -f1)" = "61975423c096d5f21fd9f8a48042fffd3828708b" ]; }   # direct compare: macOS sha1sum has no --status/-c stdin
ok || curl -fL --retry 3 -sS -o "$D/ssh.tar.gz" $TAR; ok || { echo "ssh.tar.gz is damaged"; exit 1; }
key() { FPY=$([ -x venv/bin/python ] && echo venv/bin/python || echo python3); PRODUCT=iPad4,7 $FPY -I tools/fwkeys.py 16A366 "$1" | cut -d' ' -f2; }
img4() { "$B/img4" "$@" >/dev/null; }
for c in iBSS iBEC; do k=$(key $c); img4 -i "$D/$c.ipad4bm.RELEASE.im4p" -o "$D/$c.dec" -k "$k"; done
"$B/iBoot64Patcher" "$D/iBSS.dec" "$D/iBSS.pat" >/dev/null; img4 -i "$D/iBSS.pat" -o "$D/iBSS.im4p" -M "$M" -T ibss -A
img4 -i "$D/kernelcache.release.ipad4bm" -o "$D/k.raw"; "$B/KPlooshFinder" "$D/k.raw" "$D/k.pat" >/dev/null; (cd "$D"; "$B/kerneldiff" k.raw k.pat k.bpatch >/dev/null)
img4 -i "$D/kernelcache.release.ipad4bm" -o "$D/Kernelcache.img4" -M "$M" -T rkrn -P "$D/k.bpatch"
img4 -i "$D/DeviceTree.j85map.im4p" -o "$D/DeviceTree.img4" -M "$M" -T rdtr
img4 -i "$D/$R.trustcache" -o "$D/Trustcache.img4" -M "$M" -T rtsc
img4 -i "$D/$R" -o "$D/rd.dmg"; gzip -dc "$D/ssh.tar.gz" > "$D/ssh.tar"
"$B/hfsplus" "$D/rd.dmg" grow 140000000 >/dev/null; for t in "$D/ssh.tar" "$K/resources/sshrd/sbplist.tar"; do "$B/hfsplus" "$D/rd.dmg" untar "$t" >/dev/null; done
img4 -i "$D/rd.dmg" -o "$D/RestoreRamdisk.img4" -M "$M" -T rdsk -A
rm -f "$D"/{rd.dmg,ssh.tar,k.raw,k.pat}
# same finishing step as prepare.sh ssh, into boot/ssh-j85m/ so the 5s files stay untouched
cp "$D/iBSS.im4p" boot/ssh-j85m/iBSS.img4; cp "$D"/{DeviceTree,Kernelcache,RestoreRamdisk,Trustcache}.img4 "$D/iBEC.dec" boot/ssh-j85m/
T=$(mktemp); trap 'rm -f "$T"' EXIT
for m in "check:rd=md0 debug=0x2014e -v wdt=-1 nand-readonly=1" "install:rd=md0 debug=0x2014e -v wdt=-1 nand-enable-reformat=1 -restore"; do
  "$B/iBoot64Patcher" boot/ssh-j85m/iBEC.dec "$T" -b "${m#*:}" >/dev/null; "$B/img4" -i "$T" -o "boot/ssh-j85m/iBEC.${m%%:*}.img4" -M "$M" -T ibec -A >/dev/null; done
echo "boot/ssh-j85m ready"
