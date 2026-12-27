#!/bin/sh
# iOS 6 configd on this port can leave en0 associated without starting DHCP after a fresh boot.
# Ask IPConfiguration for DHCP when en0 has been joined to a network for a while and still has no usable IPv4 address.
# Without a network nothing is sent, and a request gets time to finish before the next one.
PATH=/bin:/usr/bin:/sbin:/usr/sbin
LINK=${LINK:-/usr/libexec/a5s_wifi_link}
echo "$(date) a5s_wifi_dhcp started"
bad=0 n=0
while :; do
    ip=$(ipconfig getifaddr en0 2>/dev/null)
    case "$ip" in ''|169.254.*) "$LINK" && bad=$((bad + 1)) || bad=0;; *) [ "$n" -ne 0 ] && echo "$(date) en0 has an IPv4 address"; bad=0 n=0;; esac
    # 15 s without an address: ask; then again every 30 s, after five tries every 2 minutes
    if [ "$n" -lt 5 ]; then every=6; else every=24; fi
    if [ "$bad" -ge 3 ] && [ $(((bad - 3) % every)) -eq 0 ]; then
        [ "$n" -eq 0 ] && echo "$(date) en0 has no IPv4 address; requesting DHCP"
        ipconfig set en0 DHCP >/dev/null 2>&1; n=$((n + 1))
    fi
    if [ "$bad" -gt 0 ]; then sleep 5; else sleep 20; fi
done
