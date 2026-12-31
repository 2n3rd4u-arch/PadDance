# Porting Sundance to the iPad mini 3 (Wi-Fi)

Target: **iPad mini 3 (Wi-Fi), iPad4,7, model A1599, board `j85m`/`J85mAP`, CPID 0x8960** —
the A7/1 GB sibling of the iPhone 5s, not the mini 4 (iPad5,1, A8). Same trick as the 5s:
Skeuse's iOS 6.1.4 on a patched 10.2.1 kernel, tethered, erased storage, Linux x86_64 build host.

> Status: the **kernel** stages 1–3 are built and audited for j85m (below). Everything past
> the kernel — iBSS/iBEC packing, the SSH ramdisk, the rootfs and first boot — needs a Linux
> machine and the physical iPad, and is **not yet hardware-verified**. The iPhone-5s paths are
> untouched; every j85m file is a `*-j85m` twin.

## What carries over unchanged

- **SoC/board class.** A7 (0x8960), 1 GB RAM, 4K-page argument set (`radar_20804515=0
  -use_hwpagesize`): the 10.2.1 kernel gives 32-bit programs 16K pages on this device too.
- **Main kernel.** j85m's `__TEXT_EXEC`/`__DATA`/`__DATA_CONST` are *byte-identical* to n51's
  in 14D27 (checked segment by segment). Only the prelinked kexts sit at different addresses.
- **M7 motion coprocessor** (gyro/accelerometer/compass all behind `oscar` in the DT),
  **Mesa Touch ID**, **PowerVR/A7 GPU driver**, A7 clock behaviour (`a5s_clock`).
- GPT layout/install flow, 4K dyld-cache undo (`tools/cache_4k_5s.py` works on the same
  iPhone iOS 6 cache), OTA block, IPA-install fixes.

## Kernel: measured, built, audited

`tools/port_fine.py work/raw/j85m.raw j85m work/v2/j85m.delta`:

```
j85m: 102 ok, 7 need work      (n51: identical numbers, identical 7)
stats: {'changed-words': 1032, 'pcrel-ok': 263, 'pcrel-fail': 2, 'pcrel-suspect': 1, 'adrp-pair': 1}
```

The 7 unverified clusters are the same SE-only ones `make_n51.py` skips/fixes (commpage trio,
`AppleH8ADBE0`→`AppleH6ADBE0`, `AppleSPU`, one 1-byte cluster). `tools/make_j85m.py` differs
from `make_n51.py` only where the prelink layout moved:

- commpage `pmap_enter`/`pmap_find_phys` → `0xffff1000`: same two words, found by scan.
- `__common` handler adrps: same VA, same target page (`0xfffffff0075b6000`, same `__LINKEDIT` vm).
- `sysent[366]` and IOMFB `sMethods[8]` slots: found by searching the patched stage for the
  SE pointer values (IOMFB slot is at fileoff `0x13b2c20` → cave `0xfffffff006e569c0`).
  The 5524-byte cave cluster lands at `0xfffffff006e568c0` in j85m (shift +0x4000, vs +0x16000 for n51).

`tools/make_nosep_j85m.py` derives the SEP-less AppleKeyStore cave from that cluster
(C=`…06e56b00`, J=`…06e57390`, R0=`…06e57e00`, E=`…06b03fac`) and passes the same Unicorn
emulation as n51 (selectors 0/1/7/17/22/23 answer, 0x100+n reaches the real key store).

`tools/audit_refs.py` now takes `[STOCK.raw DELTA.json]` (n51 defaults preserved).
Result for j85m stage2: **255 targets checked, 0 suspicious** — same as n51.

Build: `./prepare-j85m.sh`, `./build-iboot-j85m.sh`,
`./build-kernel-j85m.sh` (works natively on **both Linux and macOS** using Legacy iOS Kit's `bin/macos` binaries and shims). Keys: `PRODUCT=iPad4,7 python3 tools/fwkeys.py 14D27 iBSS iBEC > boot/keys.txt`
(`tools/fwkeys.py` gained the `PRODUCT` env selector; default is still iPhone6,1).

## Device tree facts (DeviceTree.j85map, 14D27)

| Node | Value |
| --- | --- |
| `compatible` / `target-type` | `J85mAP` / `J85m`, model `iPad4,7` |
| touch | `multi-touch,j85` (SPI) |
| display | `disp0` = `adbe0,s5l8960x` (AppleH6ADBE0), `lcd,edp` |
| Wi-Fi | HSIC `wlan`, `module-instance: villarda` (Broadcom; firmware names come from the 10.2.1 root) |
| Bluetooth | `bluetooth,n88`, vendor `0x05ac`, product-id `0x12a0` |
| audio | codec `cs42l81`, **two** `cs35l19` speakers (stereo), `cimi`/`cims` mics |
| sensors | `oscar` (gyro/accel/compass), `als,ct819` light sensor; **no proximity sensor** (iPad) |
| Touch ID | `biosensor,mesa` (SPI3), `mesa-eeprom` |
| camera/ISP | `isp,s5l8960x`, `sensor-type 0x30`, rear AF + HDR, front camera present |
| modem/GPS | **none** (Wi-Fi model) |

## What does *not* transfer — rootfs differences

`tools/port_rootfs_j85m.py` is `port_rootfs_5s.py` with these changes:

- **No cellular at all.** No CommCenter 10, no `SkeuseCT*` tweaks, no carrier bundles, no
  baseband firmware/ticket (`device/build_cellular.sh`, `tools/get_bb.py` not run).
- **Board strings are guesses until probed.** Binary patches write `J85m` (4-byte fields that
  held `N51\0`): dyld-cache CoreLocation/CoreMotion, `VirtualAudio`, `locationd`.
  SpringBoard/MediaToolbox/audio-tunings names seed several candidates
  (`J85mAP`, `J85MAP`, `j85map`, `J85m`, `J85`, `iPad4,7`) copied from `N69`.
  The 5s lesson applies: a wrong board string = silent dead feature, not a crash.
- **Camera left out.** `device/build_camera.py`'s sensor tables
  (IMX164/IMX149/OV9760/OV9762, `sensor-type 0x11`) are the 5s's; this iPad's ISP reports
  `sensor-type 0x30`. The overlay's SE plugin is deleted rather than shipped wrong.
  Re-derive `pick_setfile`/`choose_isp_preset` from the j85m `H6ISP.mediacapture`.
- **Bluetooth left out.** The BCM43342 "Chardonnay" HCD offsets/hashes in BlueTool are the
  5s's. Re-derive from the mini 3's iOS 10 `usr/sbin/BlueTool` (DT product-id `0x12a0`).
- Wi-Fi loader: same recipe, but the `sandbox_init` patch sites are found by pattern
  (must be exactly 2), not asserted at the 5s's offsets. Firmware files are copied from the
  mini 3's iOS 10 root (`module-instance villarda`), names whatever they are there.
- Multitouch firmware: files starting `J85*` from the mini 3's iOS 10 root, with the same
  `DisablePowerForUILock` patch. Touch controller power behaviour after lock must be re-checked.
- Touch ID: same Mesa flow; SEP firmware is per-chip, via `./get-sep-j85m.sh ECID [nonce]`
  (`-d iPad4,7 -B j85map`, `sep-firmware.j85m.RELEASE-14G60.im4p` from the 10.3.3 iPad IPSW;
  needs Legacy iOS Kit's `saved/iPad4,7/` manifest). Stage-3 (SEP-less) boot does not need it.

On **display geometry**, the reassuring precedent is Skeuse's own 6s port
(`third_party/Skeuse/tools/port_rootfs_6s.py`): "N41AP.plist carries no screen size: iOS 6
takes it from the display (750x1334 on the 6s, 640x1136 on the SE)". So the iPhone iOS 6
rootfs does not hardcode 640×1136 — the j85m kernel's IOMFB reports the panel, and both are
@2x (640×1136 iPhone = 320×568pt; 2048×1536 iPad = 1024×768pt). The `iPad4,7` 10.2.1 IPSW is
only a donor for kernel/drivers/firmware; nothing in the iOS 6 UI path comes from it. What
remains genuinely unknown is *orientation*: iPhone SpringBoard is portrait-native, iPad is
landscape-native — whether it rotates cleanly (or needs the iPad SpringBoard bits) is only
answerable on hardware, hence the staged `screen` test below before any flash.

`./ios6-j85m.sh setup|install|boot|app` is the single entry point on both operating
systems (menu with no arguments in a terminal); `setup` fetches the pinned Skeuse/Kit/Theos
tools itself — Linux tarballs on Linux, your Kit's macOS tools + Apple-clang shim on macOS.

## Running it on a macOS host

Yes — with Legacy iOS Kit's **macOS** tools. Kit ships universal `bin/macos` builds of
`img4`, `iBoot64Patcher`, `gaster`, `irecovery`, `KPlooshFinder`, `kerneldiff`, `hfsplus`,
`tsschecker`, `iproxy`…, and every Sundance script now picks `bin/macos` automatically on
Darwin (`bin/linux/x86_64` unchanged on Linux). Point `KIT` at your Kit checkout, e.g.
`KIT=~/Documents/Default\ Project/Legacy-iOS-Kit-main`. Verified on macOS 15.5 / Intel:
`prepare-j85m.sh`, `build-iboot-j85m.sh` and `build-kernel-j85m.sh` run natively.

Mac-specific adjustments made for this: `usb-ssh.sh` is a no-op on Darwin (system usbmuxd,
no `--no-preflight` switch — the SSH ramdisk runs lockdownd so it is normally visible
anyway), `tools/ssh.sh` finds the device/iproxy without `/sys` or `ss`/`setsid`, `lsmod`
checks are skipped, and `./ios6 check` accepts macOS. The rootfs build's Theos Linux
clang/ldid are shimmed on Darwin to Apple clang/ld + Kit's macOS `ldid` (see `theos()` in
`ios6`, including an ld wrapper adding `-not_for_dyld_shared_cache` for ld17); `device/build.sh`
has been verified end-to-end with that shim on macOS, the full rootfs build has not yet.

If you have no Mac-capable Kit, `./mac-build-j85m.sh kernel|rootfs` runs the Linux build
inside a Colima + Docker container instead. DFU boot/flash over USB does not work through
a container either way — use the native macOS tools above, native Linux, or a Linux VM
with USB passthrough.

## Build & install sequence (on Linux x86_64, 30 GB free)

```sh
git clone https://github.com/KiwiOnGit/Skeuse third_party/Skeuse   # or ./ios6 setup's clone
mkdir -p ipsw boot
# put iPhone5,1_6.1.4_10B350.ipsw, iPhone8,4_10.2.1_14D27.ipsw, iPad4,7_10.2.1_14D27.ipsw in ipsw/
PRODUCT=iPad4,7 python3 tools/fwkeys.py 14D27 iBSS iBEC > boot/keys.txt
./prepare-j85m.sh && ./build-iboot-j85m.sh && ./build-kernel-j85m.sh
tools/sshrd_j85m.sh        # iOS 12.0 ipad4bm SSH ramdisk -> boot/ssh-j85m/ (read-only check first) 
./build-rootfs-j85m.sh     # needs Theos toolchain, as ./ios6 setup provides
```

Boot/install (DFU each time): `./boot-ssh-j85m.sh check` → `./disk-check.sh` → accept CHECK_OK →
`./boot-ssh-j85m.sh install && ./flash-ios6-j85m.sh` (twice, GPT then data) →
`./boot-ios6-j85m.sh full|screen|stage1…`. The `./ios6` installer/GUI still refuse non-5s
models by design; integrate j85m there only after a first successful boot.

## Hardware-verified fixes (iPad mini 3, Dec 2026)

- SpringBoard transplanted from **iPad iOS 6.1.3** (`tools/extract_ipad613.py`, donor iPad4
  armv7s rootfs): `SpringBoard.app`, `SpringBoardUI.framework`, `Music~ipad.app` (+ `Music.app`
  symlink), `Library/Wallpaper/iPad`, and `MobileSafari.app` (the iPhone Safari binary
  crash-loops in iPad idiom on nil tab-bar piece keys; the iPad app + `libA5sSafari` tweak is
  verified working including HTTPS via the Skeuse engine). This is the proper fix — dock shelf,
  rotation, wallpaper, FaceTime/Videos/Music discovery all work. The iPhone SpringBoard binary has no dock rendering
  in iPad idiom and its config (even exact-case `J85mAP.plist` + `default.plist` from the iPad
  simulator file, with dock apps merged into the grid) leaves rotation/linen broken in places.
  Spoofing the whole DT to N51 also stops the crash but gives an iPhone lockscreen whose
  slider doesn't work — don't. (The caps/linen copy workarounds in `port_rootfs_j85m.py`
  remain as fallbacks for the non-transplanted assets; they are overwritten by the transplant
  for the paths it covers.)
- Linen textures on the iPhone stack: copy the `~iphone`/`-568h` assets to unsuffixed `@2x`
  names (see `port_rootfs_j85m.py`); Notification Center linen and the lockscreen camera icon
  return. The transplanted iPad SB.app/SpringBoardUI carry their own `~ipad` linen.
- Lockscreen/power sliders (stock iOS 6 custom pans) never track touches, though UIKit
  controls (media volume) work perfectly. Workaround shipped in the build:
  `device/a5s_unlock.m` tweak auto-unlocks via `SBAwayController` whenever locked, so the
  device boots to the Home screen. Tradeoff: no lock protection (consistent with this
  port's disabled codesigning). Proper slider fix still open.
- Wallpaper: stock set is iPhone-only; mirrored into `Library/Wallpaper/iPad/` at build
  time (see `port_rootfs_j85m.py`).

## Hardware bring-up order (do not skip steps)

1. **SSH ramdisk only**: `boot-ssh-j85m.sh check` + `disk-check.sh` — confirm `hw.machine =
   iPad4,7`, GPT copies agree. (Also confirms the `MODEL:` string the boot scripts grep for.)
2. **Stage 1 kernel** (`boot-ios6-j85m.sh ios6`): verbose text on screen = kernel+display alive.
   Photograph the boot log; this is where panel timing / framebuffer size will show.
3. **Stage 2 + fbtest ramdisk** (`screen`): display test pattern at the panel's real geometry.
4. **Stage 3** from the ramdisk root: does `backboardd` survive the iPhone-shaped framebuffer?
   Capture `idevicesyslog`/crash logs; adjust SpringBoard caps / GPU shim geometry here.
5. Then, in order: touch (lock/unlock cycle), Wi-Fi join + DHCP, M7 sensors, audio in/out,
   antialiased text sanity, Touch ID via `get-sep-j85m.sh`, IPA installs.
6. Camera and Bluetooth are separate follow-up ports (above), not first-boot blockers.
