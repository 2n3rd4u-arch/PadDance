#!/usr/bin/env python3
"""Decrypt + extract the iOS 6.1.3 iPad4 (iPad3,4) rootfs from ipsw/iPad3,4_6.1.3_10B329.ipsw.

Donor for iPad-native SpringBoard assets (SpringBoard.app, SpringBoardUI, wallpapers, Music.app)
that the iPhone iOS 6.1.4 rootfs lacks (dock rendering, iPad lockscreen layout, linen ~ipad assets).
RootFS key is fetched at build time from the public Legacy iOS Kit keys list (never stored here).
Output: work/ipad613/rootfs/ (extracted tree).
"""
import json, os, plistlib, shutil, sys, urllib.request, zipfile
sys.path.insert(0, "third_party/Skeuse/tools"); import vfdecrypt

IPSW = "ipsw/iPad3,4_6.1.3_10B329_Restore.ipsw"
OUT = "work/ipad613"; DMG = f"{OUT}/ios6-ipad.dmg"; ENC = f"{OUT}/enc.dmg"
os.makedirs(OUT, exist_ok=True)
if not os.path.exists(f"{OUT}/rootfs.done"):
    with zipfile.ZipFile(IPSW) as z:
        name = plistlib.loads(z.read("Restore.plist"))["SystemRestoreImages"]["User"]; print("rootfs", name, flush=True)
        if not os.path.exists(ENC):
            with z.open(name) as s, open(ENC, "wb") as d: shutil.copyfileobj(s, d, 1 << 22)
    if not os.path.exists(DMG):
        u = "https://raw.githubusercontent.com/LukeZGD/Legacy-iOS-Kit-Keys/master/iPad3,4/10B329/index.html"
        keys = json.load(urllib.request.urlopen(u, timeout=30))["keys"]
        key = [k["key"] for k in keys if k["image"] == "RootFS"][0]; assert len(key) == 72, len(key)
        vfdecrypt.decrypt_dmg(ENC, DMG, key); print("decrypted", os.path.getsize(DMG), flush=True)
    if os.path.exists(ENC): os.remove(ENC)
    import subprocess
    py = sys.executable
    subprocess.run([py, "third_party/Skeuse/tools/hfsx.py", "extract", DMG, f"{OUT}/rootfs"], check=True)
    open(f"{OUT}/rootfs.done", "w").write("ok")
print("ready:", f"{OUT}/rootfs")
