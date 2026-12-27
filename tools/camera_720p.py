"""camera_720p.py IN OUT: AVCaptureSession.plist that records at 720p: the encoder hangs the phone at 1080p (device/a5s_video.c).
The sensor stays in its 1080p mode, so the view is as wide as before. Its "2 cores, 2 slices" was never tried on the A7: the encoder chooses."""
import plistlib, sys
def fix(data):
    p = plistlib.loads(data); hi = p["AVCaptureDevices"][0]["AVCaptureSessionPresetHigh"]
    hi["LiveSourceOptions"]["Capture"].update(Width=1280, Height=720); hi["VideoCompressionProperties"]["AverageBitRate"] = 10500000
    for dev in p["AVCaptureDevices"]:
        for v in dev.values():
            if isinstance(v, dict):
                for k in ("NumberOfParallelCores", "NumberOfSlices"): v.get("VideoCompressionProperties", {}).pop(k, None)
    return plistlib.dumps(p, sort_keys=False)
if __name__ == "__main__": open(sys.argv[2], "wb").write(fix(open(sys.argv[1], "rb").read()))
