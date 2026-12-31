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

You need Linux (or macOS with Docker/Colima) on a 64-bit computer, 30 GB of free space, and a Lightning cable.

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
| ✅ Works | Display, touch, GPU acceleration, sound and microphone, Wi-Fi, app installs over USB, hardware video decoding, front camera, motion sensors, light sensor |
| 🟡 With limits | Touch ID (enrolling is moody), rear camera (video up to 720p, no flash), Safari (older JS support), Bluetooth (no sound), location and compass (Wi-Fi based) |
| ❌ Not yet | Cellular (Wi-Fi only device), starting without a computer |

Details and notes: [docs/PORT_J85M.md](docs/PORT_J85M.md).

## Credits

- [RosemGuy/Sundance](https://github.com/RosemGuy/Sundance): The 5s port and installer architecture
- [KiwiOnGit/Skeuse](https://github.com/KiwiOnGit/Skeuse): The original port, kernel patches, overlay and tools
- [Legacy iOS Kit](https://github.com/LukeZGD/Legacy-iOS-Kit) and bundled tool authors
- [Theos SDKs](https://github.com/theos/sdks) and [lvyufeng](https://github.com/lvyufeng)

No Apple files are included; scripts download them from Apple. GPL-2.0, like Skeuse and Sundance. Not affiliated with Apple.
