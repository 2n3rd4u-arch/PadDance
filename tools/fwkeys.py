#!/usr/bin/env python3
"""fwkeys.py BUILD IMAGE...: prints "IMAGE IVKEY" for the 5s (n51), from the public key list Legacy iOS Kit uses. No keys are kept in this repository.
PRODUCT=iPad4,7 selects another device in that list (default iPhone6,1)."""
import json, os, sys, urllib.request, ssl
U = "https://raw.githubusercontent.com/LukeZGD/Legacy-iOS-Kit-Keys/033cbc09511de587e1ea4255e26662be543cbb51/" + os.environ.get("PRODUCT", "iPhone6,1") + "/%s/index.html"
build, *images = sys.argv[1:]
ctx = ssl._create_unverified_context()
keys = json.load(urllib.request.urlopen(U % build, timeout=30, context=ctx))["keys"]
for i in images:
    k = [k["iv"] + k["key"] for k in keys if k["image"] == i and "n53" not in k["filename"]]
    if not k or len(k[0]) != 96: sys.exit(f"no key for {i} in {build}")
    print(i, k[0])
