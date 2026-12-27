# Status in detail

Measured on one iPhone6,1.

| Part | State |
| --- | --- |
| Boot from flash, tethered | works |
| Display | works, correct colours at 640x1136 |
| 32-bit programs with 4K pages | works |
| Audio | works, microphone too |
| Processor speed | full 1.3 GHz when needed. Before `device/a5s_clock.c` it stayed near 300 MHz whenever something moved on the screen |
| Wi-Fi | works, also after a reboot; a small daemon asks for an address when a joined network gave none |
| Bluetooth | works, no sound over Bluetooth yet |
| Touch | works; dying after a screen lock is fixed (the fix is loaded when `backboardd` starts), long use not tested |
| Location | not working, turned off |
| GPU acceleration | works: the screen and OpenGL ES 2.0 run on Apple's native A7 driver (`device/`); games not tested |
| Installing IPAs | works over USB: `./install-ipa.sh APP.ipa` (32-bit, iOS 6 or older, not App Store encrypted) |
| System updates | turned off, so that iOS 6 does not offer or load iOS 12 |
| Camera | front works (preview and photos); rear takes 8 MP frames and focuses, records 720p at 24 pictures/s with sound; no flash or torch |
| Touch ID | works: a finger can be enrolled and unlocks the phone (few tries so far); fingers survive a reboot. Enrolling is moody: it needs sharp pictures (clean button, clean finger) |
| Safari | iOS 10's WebKit draws the pages (Skeuse). Google, Wikipedia and GitHub open, scroll and follow links; sites that need newer JavaScript stay blank, YouTube among them (`Unexpected token '.'`) |
| Video decoding | works in hardware: H.264 on the A7's own decoder, 1080p at about 97 pictures/s (12.8 in software), output identical to ffmpeg's; MPEG-4 at 720p 91 pictures/s |
| Video encoding | hardware H.264: 720p at 74 pictures/s, 48 dB at 8 Mbit/s. **1080p hangs the phone**, cause not known, so anything above 720p is refused; Camera records 720p video with the rear camera |
| Cellular | partly: the modem starts by itself, reads the SIM and stays registered (watched for 5 minutes; in an earlier run it fell to "emergency calls only"). Outgoing calls ring at the other side and the phone sees them end (`device/calls`); this needs a phone activated by Apple. Sound in calls, incoming calls and SMS do not work properly yet; mobile internet not tested |
| Motion sensors | accelerometer, gyroscope and magnetometer give iOS 6 apps data (CoreMotion). In tests the M7 coprocessor crashed twice while sensors were being switched off; `a5s_oscar` starts it again within seconds, an app that was running may need a restart. The Compass app needs location, which is off; iOS 6 has no step counter. Known: `backboardd` crashed three times (the interface restarts) right after `probe/sensors.m` had asked every HID service for its properties; the cause is not known, about 200 further program starts did not repeat it |
| Light sensor | works: iOS 6's automatic brightness gets values from 0 (covered) to over 1600 (flashlight) |
| Proximity sensor | works: near and far were reported on every try with a hand. Not tried in a call |
