#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
FREERTOS_C = (ROOT / "Core/Src/freertos.c").read_text(encoding="utf-8", errors="replace")

CHECKS = [
    (
        re.search(r"static\s+osThreadId_t\s+legacyAppTaskHandle\s*;", FREERTOS_C),
        "legacyAppTaskHandle declaration exists",
    ),
    (
        re.search(r"static\s+const\s+osThreadAttr_t\s+legacyAppTask_attributes\s*=\s*\{", FREERTOS_C),
        "legacyAppTask_attributes declaration exists",
    ),
]

failed = [desc for ok, desc in CHECKS if not ok]
for ok, desc in CHECKS:
    if ok:
        print(f"[PASS] {desc}")

if failed:
    for desc in failed:
        print(f"[FAIL] Missing {desc}")
    sys.exit(1)

print("FreeRTOS task symbol checks passed.")
