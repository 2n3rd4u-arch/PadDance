# sourced: R CMD... runs CMD on the phone's SSH ramdisk. Picks the 5s when another iPhone is connected too.
_ROOT=$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)
if [ -z "${KIT:-}" ]; then
  for d in "$HOME/Legacy-iOS-Kit" "$(dirname "$_ROOT")/Legacy-iOS-Kit-main" "$(dirname "$_ROOT")/Legacy-iOS-Kit" "$_ROOT/third_party/Legacy-iOS-Kit" "$_ROOT/../Legacy-iOS-Kit-main"; do
    [ -x "$d/bin/macos/img4" ] || [ -x "$d/bin/linux/x86_64/img4" ] && { KIT=$d; break; }; done
fi
K=${KIT:-$HOME/Legacy-iOS-Kit}; B=$K/bin/linux/x86_64; [ "$(uname -s)" = Darwin ] && B=${B%linux/x86_64}macos
R() {
  local up; if command -v ss >/dev/null; then ss -ltn | grep -q ':2242 ' && up=1; else lsof -iTCP:2242 -sTCP:LISTEN >/dev/null 2>&1 && up=1; fi
  if [ -z "$up" ]; then
    local u; if [ "$(uname -s)" = Darwin ]; then
      # SSH-ramdisk mode first: the iPad's USB serial is "SSHRD_Script ..." (contains spaces, quote it as one arg).
      # idevice_id is NOT trusted first: in recovery/ramdisk mode it can emit garbage (an irecovery-style dump
      # was observed as the -u value, leaving iproxy listening on 2242 with nowhere to connect -> "waiting for SSH" forever).
      u=$(ioreg -r -c IOUSBHostDevice -l -w 0 2>/dev/null | awk '/"USB Serial Number" = "SSHRD_Script/ { v=$0; sub(/.*"USB Serial Number" = "/,"",v); sub(/".*/,"",v); print v; exit }')
      if [ -z "$u" ]; then u=$(command -v idevice_id >/dev/null && idevice_id -l 2>/dev/null | head -1 || true); case "$u" in *[!0-9a-fA-F]*|"") u=;; esac; fi
    else
      u=$(for d in /sys/bus/usb/devices/*; do [ "$(cat "$d/idVendor" 2>/dev/null)" = 05ac ] && [ "$(cat "$d/bcdDevice" 2>/dev/null)" = 0601 ] && cat "$d/serial"; done | head -1 || true)
    fi
    [ -n "$u" ] || return 1
    local px=iproxy; [ -x "$B/iproxy" ] && px="$B/iproxy"
    if command -v setsid >/dev/null; then setsid "$px" -s 127.0.0.1 -u "$u" 2242:22 >/dev/null 2>&1 </dev/null & else nohup "$px" -s 127.0.0.1 -u "$u" 2242:22 >/dev/null 2>&1 & fi; sleep 1
  fi
  SSHPASS=alpine "$B/sshpass" -e ssh -F /dev/null -p 2242 -o ConnectTimeout=5 -o ServerAliveInterval=15 -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null -o LogLevel=ERROR \
    -o IdentitiesOnly=yes -o PreferredAuthentications=password -o HostKeyAlgorithms=+ssh-rsa root@127.0.0.1 "$@"
}
