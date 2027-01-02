# Status in detail (PadDance / iPad mini 3 Wi-Fi, j85m)

Measured on iPad mini 3 Wi-Fi (`iPad4,7`).

| Part | State |
| --- | --- |
| Boot from flash, tethered | works |
| Display | works, correct native iPad geometry and resolution via iPad 6.1.3 SpringBoard transplant |
| Screen rotation | works only with software compositing (clean but slow; verified on hardware). With GPU compositing the portrait surface is drawn unrotated into landscape (bottom/dock splits, black strip) and backboardd logs CoreAnimation rendering error 502 (GL_INVALID_OPERATION). Root cause narrowed on hardware 2027-01-02: glGenerateMipmap returns 0x502 on NPOT 1536x2048 textures in the A7 AGX driver via iOS 6 GLEngine; tiling/ca_flush/detached/max-texture toggles and SB-side software rendering do not fix it. GPU remains the default for speed |
| 32-bit programs with 4K pages | works |
| Audio | works, microphone too |
| Processor speed | full 1.3 GHz when needed (`device/a5s_clock.c`) |
| Wi-Fi | works, also after a reboot; a small daemon asks for an address when a joined network gave none |
| Bluetooth | Wi-Fi only model / not fully configured yet |
| Touch | works; dying after a screen lock is fixed (`libA5sTouch.dylib`) |
| Location | partly: over Wi-Fi only |
| GPU acceleration | works: Apple's native A7 OpenGL ES 2.0 driver (`device/`) |
| Installing IPAs | works over USB: `./install-ipa.sh APP.ipa` (32-bit, iOS 6 or older) |
| System updates | turned off |
| Camera | not yet (j85m H6ISP sensor tables pending) |
| Touch ID | not yet (SEP firmware setup per chip) |
| Safari | iOS 10's WebKit via Skeuse engine + TLS / touch / color profiles fixes |
| Video decoding | works in hardware on A7 decoder |
| Motion sensors | accelerometer, gyroscope and magnetometer give iOS 6 apps data via M7 oscar firmware (`CoreMotionOscarFirmware.image`) |
| Compass | `locationd` gives headings |
| Light sensor | works (automatic brightness) |
| Proximity sensor | works |
