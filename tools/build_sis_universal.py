import os
import sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + os.sep
sys.path.insert(0, HERE + "tools")
import mksis

jar = open(HERE + "build/CS16_E52.jar", "rb").read()
jad = open(HERE + "build/CS16_E52.jad", "rb").read()
d = "c:\\data\\cs16e52\\"
out = HERE + "build/CS16_E52_UNIVERSAL.sisx"
n = mksis.build(
    out, 0xA000E52D, "CS 1.6 E52", "E52 Edition", (1, 4, 0),
    [(jar, d + "CS16_E52.jar", "", mksis.EOpInstall, 0),
     (jad, d + "CS16_E52.jad", "text/vnd.sun.j2me.app-descriptor", mksis.EOpRun,
      mksis.RunInstall | mksis.RunByMime)],
    HERE + "cert/cs16e52_key.pem", HERE + "cert/cs16e52_cert.pem",
    targets=((0x102032BE, "S60 3rd FP1"), (0x102752AE, "S60 3rd FP2")),
)
print("universal sisx bytes", n)
print(mksis.verify(out, HERE + "cert/cs16e52_cert.pem"))
