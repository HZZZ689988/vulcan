#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
PATH = ROOT / "Core/Src/freertos_port_hooks.c"
TEXT = PATH.read_text(encoding="utf-8", errors="replace")

CHECKS = [
    (r"#if\s*\(configSUPPORT_STATIC_ALLOCATION\s*==\s*1\)", "static allocation guard"),
    (r"void\s+vApplicationGetIdleTaskMemory\s*\(", "vApplicationGetIdleTaskMemory symbol"),
    (r"StaticTask_t\s+\*\*ppxIdleTaskTCBBuffer", "idle TCB argument"),
    (r"StackType_t\s+\*\*ppxIdleTaskStackBuffer", "idle stack argument"),
]

failed = []
for pattern, desc in CHECKS:
    if re.search(pattern, TEXT) is None:
        failed.append(desc)
    else:
        print(f"[PASS] {desc}")

if failed:
    for desc in failed:
        print(f"[FAIL] Missing {desc}")
    sys.exit(1)

print("FreeRTOS idle hook checks passed.")
