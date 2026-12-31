#!/bin/bash
# Builds the staged iOS 6.1.4 tree for the iPad mini 3 Wi-Fi (j85map) from the downloaded IPSWs. Touches only work/rootfs-j85m.
# Twin of build-rootfs.sh: the iOS 10 root is the mini 3's own (iPad4,7), there is no cellular step and no camera
# plugin yet (see docs/PORT_J85M.md). Requires the Skeuse overlay step to have run against the SE iOS 10 root as before.
# IPSWs needed in ipsw/: iPhone5,1_6.1.4_10B350.ipsw, iPhone8,4_10.2.1_14D27.ipsw (SE, for the overlay),
# iPad4,7_10.2.1_14D27.ipsw (this iPad). Runs only on Linux x86_64 (Theos toolchain).
set -euo pipefail
P=$(cd "$(dirname "$0")" && pwd); cd "$P"; W=work/rootfs-j85m; T=third_party/Skeuse/tools; PY=venv/bin/python
mkdir -p $W; rm -f $W/image/manifest.txt
[ -s $W/ios6_owners.json ] || { rm -rf $W/ios6; [ -s work/rootfs/ios6.dmg ] || $PY tools/extract_ios6.py; cp work/rootfs/ios6.dmg $W/ios6.dmg; $PY $T/hfsx.py extract $W/ios6.dmg $W/ios6 $W/ios6_owners.json; } # extract_ios6.py writes the shared work/rootfs/ios6.dmg
sys10() { # IPSW NAME: unpack the iOS 10.2.1 system image
  [ -f "$W/$2.done" ] && return; rm -rf "$W/$2"
  $PY - "$1" "$W/$2.dmg" <<'PY'
import plistlib, shutil, sys, zipfile
with zipfile.ZipFile(sys.argv[1]) as z:
    n = plistlib.loads(z.read("BuildManifest.plist"))["BuildIdentities"][0]["Manifest"]["OS"]["Info"]["Path"]; print("system image", n)
    with z.open(n) as s, open(sys.argv[2], "wb") as d: shutil.copyfileobj(s, d, 1 << 22)
PY
  $PY $T/hfsx.py extract "$W/$2.dmg" "$W/$2" | tail -1; rm -f "$W/$2.dmg"; touch "$W/$2.done"; }
sys10 ipsw/iPhone8,4_10.2.1_14D27.ipsw ios10_se & a=$!
sys10 ipsw/iPad4,7_10.2.1_14D27.ipsw ios10_j85m & b=$!
wait $a; wait $b
$PY $T/overlay.py apply --overlay release/skeuse-overlay.tar --ios6 $W/ios6 --ios10 $W/ios10_se --stage $W/stage --owners $W/owners.json
mkdir -p work/device; device/build.sh work/device/libA5sTouch.dylib
# libA5sUnlock.dylib (device/a5s_unlock.m): auto-unlock workaround for the broken lockscreen sliders on j85m; installed by port_rootfs_j85m.py
TB=${THEOS:-$HOME/theos}/toolchain/linux/iphone/bin; TSDK=$(ls -d ${THEOS:-$HOME/theos}/sdks/iPhoneOS*.sdk | head -1)
"$TB/clang" -target armv7s-apple-ios6.0 -isysroot "$TSDK" -O1 -fno-stack-protector -fblocks -w -c device/a5s_unlock.m -o work/device/a5s_unlock.o
"$TB/ld" -arch armv7s -dylib -ios_version_min 6.0 -undefined dynamic_lookup -install_name /Library/MobileSubstrate/DynamicLibraries/libA5sUnlock.dylib -syslibroot "$TSDK" -o work/device/libA5sUnlock.dylib work/device/a5s_unlock.o -framework Foundation -lobjc -lSystem
"$TB/ldid" -S work/device/libA5sUnlock.dylib
rm -rf work/device/gpu; GPU_STAGE=$PWD/$W/stage $PY device/build_gpu.py $W/ios10_j85m work/device/gpu
# no build_camera.py / build_cellular.sh here: both are 5s/SE-specific (docs/PORT_J85M.md)
rm -rf work/device/video; $PY device/build_video.py $W/ios10_j85m $W/stage work/device/video
device/build_touchid.sh $W/ios10_j85m work/device/touchid
mkdir -p work/device/web; $PY device/build_web.py work/device/web; $PY device/build_safari.py $W/stage/usr/lib/libSkeuSECompat.dylib work/device/web
$PY tools/extract_ipad613.py   # iPad 6.1.3 donor rootfs for the SpringBoard transplant in port_rootfs_j85m.py
$PY tools/port_rootfs_j85m.py --stage $W/stage --ios10 $W/ios10_j85m --owners $W/owners.json
cp $W/ios6/usr/lib/dyld $W/stage/usr/lib/dyld
$PY -I tools/cache_4k_5s.py $W/stage/System/Library/Caches/com.apple.dyld/dyld_shared_cache_armv7s $W/ios6/System/Library/Caches/com.apple.dyld/dyld_shared_cache_armv7s
$PY $T/build_flash_image.py --no-jb --staging "$P/$W/stage" --owners "$P/$W/owners.json" --stock-mount "$P/$W/ios6" --stock-owners "$P/$W/ios6_owners.json" --out "$P/$W/image"
