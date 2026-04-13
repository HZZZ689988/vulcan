#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
PATH = ROOT / "Core/Inc/app_types.h"
TEXT = PATH.read_text(encoding="utf-8", errors="replace")

CHECKS = [
    (r"typedef\s+struct\s*\{[\s\S]*\}\s*app_event_t\s*;", "app_event_t definition"),
    (r"typedef\s+enum\s*\{[\s\S]*RK_CTRL_REQ_POWERKEY_PULSE[\s\S]*RK_CTRL_REQ_RESET_PULSE[\s\S]*RK_CTRL_REQ_WAKE_PULSE[\s\S]*\}\s*rk_ctrl_request_t\s*;", "rk_ctrl_request_t values"),
    (r"typedef\s+struct\s*\{[\s\S]*battery_voltage[\s\S]*latitude[\s\S]*longitude[\s\S]*roll[\s\S]*pitch[\s\S]*yaw[\s\S]*\}\s*telemetry_snapshot_t\s*;", "telemetry_snapshot_t fields"),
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

print("App types contract checks passed.")
