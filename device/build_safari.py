#!/usr/bin/env python3
"""device/build_safari.py COMPAT_DYLIB OUT: libA5sSafari.dylib + .plist (a5s_safari.c) for this build of Skeuse's libSkeuSECompat.dylib"""
import glob, os, re, subprocess, sys, tempfile
LIB, OUT = sys.argv[1:]; here = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); TH = os.environ.get("THEOS", os.path.expanduser("~/theos")); B = TH + "/toolchain/linux/iphone/bin/"
SDK = sorted(glob.glob(TH + "/sdks/iPhoneOS*.sdk"))[0]; T = here + "/third_party/Skeuse/tools"
nm = {l.split()[2]: int(l.split()[0], 16) for l in subprocess.run([B + "nm", LIB], capture_output=True, text=True, check=True).stdout.splitlines() if len(l.split()) == 3}
syms = subprocess.run([B + "nm", LIB], capture_output=True, text=True).stdout
assert f'{nm["_g_sock_fd"] - 44:08x} d _g_lock' in syms, "Safari's g_lock is not where it was (there are two of that name)"
s = open(T + "/libSkeuSESafari.c").read(); i = s.index("struct safari_tab_slot {"); st = s[i:s.index("};", i) + 2].replace("id  ", "void *")
with tempfile.TemporaryDirectory() as D:
    open(D + "/slot.h", "w").write(f'#include "{T}/ondevice/skeuse_web_ipc.h"\ntypedef void *IOSurfaceRef; typedef signed char BOOL_;\n{st}\n#define PAN_OFF {nm["_hv_handle_pan"]}u\n#define SLOTS_OFF {nm["_g_slots"]}u\n#define LOCK_OFF {nm["_g_sock_fd"] - 44}u\n')
    subprocess.run([B + "clang", "-target", "armv7s-apple-ios6.0", "-isysroot", SDK, "-I" + D, "-O2", "-w", "-fno-stack-protector", "-c", here + "/device/a5s_safari.c", "-o", D + "/s.o"], check=True)
    o = OUT + "/libA5sSafari.dylib"; os.makedirs(OUT, exist_ok=True)
    subprocess.run([B + "ld", "-arch", "armv7s", "-dylib", "-ios_version_min", "6.0", "-install_name", "/Library/MobileSubstrate/DynamicLibraries/libA5sSafari.dylib", "-syslibroot", SDK, "-o", o, D + "/s.o", "-lobjc", "-lSystem"], check=True, stderr=subprocess.DEVNULL)
    subprocess.run([B + "ldid", "-S", o], check=True)
open(OUT + "/libA5sSafari.plist", "w").write('<?xml version="1.0" encoding="UTF-8"?>\n<plist version="1.0"><dict><key>Filter</key><dict><key>Bundles</key><array><string>com.apple.mobilesafari</string></array></dict></dict></plist>\n')
