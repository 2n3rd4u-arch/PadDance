SSHPASS=alpine "/Users/user/Documents/Default Project/Legacy-iOS-Kit-main/bin/macos/sshpass" -e ssh -F /dev/null -p 2262 -o StrictHostKeyChecking=no -o UserKnownHostsFile=/dev/null -o LogLevel=ERROR -o IdentitiesOnly=yes -o PreferredAuthentications=password -o HostKeyAlgorithms=+ssh-rsa root@127.0.0.1 << 'EOF'
echo "=== 1. Checking all MobileSubstrate tweaks ==="
ls -la /Library/MobileSubstrate/DynamicLibraries/

echo ""
echo "=== 2. Fixing default.plist to use N51AP (iPhone 5s) ==="
cd /System/Library/CoreServices/SpringBoard.app/
# The Skeuse port is native to iPhone 5s (N51).
cp N51AP.plist default.plist
echo "Created default.plist from N51AP.plist"

echo ""
echo "=== 3. Restarting SpringBoard ==="
launchctl stop com.apple.SpringBoard
sleep 5

echo ""
echo "=== 4. Checking logs for tweak loading ==="
tail -n 100 /var/log/system.log 2>/dev/null | grep -iE "MobileSubstrate|Skeuse|A5s|Antigravity|SpringBoard" | tail -20
EOF