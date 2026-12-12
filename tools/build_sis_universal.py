#!/usr/bin/env python3
"""Build universal native Symbian C++ SISX for S60 3rd Edition 9.1/9.2/9.3.

Payload: cs16e52.exe + cs16e52.rsc + cs16e52_reg.rsc + data/cs16/*.
No Java .jar/.jad wrapper is embedded.

Targets:
    0x101F7961  S60 3rd Edition       Symbian 9.1
    0x102032BE  S60 3rd Edition FP1   Symbian 9.2
    0x102752AE  S60 3rd Edition FP2   Symbian 9.3

For real Symbian 9.1/9.2 support the exe must be built with the S60 3rd MR/FP1
SDK for ARMv5/GCCE.  Callers can pass explicit payloads; otherwise common SDK
locations are searched, FP1 first.
"""
import argparse
import glob
import os
import sys

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__))) + os.sep
sys.path.insert(0, HERE + "tools")
import mksis  # noqa: E402

APP_UID = 0xA0003C51
NAME = "CS 1.6 E52 Universal"
VENDOR = "E52 Edition"
VERSION = (1, 4, 0)
DEFAULT_OUT = HERE + "build/CS16_E52_UNIVERSAL.sisx"

TARGETS = (
    (0x101F7961, "S60 3rd"),       # Symbian 9.1: N73, N93
    (0x102032BE, "S60 3rd FP1"),   # Symbian 9.2: N95, N95 8GB, N82, N81, 6120c, 5320
    (0x102752AE, "S60 3rd FP2"),   # Symbian 9.3: E52, E72, C5
)

EXE_TARGET = "!:\\sys\\bin\\cs16e52.exe"
RSC_TARGET = "!:\\resource\\apps\\cs16e52.rsc"
REG_TARGET = "!:\\private\\10003a3f\\import\\apps\\cs16e52_reg.rsc"
DATA_TARGET = "!:\\data\\cs16\\"


def read(path):
    with open(path, "rb") as handle:
        return handle.read()


def norm(path):
    return os.path.normpath(os.path.expandvars(os.path.expanduser(path)))


def first_existing(paths, label):
    checked = []
    for path in paths:
        if not path:
            continue
        p = norm(path)
        checked.append(p)
        if os.path.isfile(p):
            return p
    raise SystemExit("missing %s\nChecked:\n  %s" % (label, "\n  ".join(checked) if checked else "(no candidates)"))


def sdk_roots():
    roots = [
        r"C:\S60\devices\S60_3rd_FP1",
        r"C:\S60\devices\S60_3rd_FP1_SDK",
        r"C:\S60\devices\S60_3rd_FP1_SDK_v1.0",
        r"C:\S60\devices\S60_3rd_FP1_SDK_v1.1",
        r"C:\Symbian\9.2\S60_3rd_FP1",
        r"C:\Symbian\9.1\S60_3rd",
        r"C:\S60\devices\S60_3rd_FP2_SDK_v1.1",
        r"C:\S60\devices\S60_3rd_FP2_SDK",
    ]
    roots.extend(glob.glob(r"C:\S60\devices\*FP1*"))
    roots.extend(glob.glob(r"C:\S60\devices\*FP2*"))
    roots.extend(glob.glob(r"C:\Symbian\*\S60*FP1*"))
    roots.extend(glob.glob(r"C:\Symbian\*\S60*FP2*"))
    epocroot = os.environ.get("EPOCROOT")
    if epocroot:
        p = norm(epocroot).rstrip("\\/")
        if p.lower().endswith("epoc32"):
            p = p[:-len("epoc32")].rstrip("\\/")
        roots.insert(0, p)
    return roots


def epoc32_path(root):
    p = norm(root)
    if os.path.basename(p).lower() == "epoc32":
        return p
    if os.path.isdir(os.path.join(p, "epoc32")):
        return os.path.join(p, "epoc32")
    if os.path.isdir(os.path.join(p, "Epoc32")):
        return os.path.join(p, "Epoc32")
    return os.path.join(p, "epoc32")


def epoc32_candidates(rel):
    return [os.path.join(epoc32_path(root), rel) for root in sdk_roots() if root]


def exe_candidates():
    rel = os.path.join("release", "gcce", "urel", "cs16e52.exe")
    fp1 = []
    rest = []
    for path in epoc32_candidates(rel):
        if "FP1" in path or "S60_3rd_FP1" in path:
            fp1.append(path)
        else:
            rest.append(path)
    rest.append(HERE + os.path.join("build", "symbian", "cs16e52.exe"))
    return fp1 + rest


def data_dir_candidates():
    return [
        os.environ.get("CS16_SYMBIAN_DATA"),
        HERE + os.path.join("build", "symbian", "data", "cs16"),
        r"C:\CS16_NOKIA_SRC\build\symbian\data\cs16",
    ]


def choose_data_dir(explicit):
    if explicit:
        p = norm(explicit)
        if not os.path.isdir(p):
            raise SystemExit("no such data directory: " + p)
        return p
    checked = []
    for base in data_dir_candidates():
        if not base:
            continue
        p = norm(base)
        checked.append(p)
        if os.path.isdir(p):
            return p
    raise SystemExit("missing native Symbian data/cs16 directory. Checked:\n  " + "\n  ".join(checked))


def resource_candidates(which):
    if which == "app":
        rel = os.path.join("data", "z", "resource", "apps", "cs16e52.rsc")
    elif which == "reg":
        rel = os.path.join("data", "z", "private", "10003a3f", "apps", "cs16e52_reg.rsc")
    else:
        raise ValueError(which)
    return epoc32_candidates(rel)


def collect_data_files(chosen):
    files = []
    for base, _dirs, names in os.walk(chosen):
        for name in sorted(names):
            src = os.path.join(base, name)
            rel = os.path.relpath(src, chosen).replace(os.sep, "/")
            target = DATA_TARGET + rel.replace("/", "\\")
            files.append((read(src), target, "", mksis.EOpInstall, 0))
    if not files:
        raise SystemExit("native Symbian data directory has no files: " + chosen)
    return files


def parse_args(argv):
    p = argparse.ArgumentParser(description="Package universal native Symbian C++ CS16_E52 SISX")
    p.add_argument("--exe", help="FP1/FP2 cs16e52.exe built for Symbian; default discovers FP1 first")
    p.add_argument("--app-rsc", help="cs16e52.rsc")
    p.add_argument("--reg-rsc", help="cs16e52_reg.rsc")
    p.add_argument("--data-dir", help="data/cs16 directory")
    p.add_argument("--out", default=DEFAULT_OUT)
    return p.parse_args(argv)


def main(argv=None):
    args = parse_args(argv if argv is not None else sys.argv[1:])

    exe_src = first_existing([args.exe] if args.exe else exe_candidates(), "native Symbian exe (cs16e52.exe)")
    app_rsc_src = first_existing([args.app_rsc] if args.app_rsc else resource_candidates("app"), "cs16e52.rsc")
    reg_rsc_src = first_existing([args.reg_rsc] if args.reg_rsc else resource_candidates("reg"), "cs16e52_reg.rsc")
    data_dir = choose_data_dir(args.data_dir)
    data_files = collect_data_files(data_dir)

    files = [
        (read(exe_src), EXE_TARGET, "", mksis.EOpInstall, 0),
        (read(app_rsc_src), RSC_TARGET, "", mksis.EOpInstall, 0),
        (read(reg_rsc_src), REG_TARGET, "", mksis.EOpInstall, 0),
    ] + data_files

    print("native exe:", exe_src)
    print("app resource:", app_rsc_src)
    print("registration resource:", reg_rsc_src)
    print("data resources:", data_dir, len(data_files))
    print("total payload files:", len(files))
    print("targets:", ", ".join("0x%08X" % uid for uid, _name in TARGETS))

    out = norm(args.out)
    os.makedirs(os.path.dirname(out), exist_ok=True)
    n = mksis.build(
        out,
        APP_UID,
        NAME,
        VENDOR,
        VERSION,
        files,
        HERE + "cert/cs16e52_key.pem",
        HERE + "cert/cs16e52_cert.pem",
        targets=TARGETS,
    )
    print("universal native sisx bytes", n)
    print(mksis.verify(out, HERE + "cert/cs16e52_cert.pem"))


if __name__ == "__main__":
    main()
