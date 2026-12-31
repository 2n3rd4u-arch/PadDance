#!/usr/bin/env python3
"""Final j85m (iPad mini 3 Wi-Fi, iPad4,7, 10.2.1) kernel: verified clusters + j85m-specific fixes.
Adaptation of tools/make_n51.py for the A7 iPad mini 3 (board j85m).
Writes work/v2/j85m.stage{1,2}.raw

Measured facts this relies on (10.2.1/14D27, checked Dec 2026):
  - j85m main-kernel segments __TEXT_EXEC/__DATA/__DATA_CONST are byte-identical to n51's,
    so commpage, __common-handler and sysent VAs carry over unchanged.
  - The prelink cave cluster src 0xfffffff006e528c0 lands at 0xfffffff006e568c0 in j85m
    (shift +0x4000; n51 is +0x16000), so the IOMFB pointer target is cluster+0x100 there.
  - port_fine.py on j85m: 102 ok / 7 need work, the same 7 as n51 (commpage trio,
    AppleH8ADBE0, AppleSPU, one 1-byte cluster) - handled below exactly as make_n51 does.
Slots are found by searching the patched stage for the SE pointer value, not by VA.
"""
import importlib.util, json, struct, sys
sp = importlib.util.spec_from_file_location("p", "third_party/Skeuse/tools/port_kernel_n71.py"); p = importlib.util.module_from_spec(sp); sp.loader.exec_module(p)
T = open("work/raw/j85m.raw", "rb").read(); segs = p.segments(T)
v2f = lambda v: next(v - vm + fo for _, vm, _, fo, fs in segs if fs and vm <= v < vm + fs)
rep = json.load(open("work/v2/j85m.delta.json")); runs = p.runs(open("work/v2/j85m.delta", "rb").read()); assert len(rep) == len(runs)
PAGE16 = {"ustk_hook", "mmap_len_hook", "mmap_phase_check", "mmap_fixed_addr_4k", "mmap_fourk_hook", "mprotect_hook", "load_machfile_resid", "hdr_cs_valid_nop"}
CORE = {"kernel", "driver.AppleMobileFileIntegrity", "security.sandbox", "kec.pthread", "?"}
# commpage pmap targets: find the two stock words instead of trusting VAs (both are 0x1297ffe1 in j85m, as in n51)
hits = []
for _, vm, _, fo, fs in segs:
    for i in range(0, fs - 3, 4):
        if struct.unpack_from("<I", T, fo + i)[0] == 0x1297ffe1: hits.append(vm + i)
assert len(hits) == 2, hits
fix = [(v2f(v), 0x1297ffe1, 0x129dffe1, "commpage pmap_enter -> 0xffff1000") for v in hits]
def adrp(rd, pc, t):
    d = ((t & ~0xfff) - (pc & ~0xfff)) >> 12; return 0x90000000 | (d & 3) << 29 | (d >> 2 & 0x7ffff) << 5 | rd
# __common in j85m sits at the same VA as in n51 (same __LINKEDIT vm 0xfffffff0075b8000; SE's is 0xfffffff0075b3000)
post = [
    (v, adrp(8, v, 0xfffffff0075b3000), adrp(8, v, 0xfffffff0075b6000), "handler pointer in __common 0x75b6ca8") for v in (0xfffffff0074b3d64, 0xfffffff0074b5348)]
s = T.find(b"\0executable_path=\0") + 1; assert s > 0
for stage in (1, 2):
    b = bytearray(T); used = skipped = 0
    for r, (o, x) in zip(rep, runs):
        why = None if r["ok"] else "unverified"
        if r["name"] in PAGE16: why = "16K workaround"
        if stage == 1 and r["kext"] not in CORE: why = "later stage"
        if why: skipped += 1; (stage == 2) and print(f"  skip {r['src']:#x} {r['kext']} {r['name']}: {why}"); continue
        b[o:o+len(x)] = x; used += 1
    for f, old, new, n in fix:
        assert struct.unpack_from("<I", T, f)[0] == old, n; struct.pack_into("<I", b, f, new)
    for v, old, new, n in post:
        got = struct.unpack_from("<I", b, v2f(v))[0]
        if got == new: continue  # port_fine already aimed it at j85m __common
        assert got == old, f"{n}: {got:#x} != {old:#x}"; struct.pack_into("<I", b, v2f(v), new)
    # arm64 commpage mirror: SE only (see make_n51.py). Main kernel is identical to n51, so same ranges.
    for lo, hi in ((0xfffffff0070cba7c, 0xfffffff0070cba80), (0xfffffff0074fcab8, 0xfffffff0074fcaec)):
        b[v2f(lo):v2f(lo)+hi-lo] = T[v2f(lo):v2f(lo)+hi-lo]
    b[s] = 0
    # Data pointers the ported clusters copied with SE values: find each by its SE value in the patched bytes.
    cave = next(r for r in rep if r["n"] == 5524)  # the big prelink cave cluster (IOMFB/AKS caves live in it)
    for old, new, n in ((0xfffffff0073bbb68, 0xfffffff0073bca54, "sysent[366] -> plain ENOSYS stub"),
                        (0xfffffff006e529c0, cave["dst"] + 0x100, "IOMFB sMethods[8] slot -> vsync cave")):
        needle = struct.pack("<Q", old); at = []
        start = 0
        while True:
            i = bytes(b).find(needle, start)
            if i < 0: break
            at.append(i); start = i + 8
        # the slot is cluster-written, so it differs from stock; skip hits already stock in T
        at = [i for i in at if T[i:i+8] != needle]
        if not at:
            if stage == 1: continue  # cluster not in this stage
            sys.exit(f"{n}: SE pointer {old:#x} not found in patched j85m - slot layout changed, investigate")
        assert len(at) == 1, f"{n}: {len(at)} slots hold {old:#x}"
        struct.pack_into("<Q", b, at[0], new); print(f"  slot {n}: fileoff {at[0]:#x} {old:#x} -> {new:#x}")
    open(f"work/v2/j85m.stage{stage}.raw", "wb").write(b)
    print(f"stage{stage}: {used} clusters + {len(fix)} commpage fixes, {skipped} skipped, {sum(b[i:i+4] != T[i:i+4] for i in range(0, len(T), 4))} words changed")
    bad = 0
    for n, vm, _, fo, fs in segs:
        if "TEXT_EXEC" not in n: continue
        for i in range(0, fs, 4):
            if b[fo+i:fo+i+4] != T[fo+i:fo+i+4]:
                w = struct.unpack_from("<I", b, fo + i)[0]
                if w & 0x7c000000 == 0x14000000:
                    t = p.pcrel(w, vm + i)
                    try: f = v2f(t); okk = any("TEXT_EXEC" in q[0] and q[3] <= f < q[3] + q[4] for q in segs) and b[f:f+4] != b"\0\0\0\0"
                    except StopIteration: okk = False
                    if not okk: bad += 1; print(f"  BAD branch {vm+i:#x} -> {t:#x}")
    print(f"  branch targets: {'all valid' if not bad else str(bad)+' invalid'}")
    assert not bad
