#!/bin/bash
# ios6-j85m.sh: one entry point for the iPad mini 3 Wi-Fi (j85m) port, mirroring ./ios6's flow.
# The 5s ./ios6 is untouched; every step here calls the existing *-j85m.sh scripts (and their
# guards) in order. Nothing destructive happens in this wrapper itself.
#   ./ios6-j85m.sh setup    download keys + build kernel/iBoot/SSH ramdisk/rootfs (no iPad needed)
#   ./ios6-j85m.sh install  ERASES the iPad: read-only check first, then flash (asks ERASE itself)
#   ./ios6-j85m.sh boot     tethered boot of installed iOS 6 (after every power-off)
#   ./ios6-j85m.sh app X.ipa  install apps over USB on the running iPad
# KIT: your Legacy iOS Kit checkout (auto-detected next to this folder, else ~/Legacy-iOS-Kit).
set -euo pipefail; cd "$(cd "$(dirname "$0")" && pwd)"
ev() { [ -z "${IOS6_GUI:-}" ] || printf '@@%s\n' "$*"; } # progress for gui/ios6gui.py
say() { echo "$*"; }; good() { echo "  ok      $*"; }; bad() { echo "  missing $*"; MISSING=1; }; note() { echo "  note    $*"; }; die() { echo "$*" >&2; exit 1; }
check() { # what is missing on this computer (changes nothing); prints ok/missing/note lines the GUI reads
  MISSING=; say "This computer"
  case "$(uname -sm)" in *Linux*x86_64*|*Linux*arm64*|Darwin*) good "$(uname -sm)";; *) bad "Linux x86_64 or macOS (found: $(uname -sm))";; esac
  local c; for c in git curl python3 ssh openssl xxd; do command -v "$c" >/dev/null && good "$c" || bad "$c"; done
  command -v sha1sum >/dev/null || command -v shasum >/dev/null && good "sha1sum/shasum" || bad "sha1sum (coreutils) or shasum"
  if [ "$(uname -s)" = Linux ]; then
    for c in bsdtar xz iproxy usbmuxd ss lsmod; do command -v "$c" >/dev/null && good "$c" || bad "$c (Debian/Ubuntu package)"; done
  else
    note "iproxy/usbmuxd come from Legacy iOS Kit on macOS; ss/lsmod are Linux-only and skipped"
  fi
  python3 -c 'import venv, ensurepip' 2>/dev/null && good "python3 venv" || bad "python3 venv"
  local free; free=$(df -Pk "$PWD" | awk 'NR==2{print int($4/1048576)}')
  if [ -e work/rootfs-j85m/image/manifest.txt ] || [ "${free:-0}" -ge 30 ]; then good "$free GB free"; else bad "30 GB of free space here (now $free GB)"; fi
  [ -z "$MISSING" ] && say "Everything is here." || return 1
}
gui() { # PySide6 needs Python >= 3.10: the stock `python3` on macOS may be older (3.8 has no PySide6 at all)
  local py=; for c in python3.14 python3.13 python3.12 python3.11 python3.10 python3; do command -v "$c" >/dev/null && "$c" -c 'import sys; sys.exit(0 if sys.version_info >= (3, 10) else 1)' 2>/dev/null && { py=$c; break; }; done
  [ -n "$py" ] || die "Python >= 3.10 not found for the window (brew install python@3.13, then run ./ios6-j85m.sh gui again)."
  local pybin=$py
  if ! "$py" -c 'import PySide6.QtWidgets' 2>/dev/null; then py=$PWD/work/gui-venv/bin/python
    "$py" -c 'import PySide6.QtWidgets' 2>/dev/null || { echo "Getting the window's toolkit (Qt, 85 MB, once)..."; mkdir -p work; rm -rf work/gui-venv; "$pybin" -m venv work/gui-venv && work/gui-venv/bin/pip -q install PySide6-Essentials==6.12.1; } || return 1; fi
  "$py" gui/ios6gui.py
}
if [ -z "${KIT:-}" ]; then
  for d in "$HOME/Legacy-iOS-Kit" "$(dirname "$PWD")/Legacy-iOS-Kit-main" "$(dirname "$PWD")/Legacy-iOS-Kit" "$PWD/third_party/Legacy-iOS-Kit" "$PWD/../Legacy-iOS-Kit-main"; do
    [ -x "$d/bin/macos/img4" ] || [ -x "$d/bin/linux/x86_64/img4" ] && { KIT=$d; break; }; done
fi
export KIT=${KIT:-$HOME/Legacy-iOS-Kit}
SKEUSE=d1459a9a1c42df5db1ca741c086121dac2faadc6; KITREV=63179c3b4fe9d070bb0026f76feff8e763d1f37d
CLANG=https://github.com/L1ghtmann/llvm-project/releases/download/test-210562a/iOSToolchain-x86_64.tar.xz; CLANGSUM=a72a7a577e2fbe2838b6b5e9c72034fa7d114af96f0e1d4b016f18730ce4056e
SDK=https://github.com/theos/sdks/releases/download/master-146e41f/iPhoneOS16.5.sdk.tar.xz; SDKSUM=5e0fd3f01266cce4ce012d4a99b38eb56578fca40d09edc81cd83dee958202fb
get() { [ "$(sha256sum "$3" 2>/dev/null | cut -d" " -f1)" = "$2" ] && return; curl -fL --retry 3 -sS -o "$3" "$1"; [ "$(sha256sum "$3" 2>/dev/null | cut -d" " -f1)" = "$2" ] || { rm -f "$3"; echo "$3: wrong checksum"; return 1; }; }
ensure_tools() { # Skeuse, Legacy iOS Kit, Theos, venv - same pinned sources as ./ios6 (Linux: real tarballs; macOS: Kit's macOS tools + clang shim)
  ev step skeuse run
  [ -d third_party/Skeuse/.git ] || git clone -q https://github.com/KiwiOnGit/Skeuse third_party/Skeuse
  git -C third_party/Skeuse checkout -q $SKEUSE; ev step skeuse ok
  if [ ! -x "$KIT/bin/linux/x86_64/img4" ] && [ ! -x "$KIT/bin/macos/img4" ]; then
    ev step kit run
    echo "Legacy iOS Kit not found at $KIT - cloning pinned copy into third_party/"; KIT=$PWD/third_party/Legacy-iOS-Kit; export KIT
    git init -q "$KIT"; git -C "$KIT" fetch -q --depth 1 https://github.com/LukeZGD/Legacy-iOS-Kit $KITREV; git -C "$KIT" checkout -q $KITREV; ev step kit ok
  else ev step kit ok; fi
  ev step venv run
  # setup must not use Apple's stock python3 (3.8 on macOS): pip resolves it to
  # pyimg4 0.8.6, whose LZSS decompression corrupts the kernelcache (the raw file
  # starts "om  " instead of the Mach-O magic, and port_fine.py then dies with a
  # huge struct.error offset). Require >=3.10 and pyimg4>=0.8.9, recreating a bad venv.
  local pybin=; for c in python3.13 python3.12 python3.11 python3.10 python3.14 python3; do command -v "$c" >/dev/null && "$c" -c 'import sys; sys.exit(0 if sys.version_info >= (3, 10) else 1)' 2>/dev/null && { pybin=$c; break; }; done
  [ -n "$pybin" ] || die "Python >= 3.10 not found for the venv (stock macOS python3 is 3.8 and its pyimg4 0.8.6 corrupts kernel decompression); brew install python@3.13, then run setup again."
  if ! { [ -x venv/bin/python ] && venv/bin/python -c 'import sys; sys.exit(0 if sys.version_info >= (3, 10) else 1)' && venv/bin/python -c 'import pyimg4, remotezip, numpy, capstone, unicorn, zstandard; from importlib.metadata import version; v=[int(x) for x in version("pyimg4").split(".")]; assert v[:3] >= [0, 8, 9], version("pyimg4")' ; } 2>/dev/null; then
    rm -rf venv; "$pybin" -m venv venv; venv/bin/pip install -q -U pip; venv/bin/pip install -q 'pyimg4>=0.8.9' remotezip numpy capstone unicorn zstandard;
  fi
  ev step venv ok
  if [ -z "${THEOS:-}" ]; then
    ev step theos run
    if [ -x "$HOME/theos/toolchain/linux/iphone/bin/clang" ]; then THEOS=$HOME/theos;
    elif [ -x "$PWD/third_party/theos/toolchain/linux/iphone/bin/clang" ]; then THEOS=$PWD/third_party/theos;
    else THEOS=$PWD/third_party/theos; mkdir -p work/dl "$THEOS/toolchain" "$THEOS/sdks"
      if [ "$(uname -s)" = Darwin ]; then
        get "$SDK" "$SDKSUM" work/dl/sdk.tar.xz; tar -xf work/dl/sdk.tar.xz -C "$THEOS/sdks"; rm -f work/dl/sdk.tar.xz
        mkdir -p "$THEOS/toolchain/linux/iphone/bin"
        ln -sf "$(command -v clang)" "$THEOS/toolchain/linux/iphone/bin/clang"; ln -sf "$(command -v nm)" "$THEOS/toolchain/linux/iphone/bin/nm"; ln -sf "$KIT/bin/macos/ldid" "$THEOS/toolchain/linux/iphone/bin/ldid"
        rm -f "$THEOS/toolchain/linux/iphone/bin/ld"; printf '#!/bin/bash\ncase " $* " in *" -undefined "*) exec %s "$@" -not_for_dyld_shared_cache;; *) exec %s "$@";; esac\n' "$(command -v ld)" "$(command -v ld)" > "$THEOS/toolchain/linux/iphone/bin/ld"; chmod +x "$THEOS/toolchain/linux/iphone/bin/ld"
      else
        get "$CLANG" "$CLANGSUM" work/dl/clang.tar.xz; get "$SDK" "$SDKSUM" work/dl/sdk.tar.xz
        tar -xf work/dl/clang.tar.xz -C "$THEOS/toolchain"; tar -xf work/dl/sdk.tar.xz -C "$THEOS/sdks"; rm -f work/dl/*.tar.xz
      fi
    fi
  fi
  export THEOS; ev step theos ok; echo "tools: KIT=$KIT THEOS=$THEOS"
}
ipsw() { # NAME SIZE SHA1 URL - download once, verify, resumable like ./ios6
  local f size sum url; read -r f size sum url <<< "$1"; mkdir -p ipsw; ev dl "$f" "$size"
  [ "$(stat -c %s "ipsw/$f" 2>/dev/null || stat -f %z "ipsw/$f" 2>/dev/null)" = "$size" ] && [ "$(sha1sum "ipsw/$f" 2>/dev/null | cut -d" " -f1)" = "$sum" ] && { echo "ok $f"; ev dl "$f" ok; return; }
  echo "downloading $f ($((size / 1000000)) MB)..."; curl -fL --retry 5 -C - -o "ipsw/$f.part" "$url" || { echo "download stopped; run setup again to resume"; return 1; }
  mv "ipsw/$f.part" "ipsw/$f"; ev dl "$f" verify; [ "$(sha1sum "ipsw/$f" | cut -d" " -f1)" = "$sum" ] || { echo "ipsw/$f damaged (sha1 mismatch), delete and retry"; return 1; }; echo "ok $f"; ev dl "$f" ok
}
case "${1:-}" in
  gui) gui;;
  check) check;;
  setup)
    check || die "Install what is missing, then run ./ios6-j85m.sh setup again."
    ensure_tools; mkdir -p boot work/fw
    ipsw "iPhone5,1_6.1.4_10B350.ipsw 1037550400 53b6aa61ee9c258ea66d8c28bb5bfe3fd4ba7939 https://secure-appldnld.apple.com/iOS6.1/091-3403.20130502.Xerz1/iPhone5,1_6.1.4_10B350_Restore.ipsw"
    ipsw "iPhone8,4_10.2.1_14D27.ipsw 2355627938 a091a70b44f8aeb347408447c15d1718f8c9962a http://appldnld.apple.com/ios10.2.1/031-96769-20170112-61558B4E-D81D-11E6-9610-F301D55B5B9D/iPhoneSE_10.2.1_14D27_Restore.ipsw"
    ipsw "iPad4,7_10.2.1_14D27.ipsw 2490845162 382cdac23ed5bb617ef99b2cc583e89d7cee585d http://appldnld.apple.com/ios10.2.1/031-96827-20170112-6158A946-D81D-11E6-AE88-FD01D55B5B9D/iPad_64bit_TouchID_10.2.1_14D27_Restore.ipsw"
    ipsw "iPad3,4_6.1.3_10B329_Restore.ipsw 1174878398 e4de25259eff8deb00859c0482e57c02630b3103 https://secure-appldnld.apple.com/iOS6.1/091-2407.20130319.vs6yt/iPad3,4_6.1.3_10B329_Restore.ipsw"
    ev step keys run; [ -s boot/keys.txt ] || { PRODUCT=iPad4,7 venv/bin/python tools/fwkeys.py 14D27 iBSS iBEC > boot/keys.txt; echo "boot/keys.txt (iPad4,7) written"; }; ev step keys ok
    ev step prepare run; ./prepare-j85m.sh; ev step prepare ok
    ev step iboot run; ./build-iboot-j85m.sh; ev step iboot ok
    ev step kernel run; ./build-kernel-j85m.sh; ev step kernel ok
    ev step sshrd run; ./tools/sshrd_j85m.sh; ev step sshrd ok
    ev step rootfs run; ./build-rootfs-j85m.sh; ev step rootfs ok
    echo "setup done. Next: ./ios6-j85m.sh install (erases the iPad)";;
  install)
    BIN=$KIT/bin/linux/x86_64; [ "$(uname -s)" = Darwin ] && BIN=$KIT/bin/macos
    [ -x "$BIN/irecovery" ] || die "irecovery not found at $BIN/irecovery - Legacy iOS Kit not found (set KIT=/path/to/Legacy-iOS-Kit). The iPad's DFU state cannot be checked without it."
    wait_dfu() { # the iPad leaves DFU as soon as a ramdisk/kernel boots; before every boot-ssh it must go back to a black screen
      echo ">> Put the iPad in DFU now: hold Power+Home 10 s, release Power, keep Home ~10 s (screen stays black). Waiting..."; ev ask dfu
      for i in $(seq 1 180); do "$BIN/irecovery" -q 2>/dev/null | grep -q 'MODE: DFU' && { echo "DFU detected"; ev dfu ok; return 0; }; sleep 1; done
      echo "no DFU after 3 minutes - stopping (nothing was flashed in this step)"; return 1
    }
    ev phase check; echo "1/3 storage check (read-only)"; ./boot-ssh-j85m.sh check; ./disk-check-j85m.sh
    echo "Report above must show a known GPT with both copies agreeing. Then press Enter to accept and flash,"
    ev ask yes; read -r -p "or Ctrl-C to stop: " _
    mkdir -p work/flash; echo "checked by ./ios6-j85m.sh $(date +%F)" > work/flash/CHECK_OK
    ev phase table; echo "2/3 partition table"; wait_dfu; ./boot-ssh-j85m.sh install; ./flash-ios6-j85m.sh || true
    ev phase write; echo "3/3 system"; wait_dfu; ./boot-ssh-j85m.sh install; ./flash-ios6-j85m.sh
    ev phase first; echo "Installed. Boot with: ./ios6-j85m.sh boot";;
  boot) ./boot-ios6-j85m.sh full;;
  app) shift; ./install-ipa-j85m.sh "$@";;
  *) if [ -z "${1:-}" ] && [ -t 1 ] && { [ -n "${DISPLAY:-}${WAYLAND_DISPLAY:-}" ] || [ "$(uname -s)" = Darwin ]; }; then
       gui; exit $?
     fi
     if [ -z "${1:-}" ] && [ -t 0 ] && [ -t 1 ]; then
       echo "PadDance: iOS 6 on the iPad mini 3 Wi-Fi (j85m)"
       printf '  1  set up (build everything)\n  2  install on the iPad (ERASES it)\n  3  start iOS 6\n  4  storage check (read-only)\n  q  quit\n'
       read -r -p "> " a
       case $a in
         1) exec "$0" setup;;
         2) exec "$0" install;;
         3) exec "$0" boot;;
         4) ./boot-ssh-j85m.sh check && ./disk-check-j85m.sh;;
         q|"") ;;
         *) echo "pick 1, 2, 3, 4 or q"; exit 2;;
       esac
       exit 0
     fi
     echo "PadDance for iPad mini 3 Wi-Fi (j85m):  ./ios6-j85m.sh gui|check|setup|install|boot|app X.ipa"
     [ -z "${1:-}" ] && exit 0; exit 2;;
esac
