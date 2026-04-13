#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
HDR = ROOT / "Core/Inc/rk_ctrl.h"
SRC = ROOT / "Core/Src/rk_ctrl.c"

hdr = HDR.read_text(encoding="utf-8", errors="replace")
src = SRC.read_text(encoding="utf-8", errors="replace")

checks = [
    (re.search(r"bool\s+rk_ctrl_submit\s*\(\s*rk_ctrl_request_t\s+req\s*\)\s*;", hdr), "rk_ctrl_submit declaration"),
    (re.search(r"bool\s+rk_ctrl_try_fetch\s*\(\s*rk_ctrl_request_t\s*\*\s*out_req\s*\)\s*;", hdr), "rk_ctrl_try_fetch declaration"),
    (re.search(r"bool\s+rk_ctrl_submit\s*\(\s*rk_ctrl_request_t\s+req\s*\)", src), "rk_ctrl_submit definition"),
    (re.search(r"bool\s+rk_ctrl_try_fetch\s*\(\s*rk_ctrl_request_t\s*\*\s*out_req\s*\)", src), "rk_ctrl_try_fetch definition"),
]

failed = [desc for ok, desc in checks if ok is None]
for ok, desc in checks:
    if ok is not None:
        print(f"[PASS] {desc}")

if failed:
    for desc in failed:
        print(f"[FAIL] Missing {desc}")
    sys.exit(1)

print("RK control API checks passed.")
