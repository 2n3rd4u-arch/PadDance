#!/usr/bin/env python3
"""iPad mini 3 Wi-Fi (J85mAP / iPad4,7, A7) hardware step for a staged Skeuse iOS 6.1.4 tree.
j85m twin of tools/port_rootfs_5s.py. --ios10 is the mini 3's own iOS 10.2.1 system.
Wi-Fi model: NO cellular/commcenter/carrier/baseband step at all. Camera and Bluetooth are
left out (their 5s tables/offsets do not transfer); see docs/PORT_J85M.md. Board strings use
J85m (the DT target-type / compatible is J85mAP). SpringBoard side verified on hardware:
exact-case J85mAP.plist + default.plist (iPad-simulator config, dock apps merged into the grid) are what it loads."""
import sys, argparse, json, os, plistlib, shutil, stat
ap = argparse.ArgumentParser(); [ap.add_argument(x, required=True) for x in ("--stage", "--ios10", "--owners")]; a = ap.parse_args()
own = json.load(open(a.owners)); S = lambda r: os.path.join(a.stage, r); T = lambda r: os.path.join(a.ios10, r); warn = []
assert os.path.isdir(S("System/Library/CoreServices/SpringBoard.app")) and os.path.isdir(S("System/Library/LaunchDaemons")), "stage does not look like a staged iOS 6 tree - refusing to write/delete in it"
SB, MT, TUN = "System/Library/CoreServices/SpringBoard.app", "System/Library/Frameworks/MediaToolbox.framework", "Library/Audio/Tunings"
LD, OFF = "System/Library/LaunchDaemons", "System/Library/LaunchDaemons.a5s-off"
def put(rel, data, mode=0o644):
    os.makedirs(os.path.dirname(S(rel)), exist_ok=True)
    if os.path.lexists(S(rel)): os.remove(S(rel))
    open(S(rel), "wb").write(data); os.chmod(S(rel), mode); own[rel] = [0, 0, mode, stat.S_IFREG]
def link(rel, to):
    if os.path.lexists(S(rel)): os.remove(S(rel))
    os.symlink(to, S(rel)); own[rel] = [0, 0, 0o755, stat.S_IFLNK]
for n in ("J85m", "J85", "iPad4,7"):
    for d in (MT, TUN): link(f"{d}/{n}", "N69")
print("MediaToolbox, audio tunings: J85m/J85/iPad4,7 <- N69 (candidate board names; verify on hardware)")
from camera_720p import fix
p = f"{MT}/N69/AVCaptureSession.plist"; put(p, fix(open(S(p), "rb").read())); print("camera capture-session limits: 720p cap copied from the 5s step (inert until a camera plugin exists)")
fw = "usr/share/firmware/multitouch"; got = []
for n in sorted(os.listdir(T(fw))) if os.path.isdir(T(fw)) else []:
    if n.upper().startswith("J85"):
        d = open(T(f"{fw}/{n}"), "rb").read()
        try:
            p = plistlib.loads(d)
            ctl = [v for v in p.values() if isinstance(v, dict)]
            for v in ctl: v["DisablePowerForUILock"] = True
            ctl or warn.append(f"{n}: no touch controller entries"); d = plistlib.dumps(p)
        except Exception: warn.append(f"{n}: not a plist, copied as is")
        put(f"{fw}/{n}", d); got.append(n)
print("multitouch:", got); got or warn.append("no J85 multitouch file in the mini 3 system")
w = "usr/share/firmware/wifi"; n = 0
for r, ds, fs in os.walk(T(w)):
    for f in fs:
        rel = os.path.relpath(os.path.join(r, f), a.ios10); p = os.path.join(r, f)
        if os.path.islink(p): os.makedirs(os.path.dirname(S(rel)), exist_ok=True); link(rel, os.readlink(p))
        elif not os.path.lexists(S(rel)): put(rel, open(p, "rb").read()); n += 1
print("wifi firmware files added:", n, sorted(os.listdir(T(w))) if os.path.isdir(T(w)) else "NONE")
DSC = "System/Library/Caches/com.apple.dyld/dyld_shared_cache_armv7s"
with open(S(DSC), "r+b") as f:
    for off, what in ((0x165CC5E, "CoreLocation"), (0x17770E1, "CoreMotion")):
        f.seek(off); cur = f.read(4)
        if cur == b"N69\0": f.seek(off); f.write(b"J85m"); print("board id patched:", what)
        else: warn.append(f"{what}: unexpected bytes {cur!r}, skipped")
    # iOS 6 takes this one plug-in from the cache; under another name there it uses our file instead (the A7's encoder, device/build_video.py)
    name = b"/System/Library/VideoEncoders/H264H4.videoencoder\0"; f.seek(0x814b450); cur = f.read(len(name))
    if cur == name: f.seek(0x814b450 + 35); f.write(b"x"); print("video encoder: the cached one is out of the way")
    else: warn.append(f"video encoder: unexpected name {cur!r}, skipped")
# Without its own id in the audio plug-in's list of models there is no microphone.
p = "Library/Audio/Plug-Ins/HAL/VirtualAudio.plugin/VirtualAudio"; d = bytearray(open(S(p), "rb").read())
if d[0x20d3d9:0x20d3dd] == b"N69\0":
    import subprocess
    d[0x20d3d9:0x20d3dd] = b"J85m"; put(p, d, 0o755); subprocess.run([os.environ.get("THEOS", os.path.expanduser("~/theos")) + "/toolchain/linux/iphone/bin/ldid", "-S", "-Cadhoc", "-IVirtualAudio", S(p)], check=True); print("board id patched: VirtualAudio")
elif d[0x20d3d9:0x20d3dd] != b"J85m": warn.append("VirtualAudio: unexpected bytes, no microphone")
# Wi-Fi: the 5s chip uses the Legacy driver, whose protocol only Apple's own iOS 10 loader speaks. 64-bit programs need dyld64.
import struct, subprocess, hashlib
b = bytearray(open(T("usr/libexec/wifiFirmwareLoaderLegacy"), "rb").read()); q = 32
for _ in range(struct.unpack_from("<I", b, 16)[0]):
    c, n = struct.unpack_from("<II", b, q)
    if c == 0xe: b[q+12:q+28] = b"/usr/lib/dyld64\0"
    q += n
# The loader locks itself into iOS 10's sandbox, which here can refuse to open the firmware (Wi-Fi was then missing after some boots): both sandbox_init calls -> "mov w0, #0".
sb = [i for i in range(0x4000, 0x6500, 4) if (w := struct.unpack_from("<I", b, i)[0]) >> 26 == 0x25 and i + (((w & 0x3ffffff) ^ 0x2000000) - 0x2000000) * 4 == 0x6950]
assert len(sb) == 2, f"wifiFirmwareLoaderLegacy sandbox_init calls: {sb} (expected exactly 2; j85m offsets differ from 5s)"
for i in sb: struct.pack_into("<I", b, i, 0x52800000)
LDID = os.path.join(os.environ.get("THEOS", os.path.expanduser("~/theos")), "toolchain/linux/iphone/bin/ldid"); WL = "usr/libexec/wifiFirmwareLoaderLegacy"
put(WL, b, 0o755); ent = subprocess.run([LDID, "-e", T(WL)], capture_output=True, check=True).stdout
open("work/device/wifi.ent", "wb").write(ent); subprocess.run([LDID, "-Swork/device/wifi.ent", S(WL)], check=True)
p = f"{LD}/com.apple.wifiFirmwareLoader.plist"; d = plistlib.load(open(S(p), "rb")); d.update(ProgramArguments=["/" + WL], ThrottleInterval=10); put(p, plistlib.dumps(d))
# On a fresh data partition configd can leave en0 associated without starting DHCP; retry it at boot.
put("usr/libexec/a5s_wifi_dhcp.sh", open("device/a5s_wifi_dhcp.sh", "rb").read(), 0o755)
put("usr/libexec/a5s_wifi_link", open("work/device/a5s_wifi_link", "rb").read(), 0o755)
put(f"{LD}/com.a5s.wifi-dhcp.plist", open("device/com.a5s.wifi-dhcp.plist", "rb").read())
# motion sensors sit behind the M7 coprocessor, which stays silent until it gets its firmware (iOS 10: oscard)
M7 = "usr/standalone/firmware/oscar/CoreMotionOscarFirmware.image"
put(M7, open(T(M7), "rb").read())
put("usr/libexec/a5s_oscar", open("work/device/a5s_oscar", "rb").read(), 0o755)
put(f"{LD}/com.a5s.oscar.plist", open("device/com.a5s.oscar.plist", "rb").read())
# iOS 6's compass plug-in is for another magnetometer (akm8973s). backboardd loads it, lets it ask every service for IONameMatch, finds no match and unloads it, but the
# services' property caches keep pointing at its string: a later question for a property then crashed backboardd. Without the plug-in it does not happen.
d = "System/Library/HIDPlugins/CompassPlugIn.plugin"; shutil.rmtree(S(d)); [own.pop(k) for k in list(own) if k == d or k.startswith(d + "/")]
warn.append("Bluetooth: not installed on j85m yet (5s BCM43342 HCD offsets in BlueTool do not transfer; re-derive from the mini 3 BlueTool - DT product-id 0x12a0, vendor 0x05ac)")
put("usr/lib/libA5sTouch.dylib", open("work/device/libA5sTouch.dylib", "rb").read(), 0o755); print("Wi-Fi loader, touch power fix (Bluetooth: see warning)")
# GPU: Apple's native A7 OpenGL driver and the 64-bit shader service (device/build_gpu.py). device/gpu-screen.sh off = software drawing.
for t in ("gpu", "video"):   # video: the A7's own H.264/MPEG-4 decoder (device/build_video.py)
    for r, _, fs in os.walk(f"work/device/{t}"):
        for n in fs: f = os.path.join(r, n); put(os.path.relpath(f, f"work/device/{t}"), open(f, "rb").read(), 0o644 if n.endswith((".plist", ".bin")) else 0o755)
# Camera: left out on purpose. The SE plugin in the overlay and the 5s tables in device/build_camera.py
# (IMX164/IMX149/OV9760/OV9762, sensor-type 0x11) are not this iPad's sensors (DT isp sensor-type 0x30);
# remove the plugin rather than ship one that loads A9 ISP firmware. Re-derive from the j85m H6ISP.mediacapture.
d = "System/Library/MediaCapture/H6ISP"; shutil.rmtree(S(d), ignore_errors=True); [own.pop(k) for k in list(own) if k.startswith(d + "/")]
warn.append("camera: not installed on j85m yet (sensor tables must be re-derived from the mini 3's H6ISP.mediacapture)")
put(f"{LD}/com.a5s.glcd.plist", open("device/com.a5s.glcd.plist", "rb").read())
put(f"{LD}/com.a5s.clock.plist", open("device/com.a5s.clock.plist", "rb").read()); put("usr/libexec/a5s_clock", open("work/device/a5s_clock", "rb").read(), 0o755); print("processor clock: goes by the load")
# Load the touch fix at launch in both rendering modes. With the GPU screen on, libSkeuSECompat's copy
# is loaded with the renderer, which can be too late for the driver's DisablePowerForUILock query.
p = f"{LD}/com.apple.backboardd.plist"; d = plistlib.load(open(S(p), "rb")); d["EnvironmentVariables"].update(CA_NO_ACCEL="0", CA_ENABLE_OGL="1", DYLD_INSERT_LIBRARIES="/usr/lib/libA5sTouch.dylib")
# GPU on/off from Settings > Skeuse (com.skeuse.enhancements "gpu", default on): launch backboardd
# through a5s_backboardd, which sets CA_NO_ACCEL/CA_ENABLE_OGL from that pref before exec'ing it.
d["ProgramArguments"] = ["/usr/libexec/a5s_backboardd"]; put("usr/libexec/a5s_backboardd", open("work/device/a5s_backboardd", "rb").read(), 0o755)
put(p, plistlib.dumps(d)); print("backboardd: draws with the GPU (Settings > Skeuse can turn it off), with the touch fix loaded at launch")
# NOTE rotation: with GPU compositing the screen splits while rotating (backboardd logs
# "CoreAnimation: rendering error 502" = GL_INVALID_OPERATION; glGenerateMipmap fails 0x502
# on NPOT 1536x2048 textures in the A7 driver via iOS 6 GLEngine, verified on hardware
# 2027-01-02). Software compositing (Settings > Skeuse > GPU Rendering off) rotates
# correctly but is slow; see the a5s_backboardd wrapper above.
# Safari: the page engine and its TLS helper with our fixes (device/build_web.py), a small tweak (device/build_safari.py), and iOS 10's colour profiles: without the grey ones Google's pages end the engine.
n = 0
for r, _, fs in os.walk(T("System/Library/ColorSync")):
    for f in fs:
        rel = os.path.relpath(os.path.join(r, f), a.ios10)
        if not os.path.lexists(S(rel)): put(rel, open(os.path.join(r, f), "rb").read()); n += 1
for f in ("skeuse_webd2", "skeuse_tlsd"): put(f"usr/libexec/{f}", open(f"work/device/web/{f}", "rb").read(), 0o755)
for f in ("libA5sSafari.dylib", "libA5sSafari.plist"): put(f"Library/MobileSubstrate/DynamicLibraries/{f}", open(f"work/device/web/{f}", "rb").read(), 0o755 if f.endswith("dylib") else 0o644)
print("Safari: page engine, tweak,", n, "colour files")
# Installing IPAs over USB: installd accepts your own apps, lockbot can start more than one USB service (device/a5s_install.c, a5s_lockbot.c).
for job, lib in (("com.apple.mobile.installd", "libA5sInstall"), ("com.apple.mobile.lockbot", "libA5sLockbot")):
    put(f"usr/lib/{lib}.dylib", open(f"work/device/{lib}.dylib", "rb").read(), 0o755); p = f"{LD}/{job}.plist"; d = plistlib.load(open(S(p), "rb"))
    d.setdefault("EnvironmentVariables", {})["DYLD_INSERT_LIBRARIES"] = f"/usr/lib/libSkeuSECompat.dylib:/usr/lib/{lib}.dylib"; put(p, plistlib.dumps(d))
print("IPA install over USB")
# Cellular: none - iPad4,7 is Wi-Fi only (no modem, no GPS client in locationd, nothing for LocGuard to hide; kept anyway, it is inert)
# Location and compass: locationd must know the board, or it gives neither. (On the 5s it then also starts a GPS client over the modem; this Wi-Fi iPad has no modem, the NOP below is harmless.)
# leave out that one call (qmi::Client::start) and hide the modem's services from it (libA5sLocGuard).
LO = "usr/libexec/locationd"; ent = subprocess.run([LDID, "-e", S(LO)], capture_output=True, check=True).stdout; b = bytearray(open(S(LO), "rb").read())
assert b[0x38a07d:0x38a081] == b"N69\0" and b[0x2ee31e:0x2ee322] == bytes.fromhex("43f0d8ed"), "not the 6.1.4 locationd"
b[0x38a07d:0x38a081] = b"J85m"; b[0x2ee31e:0x2ee322] = bytes.fromhex("00bf00bf"); put(LO, b, 0o755)
open("work/device/location.ent", "wb").write(ent); subprocess.run([LDID, "-Swork/device/location.ent", S(LO)], check=True)
put("usr/lib/libA5sLocGuard.dylib", open("work/device/libA5sLocGuard.dylib", "rb").read(), 0o755)
p = f"{LD}/com.apple.locationd.plist"; d = plistlib.load(open(S(p), "rb")); d.setdefault("EnvironmentVariables", {})["DYLD_INSERT_LIBRARIES"] = "/usr/lib/libA5sLocGuard.dylib"; put(p, plistlib.dumps(d))
MS = "Library/MobileSubstrate/DynamicLibraries"
# Touch ID (device/build_touchid.sh). The SEP firmware is signed for one iPad, get-sep-j85m.sh; without it nothing starts. seputil: Apple's, from iOS 10.
TI = "work/device/touchid"; KX = "System/Library/Extensions/AppleBiometricSensor.kext/PlugIns/AppleMesaLib.plugin"
for n in ("skeuse_biometrickitd10", "skeuse_touchidd"): put(f"usr/libexec/{n}", open(f"{TI}/{n}", "rb").read(), 0o755)
put("usr/local/bin/a5s_keybag", open(f"{TI}/a5s_keybag", "rb").read(), 0o755); put("usr/bin/tidctl", open(f"{TI}/tidctl", "rb").read(), 0o755); put("usr/libexec/a5s_sepstart.sh", open("device/a5s_sepstart.sh", "rb").read(), 0o755); put(f"{LD}/com.a5s.sepstart.plist", open("device/com.a5s.sepstart.plist", "rb").read())
if os.path.exists(f"{TI}/touchid_ridges.txt"): put("usr/share/skeuse/touchid_ridges.txt", open(f"{TI}/touchid_ridges.txt", "rb").read())
b = bytearray(open(T("usr/libexec/seputil"), "rb").read()); i = b.index(b"/usr/lib/dyld\0"); b[i:i+16] = b"/usr/lib/dyld64\0"; put("usr/local/bin/seputil", b, 0o755)
open("work/device/seputil.ent", "w").write('<?xml version="1.0"?><plist version="1.0"><dict><key>platform-application</key><true/></dict></plist>'); subprocess.run([LDID, "-Swork/device/seputil.ent", S("usr/local/bin/seputil")], check=True)
if os.path.exists("boot/sep-firmware.img4"): put("usr/local/standalone/firmware/a5s-sep.img4", open("boot/sep-firmware.img4", "rb").read(), 0o600)
for n in ("com.skeuse.biometrickitd10.plist", "com.skeuse.touchidd.plist"): put(f"usr/libexec/a5s-touchid/{n}", open(f"{TI}/{n}", "rb").read())
for n in os.listdir(TI):
    if n.startswith("SkeuseTouchID"): put(f"{MS}/{n}", open(f"{TI}/{n}", "rb").read(), 0o755)
for r, _, fs in os.walk(f"{TI}/AppleMesaLib.plugin"):
    for n in fs: f = os.path.join(r, n); put(f"{KX}/{os.path.relpath(f, TI + '/AppleMesaLib.plugin')}", open(f, "rb").read(), 0o755)
os.makedirs(S(OFF), exist_ok=True); own[OFF] = [0, 0, 0o755, stat.S_IFDIR]
# securityd10 opens the same /private/var/Keychains as iOS 6's securityd, which then calls the file corrupt and starts an empty one: all passwords gone.
for x in ("com.skeuse.seploader", "com.skeuse.aoploader", "com.skeuse.mtlcd", "com.skeuse.securityd10"):
    if os.path.exists(S(f"{LD}/{x}.plist")): os.rename(S(f"{LD}/{x}.plist"), S(f"{OFF}/{x}.plist")); own[f"{OFF}/{x}.plist"] = own.pop(f"{LD}/{x}.plist"); print("disabled:", x)
# Keep the image on iOS 6.1.4: disable OTA update services and sink Apple's update endpoints.
for x in ("com.apple.softwareupdateservicesd", "com.apple.mobile.softwareupdated", "com.apple.OTATaskingAgent"):
    if os.path.exists(S(f"{LD}/{x}.plist")): os.rename(S(f"{LD}/{x}.plist"), S(f"{OFF}/{x}.plist")); own[f"{OFF}/{x}.plist"] = own.pop(f"{LD}/{x}.plist"); print("disabled:", x)
H = "private/etc/hosts"; hosts = open(S(H), "rb").read()
if b"# a5s-ota-block" not in hosts:
    hosts += b"\n# a5s-ota-block\n" + b"".join(f"0.0.0.0 {n}\n".encode() for n in ("mesu.apple.com", "updates.cdn-apple.com", "appldnld.apple.com", "oscdn.apple.com"))
    put(H, hosts, 0o644)
# Linen textures: iOS 6 iPhone assets are ~iphone/-568h suffixed, iPad idiom lookup misses them (plain backgrounds instead of linen).
# Copy each to the unsuffixed @2x name (verified on hardware: Notification Center linen and lockscreen camera icon return).
for src, dst in (("System/Library/CoreServices/SpringBoard.app/BulletinListLinen-568h@2x.png", "System/Library/CoreServices/SpringBoard.app/BulletinListLinen@2x.png"),
                 ("System/Library/CoreServices/SpringBoard.app/BuddyLinen-568h@2x~iphone.png", "System/Library/CoreServices/SpringBoard.app/BuddyLinen@2x.png"),
                 ("System/Library/SpringBoardPlugins/Assistant.uibundle/AssistantLinen_2only_-568h@2x~iphone.png", "System/Library/SpringBoardPlugins/Assistant.uibundle/AssistantLinen_2only_@2x.png"),
                 ("System/Library/SpringBoardPlugins/Assistant.uibundle/Status-Linen@2x~iphone.png", "System/Library/SpringBoardPlugins/Assistant.uibundle/Status-Linen@2x.png"),
                 ("System/Library/SpringBoardPlugins/FindMyiPhoneLockScreen.lockbundle/Linen@2x~iphone.jpg", "System/Library/SpringBoardPlugins/FindMyiPhoneLockScreen.lockbundle/Linen@2x.jpg"),
                 ("Applications/Setup.app/Linen-568h@2x~iphone.png", "Applications/Setup.app/Linen@2x.png")):
    if os.path.exists(S(src)): put(dst, open(S(src), "rb").read()); print("linen (ipad name):", dst)
    else: warn.append(f"linen source missing: {src}")
# Wallpapers: transplanted directly from the iPad 6.1.3 donor (Library/Wallpaper/iPad) for native iPad wallpapers.
print("iPad wallpapers: using native iPad wallpaper set from donor")
# iPad SpringBoard transplant (verified on hardware): the iPhone SpringBoard binary has no dock rendering
# and its lockscreen/power sliders never track touches on this digitizer; the iPad 6.1.3 SB.app (armv7s)
# brings the dock, iPad lockscreen/layout, FaceTime/Videos/Music app discovery and iPad wallpapers.
# Donor tree is extracted by tools/extract_ipad613.py into work/ipad613/rootfs.
DONOR = "work/ipad613/rootfs"
def transplant(rel):
    src = os.path.join(DONOR, rel)
    if not os.path.isdir(src): warn.append(f"iPad donor missing: {src} (run tools/extract_ipad613.py)"); return
    dst = rel; shutil.rmtree(S(dst), ignore_errors=True)
    for r, ds, fs in os.walk(src):
        for n in fs:
            f = os.path.join(r, n); q = os.path.join(dst, os.path.relpath(f, src))
            if os.path.islink(f): link(q, os.readlink(f))
            else: put(q, open(f, "rb").read(), os.stat(f).st_mode & 0o7777)
    print("transplanted from iPad donor:", rel)
transplant("System/Library/CoreServices/SpringBoard.app")
# Verified on hardware: SpringBoard looks up the exact-case DT compatible (J85mAP) and falls back to default;
# case variants collide on case-insensitive APFS and must not be seeded. Content is the iPad default config
# (iPad iconState/layout with full hardware capabilities including gyroscope, hall-effect sensor, and multitasking gestures)
# with device-name corrected and the dock apps merged into the home grid (iPad idiom has no dock and ignores buttonBar, so
# Mail/Safari/Music would otherwise never appear on the Home screen).
capsd = plistlib.load(open(S(f"{SB}/default~ipad.plist"), "rb")) if os.path.exists(S(f"{SB}/default~ipad.plist")) else plistlib.load(open(S(f"{SB}/iPadSimulator.plist"), "rb"))
capsd["capabilities"]["device-name"] = "iPad"
_ic = capsd["iconState"]; _grid = _ic["iconLists"][0]
for _app in reversed(_ic.get("buttonBar") or []):
    if _app not in _grid: _grid.insert(0, _app)
_ic["buttonBar"] = []
caps = plistlib.dumps(capsd)
for n in ("J85mAP", "default", "default~ipad"): put(f"{SB}/{n}.plist", caps)
print("SpringBoard capabilities seeded: J85mAP, default, default~ipad")
transplant("System/Library/PrivateFrameworks/SpringBoardUI.framework")
transplant("Applications/MobileSafari.app")   # iPad Safari: the iPhone binary crash-loops in iPad idiom (nil TabBar piece keys); donor app + libA5sSafari tweak verified working (HTTPS via Skeuse engine)
# iPad Settings (locales + About): the iPhone Preferences.app ships only *~iphone.strings (General~iphone,
# Localizable~iphone, ...), which are invisible in iPad idiom - on the mini 3 the General pane's Language /
# International lists and the About rows come up blank or as raw keys. The donor bundle has the *~ipad set
# (and Default-prefs-*~ipad layouts). Same for the pane bundles below that exist in both trees; CarrierSettings
# is left alone (cellular pane, this is a Wi-Fi model). NOTE: About's marketing model name still depends on
# MobileGestalt, whose iOS 6 cache tables only go up to iPad4,3 - iPad4,7 is not in them (not patched blind).
# Capture the overlay's Skeuse pane bits from the iPhone Preferences.app BEFORE transplanting over it.
_sk_path = "Applications/Preferences.app/Skeuse.plist"
_sk_bytes = open(S(_sk_path), "rb").read() if os.path.exists(S(_sk_path)) else None
_sk_items = [i for i in plistlib.load(open(S("Applications/Preferences.app/Settings.plist"), "rb"))["items"] if str(i.get("detail", "")) == "SkeuSEPrefsController" or str(i.get("label", "")) == "Skeuse"]
_sk_env = plistlib.load(open(S("Applications/Preferences.app/Info.plist"), "rb")).get("LSEnvironment", {})
_warned_sk = None if _sk_bytes is not None and _sk_items else "Skeuse pane not found in overlay Preferences (Skeuse.plist/link missing); Settings menu will be absent"
transplant("Applications/Preferences.app")
# Re-apply the Skeuse Settings pane: Skeuse.plist + trailing group/link in Settings.plist + LSEnvironment injection.
if _sk_bytes is not None and _sk_items:
    put(_sk_path, _sk_bytes)
    _sp = "Applications/Preferences.app/Settings.plist"; _sd = plistlib.load(open(S(_sp), "rb"))
    _sd["items"] += [{"cell": "PSGroupCell"}] + _sk_items; put(_sp, plistlib.dumps(_sd))
    _ip = "Applications/Preferences.app/Info.plist"; _id_ = plistlib.load(open(S(_ip), "rb"))
    _id_.setdefault("LSEnvironment", {}).update(_sk_env); put(_ip, plistlib.dumps(_id_))
    print("Skeuse Settings pane restored: Skeuse.plist + Settings.plist link + LSEnvironment (libSkeuSECompat)")
else: warn.append(_warned_sk)
# Top-level Settings > GPU settings pane (outside Skeuse): controller dylib (MobileSubstrate tweak,
# loaded by the compat tweaks loader -- LSEnvironment is cached by LaunchServices at install time,
# so it cannot deliver live updates), its plist, and a Settings.plist entry after Skeuse's.
put("Applications/Preferences.app/A5sDisplay.plist", plistlib.dumps({"title": "GPU settings", "items": [
    {"cell": "PSGroupCell", "label": "GPU settings", "footerText": "GPU Rendering off uses software compositing: screen rotation works but the UI is slow. On is fast but the screen splits while rotating. Takes effect after reboot."},
    {"cell": "PSSwitchCell", "default": True, "defaults": "com.skeuse.enhancements", "key": "gpu", "label": "GPU Rendering"}]}))
put("Library/MobileSubstrate/DynamicLibraries/libA5sDisplayPrefs.dylib", open("work/device/libA5sDisplayPrefs.dylib", "rb").read(), 0o755)
put("Library/MobileSubstrate/DynamicLibraries/libA5sDisplayPrefs.plist", plistlib.dumps({"Filter": {"Bundles": ["com.apple.Preferences"]}}))
_gp = "Applications/Preferences.app/Settings.plist"; _gd = plistlib.load(open(S(_gp), "rb"))
_gd["items"] += [{"cell": "PSLinkCell", "detail": "A5sDisplayPrefsController", "iconCache": "Settings", "label": "GPU settings"}]; put(_gp, plistlib.dumps(_gd))
print("GPU settings pane: top-level Settings entry + libA5sDisplayPrefs (MobileSubstrate)")

transplant("System/Library/PrivateFrameworks/TelephonyUI.framework")   # iPad TelephonyUI: slide-to-unlock and slide-to-power-off slider assets (~ipad variants needed for iPad idiom)
# Preferences.framework is resources-only in the donor (no binary): add its *~ipad files the stage lacks
# (split-view divider-dark/light + ipad_divider_shadow + languageCache artwork for the iPad Settings panes).
_PF = "System/Library/PrivateFrameworks/Preferences.framework"
for _r, _ds, _fs in os.walk(os.path.join(DONOR, _PF)):
    for _n in _fs:
        if "~ipad" not in _n: continue
        _rel = os.path.join(_PF, os.path.relpath(os.path.join(_r, _n), os.path.join(DONOR, _PF)))
        if not os.path.lexists(S(_rel)): put(_rel, open(os.path.join(_r, _n), "rb").read(), os.stat(os.path.join(_r, _n)).st_mode & 0o7777)
print("Settings titlebars/divider: donor Preferences.framework ~ipad assets added")
# UIKit/GameKit *~ipad.artwork packs (compiled artwork bundles): without Shared@2x~ipad.artwork the iPad-idiom
# UINavigationBar/toolbars in Settings (and every app) render blank/black. Add every donor .artwork file the stage lacks.
for _r, _ds, _fs in os.walk(DONOR):
    for _n in _ds + _fs:
        if not _n.endswith(".artwork"): continue
        _rel = os.path.relpath(os.path.join(_r, _n), DONOR)
        if os.path.lexists(S(_rel)): continue
        _src = os.path.join(_r, _n)
        if os.path.isdir(_src):
            for _rr, _dd, _ff in os.walk(_src):
                for _nn in _ff:
                    _q = os.path.join(_rel, os.path.relpath(os.path.join(_rr, _nn), _src)); put(_q, open(os.path.join(_rr, _nn), "rb").read(), os.stat(os.path.join(_rr, _nn)).st_mode & 0o7777)
        else: put(_rel, open(_src, "rb").read(), os.stat(_src).st_mode & 0o7777)
        print("UIKit artwork: donor ~ipad pack added:", _rel)
for _b in ("KeyboardSettings.bundle", "AccessibilitySettings.bundle", "AirPortSettings.bundle", "MobileSafariSettings.bundle", "Wallpaper.bundle", "VPNPreferences.bundle"):
    transplant(f"System/Library/PreferenceBundles/{_b}")
print("Settings: iPad donor Preferences.app + pane bundles (locale lists, keyboards, About strings/layout in ~ipad idiom)")
# Setup.app is NOT transplanted wholesale (the Skeuse overlay's iPhone Setup may carry activation patches);
# add only the donor's *~ipad images the stage lacks: SetupNew@2x~ipad (welcome 'seed' picture), clouds, linen.
for _r, _ds, _fs in os.walk(os.path.join(DONOR, "Applications/Setup.app")):
    for _n in _fs:
        if "~ipad" not in _n: continue
        _rel = os.path.join("Applications/Setup.app", os.path.relpath(os.path.join(_r, _n), os.path.join(DONOR, "Applications/Setup.app")))
        if not os.path.lexists(S(_rel)): put(_rel, open(os.path.join(_r, _n), "rb").read(), os.stat(os.path.join(_r, _n)).st_mode & 0o7777)
print("Setup: donor ~ipad images added (SetupNew seed picture, clouds, linen)")
transplant("Library/Wallpaper/iPad")
MUS = "Applications/Music~ipad.app"
if os.path.isdir(os.path.join(DONOR, MUS)):
    shutil.rmtree(S("Applications/Music~iphone.app"), ignore_errors=True); [own.pop(k) for k in list(own) if k.startswith("Applications/Music~iphone.app")]
    transplant(MUS)
    _mi = f"Applications/Music~ipad.app/Info.plist"; _md = plistlib.load(open(S(_mi), "rb")); _md.pop("LSRequiresIPhoneOS", None); put(_mi, plistlib.dumps(_md), 0o644)   # iPad SpringBoard app discovery filters this donor bundle with the key present (verified live)
    if os.path.lexists(S("Applications/Music.app")): os.remove(S("Applications/Music.app"))
    link("Applications/Music.app", "Music~ipad.app"); print("Music: iPad donor + Music.app symlink")
else: warn.append("Music~ipad.app not in donor (run tools/extract_ipad613.py); iPhone Music would ship scaled - refusing to stay silent about it")
# Cydia (from the Skeuse overlay): make the bundle's executable bit + ownership explicit in the image so a
# fresh flash launches it (live-found: on an updated-on-device rootfs Cydia needed chown root + chmod 755).
# Icon-cache clearing is runtime-only (fresh images have no cache); after any live bundle swap on a running
# device, delete com.apple.icons.cache/sharedimagecache/IconState.plist and killall SpringBoard (see docs).
CY = "Applications/Cydia.app"
if os.path.isdir(S(CY)):
    _cyb = f"{CY}/Cydia"
    if os.path.exists(S(_cyb)): put(_cyb, open(S(_cyb), "rb").read(), 0o755); print("Cydia: binary re-put root:755 (owners entry fixed)")
    else: warn.append("Cydia.app present but binary missing")
else: warn.append("Cydia.app missing from stage (Skeuse overlay did not add it?)")
json.dump(own, open(a.owners, "w")); print("\n".join("WARNING: " + x for x in warn))
assert open(S(LO), "rb").read()[0x38a07d:0x38a081] == b"J85m", "a later step replaced the patched locationd"
