#!/usr/bin/env python3
"""Pack stub.exe + DeadSectorMod.dll into single-file dist/DeadSectorMod.exe."""
import os, struct

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
stub_path = os.path.join(ROOT, "build", "stub.exe")
dll_path  = os.path.join(ROOT, "build", "DeadSectorMod.dll")
out_dir   = os.path.join(ROOT, "dist")
out_path  = os.path.join(out_dir, "DeadSectorMod.exe")
os.makedirs(out_dir, exist_ok=True)

stub = open(stub_path, "rb").read()
dll  = open(dll_path, "rb").read()
out  = stub + b"DEADSECTORMOD_PAYLOAD_v1" + struct.pack("<Q", len(dll)) + dll
open(out_path, "wb").write(out)
print(f"[pack] DeadSectorMod.dll={len(dll):,} B + stub={len(stub):,} B -> {out_path} ({len(out):,} B)")
