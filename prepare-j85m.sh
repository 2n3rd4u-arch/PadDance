#!/bin/bash
# j85m twin of prepare.sh: fetch/unpack the iPad mini 3 (Wi-Fi) 10.2.1 kernel and boot files.
#   ./prepare-j85m.sh          j85m + SE 10.2.1 kernels, j85m boot files, Skeuse release files, ported kernel patch
# Needs boot/keys.txt for iPad4,7 (j85m) 14D27 iBSS/iBEC:
#   PRODUCT=iPad4,7 python3 tools/fwkeys.py 14D27 iBSS iBEC > boot/keys.txt
# All img4/iBoot64Patcher binaries are Legacy iOS Kit's Linux x86_64 builds: run this on Linux.
set -euo pipefail; cd "$(cd "$(dirname "$0")" && pwd)"
if [ -z "${KIT:-}" ]; then
  for d in "$HOME/Legacy-iOS-Kit" "$(dirname "$PWD")/Legacy-iOS-Kit-main" "$(dirname "$PWD")/Legacy-iOS-Kit" "$PWD/third_party/Legacy-iOS-Kit" "$PWD/../Legacy-iOS-Kit-main"; do
    [ -x "$d/bin/macos/img4" ] || [ -x "$d/bin/linux/x86_64/img4" ] && { KIT=$d; break; }; done
fi
KIT=${KIT:-$HOME/Legacy-iOS-Kit}; K=$KIT; B=$K/bin/linux/x86_64; [ "$(uname -s)" = Darwin ] && B=${B%linux/x86_64}macos; M=$K/resources/sshrd/IM4M7
mkdir -p boot/ssh work/{fw,raw,release,v2,out,rootfs} release ipsw
[ -s boot/keys.txt ] || { echo "missing boot/keys.txt (PRODUCT=iPad4,7 ...), see the top of this script"; exit 1; }
PY=venv/bin/python; REL=https://github.com/KiwiOnGit/Skeuse/releases/download/v1.2.9
[ -e work/fw/done ] || { $PY tools/fetch_j85m.py work/fw && touch work/fw/done; }
[ -s release/skeuse-overlay.tar ] || { curl -fL --retry 3 -o release/overlay.part $REL/skeuse-overlay.tar && mv release/overlay.part release/skeuse-overlay.tar; }
[ -s work/release/skeuse-kernel.delta ] || { curl -fL --retry 3 -o work/release/kernel.part $REL/skeuse-kernel.delta && mv work/release/kernel.part work/release/skeuse-kernel.delta; }
$PY - <<'P'
import pyimg4
for n in ("n69", "j85m"):
    p = pyimg4.IM4P(open(f"work/fw/{n}_kernelcache.release.{n}", "rb").read()); k = bytes(p.payload.extra or b""); p.payload.decompress(); d = bytes(p.payload.data)
    if n == "j85m": open("work/v2/kpp_j85m.bin", "wb").write(k)
    if n == "n69": open("work/v2/kpp_n69.bin", "wb").write(k)
    assert d[:4] == b"\xcf\xfa\xed\xfe", f"{n}: decompressed kernel does not start with Mach-O magic ({d[:4]!r}); the venv's pyimg4/Python is too old (3.8 + pyimg4 0.8.6 corrupts LZSS) - recreate it via ./ios6-j85m.sh setup with Python >=3.10"
    open(f"work/raw/{n}.raw", "wb").write(d if not k or d.endswith(k) else d + k); print(n, len(d), "KPP", len(k))
P
while read -r n key; do "$B/img4" -i work/fw/j85m_$n.j85m.RELEASE.im4p -o boot/$n.j85m.dec -k "${key// /}" >/dev/null; done < <(tr -d '\r' < boot/keys.txt | grep -E '^iB(SS|EC) ')
"$B/img4" -i work/fw/j85m_DeviceTree.j85map.im4p -o boot/DeviceTree.j85m.img4 -M "$M" -T rdtr >/dev/null
$PY tools/port_fine.py work/raw/j85m.raw j85m work/v2/j85m.delta >/dev/null   # expect: 102 ok, 7 need work (same 7 as n51)
echo "ready: now ./build-iboot-j85m.sh, ./build-kernel-j85m.sh, ./build-rootfs-j85m.sh"
