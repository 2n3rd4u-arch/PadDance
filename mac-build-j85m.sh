#!/bin/bash
# Build Sundance for the iPad mini 3 Wi-Fi (j85m) FROM macOS, inside a Linux x86_64 container.
#
# Why: Sundance's build tools are Linux binaries (Legacy iOS Kit's img4/iBoot64Patcher/... and
# Theos' linux/iphone clang+ldid) and will not run on macOS, Intel or Apple silicon. The Python
# kernel-port stages (tools/port_fine.py, make_j85m.py, make_nosep_j85m.py) DO run natively on
# macOS and have been verified here; this script runs the remaining Linux-only steps in a
# Colima (Lima VM) + Docker container on this Mac instead of asking for a second computer.
#
#   ./mac-build-j85m.sh kernel     # prepare + iBSS/iBEC + kernel stages 1-3 (img4 packing)
#   ./mac-build-j85m.sh rootfs     # + full rootfs build (needs the 3 IPSWs in ipsw/, ~30 GB, slow)
#   ./mac-build-j85m.sh shell      # shell in the build container
#
# What this deliberately does NOT do: DFU boot/flash. gaster/irecovery need raw USB access to
# the iPad in DFU mode; a container has none, and QEMU-style USB emulation makes gaster hang
# (see README). For ./boot-*-j85m.sh / ./flash-ios6-j85m.sh use a native Linux machine, or a
# Linux VM with USB passthrough (e.g. VMware Fusion, which is installed on this Mac).
set -euo pipefail
cd "$(cd "$(dirname "$0")" && pwd)"
KITREV=63179c3b4fe9d070bb0026f76feff8e763d1f37d

command -v colima >/dev/null && command -v docker >/dev/null || {
  echo "Install the container runtime first:  brew install colima docker"; exit 1; }
docker info >/dev/null 2>&1 || {
  echo "Starting Colima (Linux x86_64 VM, 4 CPU / 8 GB / 80 GB disk, first run downloads it)..."; colima start --arch x86_64 --cpu 4 --memory 8 --disk 80; }
docker build -q -t sundance-j85m-build tools/host >/dev/null && echo "build image ready (sundance-j85m-build)"

run() { # args: command run in the container, repo mounted at /work; venv is a tmpfs (the host's macOS venv must not leak in)
  docker run --rm -v "$PWD:/work" -v sundance-kit:/work/third_party/Legacy-iOS-Kit \
    --mount type=tmpfs,destination=/work/venv \
    -e KIT=/work/third_party/Legacy-iOS-Kit -w /work sundance-j85m-build bash -euc "$1"; }
clonekit() { run "[ -x third_party/Legacy-iOS-Kit/bin/linux/x86_64/img4 ] || { git clone -q https://github.com/LukeZGD/Legacy-iOS-Kit /work/third_party/Legacy-iOS-Kit; git -C /work/third_party/Legacy-iOS-Kit checkout -q $KITREV; }"; }
keys() { [ -s boot/keys.txt ] || { mkdir -p boot; PRODUCT=iPad4,7 python3 -I tools/fwkeys.py 14D27 iBSS iBEC > boot/keys.txt; echo "boot/keys.txt written (j85m iBSS/iBEC keys)"; }; }

case "${1:-kernel}" in
  kernel)
    keys; clonekit
    run 'python3 -m venv venv 2>/dev/null || true; venv/bin/pip install -q pyimg4==0.8.9 remotezip numpy capstone unicorn zstandard
         git -C third_party/Skeuse checkout -q d1459a9 2>/dev/null || git clone -q https://github.com/KiwiOnGit/Skeuse third_party/Skeuse
         ./prepare-j85m.sh && ./build-iboot-j85m.sh && ./build-kernel-j85m.sh'
    echo "done: boot/iBSS.j85m.img4 boot/iBEC.j85m{,.full}.img4 boot/kernel.j85m.stage{1,2,3}.img4";;
  rootfs)
    echo "Rootfs needs Theos (Linux clang) + 3 IPSWs in ipsw/ - this runs the full ./ios6-style setup inside the container."
    keys; clonekit
    run 'python3 -m venv venv; venv/bin/pip install -q pyimg4==0.8.9 remotezip numpy capstone unicorn zstandard
         export THEOS=$PWD/third_party/theos; mkdir -p $THEOS/toolchain $THEOS/sdks work/dl
         [ -x $THEOS/toolchain/linux/iphone/bin/clang ] || {
           curl -fL -sS -o work/dl/clang.tar.xz https://github.com/L1ghtmann/llvm-project/releases/download/test-210562a/iOSToolchain-x86_64.tar.xz
           curl -fL -sS -o work/dl/sdk.tar.xz https://github.com/theos/sdks/releases/download/master-146e41f/iPhoneOS16.5.sdk.tar.xz
           tar -xf work/dl/clang.tar.xz -C $THEOS/toolchain; tar -xf work/dl/sdk.tar.xz -C $THEOS/sdks; rm -f work/dl/*.tar.xz; }
         ./prepare-j85m.sh && ./build-iboot-j85m.sh && ./build-kernel-j85m.sh && tools/sshrd_j85m.sh && ./build-rootfs-j85m.sh'
    echo "done: work/rootfs-j85m/image (flashing still needs native Linux/USB passthrough, see header)";;
  shell) docker run --rm -it -v "$PWD:/work" -w /work sundance-j85m-build bash;;
  *) echo "usage: $0 kernel|rootfs|shell"; exit 2;;
esac
