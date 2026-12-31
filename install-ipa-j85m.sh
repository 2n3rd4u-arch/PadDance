#!/bin/bash
# ./install-ipa.sh APP.ipa...: installs IPAs on the booted iOS 6 phone over USB. Needs a 32-bit app without App Store encryption; one without
# any code signature gets an ad-hoc one here first (the kernel starts nothing unsigned).
set -euo pipefail; cd "$(dirname "$0")"
if [ -z "${KIT:-}" ]; then
  for d in "$HOME/Legacy-iOS-Kit" "$(dirname "$PWD")/Legacy-iOS-Kit-main" "$(dirname "$PWD")/Legacy-iOS-Kit" "$PWD/third_party/Legacy-iOS-Kit" "$PWD/../Legacy-iOS-Kit-main"; do
    [ -x "$d/bin/macos/img4" ] || [ -x "$d/bin/linux/x86_64/img4" ] && { KIT=$d; break; }; done
fi
K=${KIT:-$HOME/Legacy-iOS-Kit}/bin/linux/x86_64; [ "$(uname -s)" = Darwin ] && K=${K%linux/x86_64}macos; LD=${THEOS:-$HOME/theos}/toolchain/linux/iphone/bin/ldid
[ $# -gt 0 ] || { sed -n 2,3p "$0"; exit 1; }
D=$(mktemp -d); trap 'rm -rf "$D"' EXIT; bad=0
for f; do
    rm -rf "$D/x"; mkdir "$D/x"
    bsdtar -tf "$f" 2>/dev/null | grep -qE '^/|\.\./|/\.\.' && { echo "$(basename "$f"): unsafe paths in archive, skipped"; bad=1; continue; }   # no absolute/parent paths out of the temp dir
    bsdtar -xf "$f" -C "$D/x" --no-same-owner || { bad=1; continue; }
    if r=$(python3 -I tools/ipa_check.py "$D/x"); then
        in="$f"
        if [ -n "$r" ]; then
            echo "$(basename "$f"): no code signature, adding an ad-hoc one"; while IFS= read -r b; do "$LD" -S "$b"; done <<< "$r"
            in="$D/app.ipa"; rm -f "$in"; (cd "$D/x" && bsdtar --format zip -cf "$in" Payload)
        fi
        echo "== $(basename "$f")"; LD_LIBRARY_PATH="$K/lib" "$K/ideviceinstaller" install "$in" 2>&1 | grep -E 'Complete|ERROR|Could not' || bad=1
    else bad=1; fi
done
exit $bad
