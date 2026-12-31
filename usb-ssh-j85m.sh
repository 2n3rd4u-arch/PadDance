#!/bin/bash
# The system usbmuxd hides a phone without lockdownd (our SSH ramdisk). Run it without that check.
#   ./usb-ssh.sh        switch (asks for the sudo password)        ./usb-ssh.sh undo   back to normal
set -euo pipefail; PATH=$PATH:/usr/sbin:/sbin
if [ "$(uname -s)" = Darwin ]; then
  # macOS' system usbmuxd is launchd-owned and has no --no-preflight switch we can give it.
  # The SSH ramdisk does run lockdownd, so normally the system daemon already shows the device
  # and iproxy (tools/ssh.sh) just works; if SSH never comes up, replug and retry in DFU.
  echo "macOS: using the system usbmuxd (no --no-preflight switch needed/available)"; exit 0
fi
if [ "${1:-}" = undo ]; then sudo pkill -x usbmuxd || true; sleep 1; sudo systemctl start usbmuxd; echo "normal usbmuxd is back"; exit; fi
U=$(command -v usbmuxd || true); [ -n "$U" ] || { echo "usbmuxd not found (install the usbmuxd package)" >&2; exit 1; }
pgrep -af '^(/usr/s?bin/)?usbmuxd .*--no-preflight' >/dev/null && { echo "already switched"; exit; }
sudo systemctl stop usbmuxd; sleep 1; sudo pkill -x usbmuxd || true; sleep 1; sudo "$U" --no-preflight --user usbmux; sleep 2
pgrep -af 'usbmuxd .*--no-preflight' >/dev/null && echo "usbmuxd switched" || { echo "usbmuxd did not start"; exit 1; }
