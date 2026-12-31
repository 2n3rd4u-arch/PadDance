"""Pull single files out of remote IPSWs: fetch.py OUTDIR"""
import sys, os, re
from remotezip import RemoteZip
out=sys.argv[1]
SE="http://appldnld.apple.com/ios10.2.1/031-96769-20170112-61558B4E-D81D-11E6-9610-F301D55B5B9D/iPhoneSE_10.2.1_14D27_Restore.ipsw"
IPAD="http://appldnld.apple.com/ios10.2.1/031-96827-20170112-6158A946-D81D-11E6-AE88-FD01D55B5B9D/iPad_64bit_TouchID_10.2.1_14D27_Restore.ipsw"
for tag,url,pat in(("n69",SE,r"kernelcache\.release\.n69$"),
                   ("j85m",IPAD,r"(kernelcache\.release\.j85m$|DeviceTree\.j85map|iBSS\.j85m|iBEC\.j85m|BuildManifest)")):
    with RemoteZip(url) as z:
        for i in z.infolist():
            if tag=="n51" and re.search(r"kernelcache|DeviceTree|iB[SE][SC]|\.dmg$",i.filename): print(tag,i.file_size,i.filename)
            if re.search(pat,i.filename):
                p=os.path.join(out,tag+"_"+os.path.basename(i.filename))
                open(p,"wb").write(z.read(i)); print("saved",p,i.file_size)
