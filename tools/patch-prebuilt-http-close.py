#!/usr/bin/env python3
"""Apply patch 0021 to the tested VLC FEL armeabi-v7a prebuilt library.

Source builds use vlc/patches/0021-*.patch instead. This guarded adapter is
for reproducing the tested APK from the existing PoC library, not arbitrary
VLC versions. Only HTTP/1 close paths change; TLS verification is untouched.
"""
import argparse
import hashlib
from pathlib import Path

ORIGINAL_SHA256 = "ab50531e72f2fa6efbf1765258edaee6522fa76d2e9c2423b4a706739edef008"
# Eight inlined instances of h1conn.c fatal-close and destroy shutdown calls.
# The executable LOAD segment maps these virtual addresses at file offset 0.
SITES = (0x42e244, 0x42e2d8, 0x42e498, 0x42e5f0,
         0x42e638, 0x42e6dc, 0x42ea00, 0x42ea50)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("input", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    if args.input.resolve() == args.output.resolve():
        parser.error("Use a separate output file to preserve the original.")
    blob = bytearray(args.input.read_bytes())
    if hashlib.sha256(blob).hexdigest() != ORIGINAL_SHA256:
        parser.error("Unsupported libvlc.so hash; no output written.")
    for offset in SITES:
        if blob[offset:offset + 4] != bytes.fromhex("0110a0e3"):
            parser.error(f"Unexpected ARM instruction at {offset:#x}")
        # MOV r1,#1 -> MOV r1,#0: vlc_tls_Shutdown(tls, false).
        blob[offset:offset + 4] = bytes.fromhex("0010a0e3")
    args.output.write_bytes(blob)
    print(hashlib.sha256(blob).hexdigest())

if __name__ == "__main__":
    main()
