#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
PATH = ROOT / "Core/Inc/FreeRTOSConfig.h"
TEXT = PATH.read_text(encoding="utf-8", errors="replace")

EXPECTED = {
    "configUSE_PREEMPTION": "1",
    "configTICK_RATE_HZ": r"\(\s*\(\s*uint32_t\s*\)\s*1000\s*\)",
    "configSUPPORT_STATIC_ALLOCATION": "1",
    "configSUPPORT_DYNAMIC_ALLOCATION": "0",
    "configUSE_TIMERS": "0",
    "configCHECK_FOR_STACK_OVERFLOW": "2",
}

failed = []
for macro, expected in EXPECTED.items():
    if expected.isdigit():
        pattern = rf"#define\s+{macro}\s+{expected}\b"
    else:
        pattern = rf"#define\s+{macro}\s+{expected}"
    if re.search(pattern, TEXT) is None:
        failed.append(f"[FAIL] {macro} does not match expected value/pattern")
    else:
        print(f"[PASS] {macro}")

if failed:
    for line in failed:
        print(line)
    sys.exit(1)

print("FreeRTOSConfig static-allocation checks passed.")
