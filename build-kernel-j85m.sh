#!/bin/bash
# Rebuild boot/kernel.j85m.stage{1,2,3}.img4 from the stock j85m 10.2.1 kernel and the Skeuse patches.
# Kernel stages 1-3 are pure Python (tools/make_j85m.py, tools/make_nosep_j85m.py); packing needs Legacy iOS Kit's Linux img4.
set -euo pipefail
cd "$(cd "$(dirname "$0")" && pwd)"
if [ -z "${KIT:-}" ]; then
  for d in "$HOME/Legacy-iOS-Kit" "$(dirname "$PWD")/Legacy-iOS-Kit-main" "$(dirname "$PWD")/Legacy-iOS-Kit" "$PWD/third_party/Legacy-iOS-Kit" "$PWD/../Legacy-iOS-Kit-main"; do
    [ -x "$d/bin/macos/img4" ] || [ -x "$d/bin/linux/x86_64/img4" ] && { KIT=$d; break; }; done
fi
KIT=${KIT:-$HOME/Legacy-iOS-Kit}; K=$KIT; B=$K/bin/linux/x86_64; [ "$(uname -s)" = Darwin ] && B=${B%linux/x86_64}macos
PY=python3; [ -x venv/bin/python ] && PY=venv/bin/python  # venv python: system python3 may be a different version (macOS)
$PY tools/make_j85m.py
$PY tools/make_nosep_j85m.py
for s in 1 2; do $PY -I tools/audit_refs_j85m.py work/v2/j85m.stage$s.raw work/raw/j85m.raw work/v2/j85m.delta.json; done
for s in 1 2 3; do venv/bin/python - $s <<'PY'
import pyimg4, sys
s=sys.argv[1]; raw=open(f"work/v2/j85m.stage{s}.raw","rb").read(); kpp=open("work/v2/kpp_j85m.bin","rb").read()
stock=pyimg4.IM4P(open("work/fw/j85m_kernelcache.release.j85m","rb").read())
if raw.endswith(kpp): raw=raw[:-len(kpp)]
p=pyimg4.IM4P(fourcc="rkrn", description=stock.description, payload=raw); p.payload.compress(pyimg4.Compression.LZSS); p.payload.extra=kpp
open(f"boot/kernel.j85m.stage{s}.im4p","wb").write(p.output())
q=pyimg4.IM4P(open(f"boot/kernel.j85m.stage{s}.im4p","rb").read()); e=q.payload.extra; q.payload.decompress(); d=bytes(q.payload.data)
if d.endswith(kpp) and not raw.endswith(kpp): d=d[:-len(kpp)]
assert d==raw and bytes(e)==kpp, "round trip failed"; print(f"stage{s}: packed, round trip and KPP OK", q.fourcc, len(raw), len(kpp))
PY
"$B/img4" -i boot/kernel.j85m.stage$s.im4p -o boot/kernel.j85m.stage$s.img4 -M "$K/resources/sshrd/IM4M7" -T rkrn; done
