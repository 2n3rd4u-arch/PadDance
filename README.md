# iOS 6 on the iPhone 5s

iOS 6.1.4 running natively on the iPhone 5s, a phone that shipped with iOS 7.

[Русская версия](README.ru.md) · [Status in detail](docs/STATUS.md) · [How the port works](docs/PORT.md) · [Manual steps](docs/MANUAL.md)

![Lock screen, home screen, Touch ID setup and Safari on the phone](docs/img/screens.webp)

This is a port of [Skeuse](https://github.com/KiwiOnGit/Skeuse) by KiwiOnGit, which runs the 32-bit iOS 6.1.4 on a patched 64-bit iOS 10.2.1 kernel. Skeuse did the hard part; here are the 5s port and an installer.

> [!WARNING]
> - **Installing erases the whole phone.** Going back means a full restore to the latest iOS 12.
> - **Tethered:** after every power-off the phone needs this computer to start.
> - **Only iPhone6,1** (A1453, A1533). Other models are refused.
> - **Weak security:** code signing checks are off and the keychain is only obfuscated. No real accounts or private data.
> - Tested on one phone. No warranty.

## Install

You need Linux on a 64-bit Intel or AMD computer, 30 GB of free space on a Linux file system, and a USB cable.

```sh
git clone https://github.com/RosemGuy/ios6-iphone5s
cd ios6-iphone5s
./ios6 check      # tells you which packages are missing
./ios6 setup      # downloads 5.7 GB from Apple and builds; no phone needed
./ios6 install    # ERASES THE PHONE, guides you through DFU mode
```

`setup` can be stopped and started again; finished steps are kept. `install` first reads the storage without writing, stops at anything unknown, and asks before it erases.

After every power-off:

```sh
./ios6 boot
```

Apps (32-bit, for iOS 6 or older, not encrypted by the App Store), with the phone running and connected:

```sh
./ios6 app APP.ipa
```

`./ios6` alone shows a menu.

## What works

| | |
| --- | --- |
| ✅ Works | display, touch, GPU, sound and microphone, Wi-Fi, app installs, hardware video decoding, front camera |
| 🟡 With limits | Touch ID (enrolling is moody), rear camera (video up to 720p, no flash), Safari (no YouTube or other sites with very new JavaScript), Bluetooth (no sound), cellular (outgoing calls ring at the other side, no sound in calls yet) |
| ❌ Not yet | incoming calls, SMS, location, starting without a computer |
| ❔ Not tested | mobile internet, motion sensors, games |

Numbers and details: [docs/STATUS.md](docs/STATUS.md). Touch ID and cellular need extra steps after the installation, with files Apple signs for your phone: [docs/PORT.md](docs/PORT.md).

## If something goes wrong

- **No DFU mode:** the screen must stay black. Try a USB-A port without a hub, and another cable.
- **"iBEC did not come up" or no SSH:** replug the cable, enter DFU mode again and repeat the command.
- **A setup step failed:** the reason is in `work/logs/`. Fix it and run `./ios6 setup` again.
- **Back to iOS 12:** restore with Finder, iTunes or [Legacy iOS Kit](https://github.com/LukeZGD/Legacy-iOS-Kit).

For an [issue](https://github.com/RosemGuy/ios6-iphone5s/issues), add the log, but remove your ECID, serial number and phone number first.

## Credits

- [KiwiOnGit/Skeuse](https://github.com/KiwiOnGit/Skeuse): the original port, kernel patches, overlay and tools
- [Legacy iOS Kit](https://github.com/LukeZGD/Legacy-iOS-Kit) and the authors of the tools it bundles
- [Theos SDKs](https://github.com/theos/sdks) and [L1ghtmann's iOS toolchain](https://github.com/L1ghtmann/llvm-project)
- 5s port by RosemaryDude, written with Claude Code

No Apple files are included; the scripts download them from Apple. GPL-2.0, like Skeuse. Not affiliated with Apple.
