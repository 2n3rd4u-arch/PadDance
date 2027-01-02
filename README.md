<h1 align="center">PadDance</h1>

<p align="center"><b>iOS 6 on the iPad mini 3 (Wi-Fi)</b></p>

iOS 6.1.4 running natively on the iPad mini 3 Wi-Fi (`iPad4,7`, model A1599, board `j85m`/`J85mAP`, CPID 0x8960), a tablet that shipped with iOS 8.

[Status in detail](docs/STATUS.md) · [How the port works](docs/PORT_J85M.md) · [Manual steps](docs/MANUAL.md)

PadDance is a port of [Sundance](https://github.com/RosemGuy/Sundance) (and [Skeuse](https://github.com/KiwiOnGit/Skeuse) by KiwiOnGit), bringing the 32-bit iOS 6.1.4 to the A7 iPad mini 3 Wi-Fi using a patched 64-bit iOS 10.2.1 kernel.

> [!WARNING]
> - **Installing erases the whole tablet.** Going back means a full restore to the latest iOS 12.
> - **Tethered:** after every power-off the tablet needs a computer to start.
> - **Only iPad4,7** (iPad mini 3 Wi-Fi). Other models are refused.
> - **Weak security:** code signing checks are off and the keychain is only obfuscated. No real accounts or private data.
> - Experimental software. No warranty.

## Install

You need MacOS on a 64-bit computer, 30 GB of free space, and a Lightning cable.

```sh
git clone https://github.com/2n3rd4u-arch/Sundance-iPadMini3 PadDance
cd PadDance
./ios6-j85m.sh
```

1. **Prepare** downloads necessary firmware files from Apple and builds the j85m kernel and ramdisk.
2. **Install** erases the tablet and guides you through DFU mode.

After every power-off: **Start iOS 6** via `./ios6-j85m.sh boot`.

## What works

| | |
| --- | --- |
| ✅ Works | Display, touch, GPU acceleration, sound and microphone, Wi-Fi, app installs over USB, hardware video decoding, motion sensors |
| 🟡 With limits | Screen rotation (works only with software compositing, which is slow; with GPU compositing the screen splits while rotating), Safari (older JS support), Bluetooth (no sound), location and compass (Wi-Fi based) |
| ❌ Not yet | Touch ID, Camera, Cellular (Wi-Fi only device), Light sensor, starting without a computer |

## <b>TODO</B>
- [ ] Working Screen Rotation
- [ ] Touch ID
- [ ] Cameras


Details and notes: [docs/PORT_J85M.md](docs/PORT_J85M.md).

## Credits

- [RosemGuy/Sundance](https://github.com/RosemGuy/Sundance): The iPhone 5s port and installer framework
- [KiwiOnGit/Skeuse](https://github.com/KiwiOnGit/Skeuse): The original port (iOS 6 on A7), kernel patches, overlay, and tools
- [Legacy iOS Kit](https://github.com/LukeZGD/Legacy-iOS-Kit) and authors of its bundled tools (`img4`, `iBoot64Patcher`, `gaster`, `irecovery`, `hfsplus`, `tsschecker`, etc.)
- [Theos SDKs](https://github.com/theos/sdks) and [L1ghtmann's iOS toolchain](https://github.com/L1ghtmann/llvm-project)
- iPhone 5s port by [RosemDude](https://github.com/RosemGuy); touch, Wi-Fi, and installer fixes by [lvyufeng](https://github.com/lvyufeng)
- iPad mini 3 (`j85m`, `iPad4,7`) port by 2N3RD4U, tooling (`tools/*_j85m.py`), and script twins (`*-j85m.sh`) developed for PadDance, supporting macOS, wriiten by Opencode.

No Apple files are included; scripts download them from Apple. GPL-2.0, like Skeuse and Sundance. Not affiliated with Apple.
