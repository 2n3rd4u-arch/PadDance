# 1. Robustly patch both compatible and model strings
python3 -c "
import re
d = bytearray(open('work/fw/DeviceTree.j85map.raw', 'rb').read())
print('File size:', len(d))

# Patch compatible string (J85mAP variant -> N51AP)
m1 = re.search(b'[Jj]85[Mm][Aa][Pp]\x00', d)
if m1:
    old1 = m1.group(0)
    new1 = b'N51AP\x00' + b'\x00' * (len(old1) - 6)
    d[m1.start():m1.end()] = new1
    print(f'Patched compatible: {old1} -> N51AP')
else:
    print('Could not find J85mAP variant')

# Patch model string (iPad4,7 -> N51AP)
m2 = re.search(b'iPad4,7\x00', d)
if m2:
    old2 = m2.group(0)
    new2 = b'N51AP\x00' + b'\x00' * (len(old2) - 6)
    d[m2.start():m2.end()] = new2
    print(f'Patched model: {old2} -> N51AP')
else:
    print('Could not find iPad4,7')

open('work/fw/DeviceTree.n51spoof.raw', 'wb').write(d)
print('Saved patched raw file')
"

# 2. Repack into IM4P and IMG4
K="/Users/user/Documents/Default Project/Legacy-iOS-Kit-main"
"$K/bin/macos/img4tool" -c work/fw/DeviceTree.n51spoof.im4p -t rdtr -p work/fw/DeviceTree.n51spoof.raw
"$K/bin/macos/img4tool" -c boot/DeviceTree.j85m.n51.img4 -m work/fw/dt.im4m -p work/fw/DeviceTree.n51spoof.im4p

echo ""
echo "=== Ready to flash ==="
echo "1. Put the iPad into DFU mode (Home + Power 10s, release Power, hold Home)."
echo "2. Run these two commands:"
echo "\"$K/bin/macos/irecovery\" -f boot/DeviceTree.j85m.n51.img4"
echo "\"$K/bin/macos/irecovery\" -c go"