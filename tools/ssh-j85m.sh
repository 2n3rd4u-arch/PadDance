# sourced: R CMD... runs CMD on the phone's SSH ramdisk. Picks the 5s when another iPhone is connected too.
K=${KIT:-$HOME/Legacy-iOS-Kit}; B=$K/bin/linux/x86_64; [ "$(uname -s)" = Darwin ] && B=${B%linux/x86_64}macos
R() {
  local up; if command -v ss >/dev/null; then ss -ltn | grep -q ':2242 ' && up=1; else lsof -iTCP:2242 -sTCP:LISTEN >/dev/null 2>&1 && up=1; fi
  if [ -z "$up" ]; then
    local u; if [ "$(uname -s)" = Darwin ]; then
      u=$(command -v idevice_id >/dev/null && idevice_id -l 2>/dev/null | head -1 || true)
      # fall back to the Apple device's own USB serial (in SSH-ramdisk mode it reads "SSHRD_Script ..."); hubs/T2 also match 1452 but have all-zero serials
      [ -n "$u" ] || u=$(ioreg -r -c IOUSBHostDevice -l -w 0 2>/dev/null | awk '/^\+\-o/ { if (ven==1452 && ser!~/^0+$/) print ser; ven=""; ser="" } /"idVendor" = 1452/ { ven=1452 } /"USB Serial Number"/ { v=$0; sub(/.*"USB Serial Number" = "/,"",v); sub(/".*/,"",v); ser=v } END { if (ven==1452 && ser!~/^0+$/) print ser }' | head -1)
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
