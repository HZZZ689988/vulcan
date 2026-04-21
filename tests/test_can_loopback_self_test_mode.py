#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
MAIN_H = (ROOT / "Core/Inc/main.h").read_text(encoding="utf-8", errors="replace")
MAIN_C = (ROOT / "Core/Src/main.c").read_text(encoding="utf-8", errors="replace")
APP_RTOS = (ROOT / "Core/Src/app_legacy_rtos.c").read_text(encoding="utf-8", errors="replace")

CHECKS = [
    (
        re.search(r"#define\s+APP_CAN_RUNTIME_MODE_DRONECAN\s+0U\b", MAIN_H),
        "dronecan runtime mode macro exists",
    ),
    (
        re.search(r"#define\s+APP_CAN_RUNTIME_MODE_LOOPBACK_SELF_TEST\s+1U\b", MAIN_H),
        "loopback self-test runtime mode macro exists",
    ),
    (
        re.search(r"#define\s+APP_CAN_RUNTIME_MODE\s+APP_CAN_RUNTIME_MODE_LOOPBACK_SELF_TEST\b", MAIN_H),
        "default runtime mode is loopback self-test for debug builds",
    ),
    (
        re.search(
            r"#if\s*\(\s*APP_CAN_RUNTIME_MODE\s*==\s*APP_CAN_RUNTIME_MODE_LOOPBACK_SELF_TEST\s*\)[\s\S]*?"
            r"hcan\.Init\.Mode\s*=\s*CAN_MODE_LOOPBACK\s*;[\s\S]*?"
            r"#else[\s\S]*?"
            r"hcan\.Init\.Mode\s*=\s*CAN_MODE_NORMAL\s*;[\s\S]*?"
            r"#endif",
            MAIN_C,
        ),
        "main.c selects loopback CAN mode for self-test builds",
    ),
    (
        re.search(r"Loopback self-test mode", APP_RTOS),
        "RTOS app logs self-test mode entry",
    ),
    (
        re.search(r"CAN self-test RX:", APP_RTOS),
        "RTOS app prints raw self-test RX frames",
    ),
    (
        re.search(r"can_send_frame\s*\(", APP_RTOS),
        "RTOS app sends frames in self-test mode",
    ),
    (
        re.search(
            r"APP_CAN_RUNTIME_MODE\s*==\s*APP_CAN_RUNTIME_MODE_LOOPBACK_SELF_TEST",
            APP_RTOS,
        ),
        "RTOS app branches on runtime mode",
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

print("CAN loopback self-test mode checks passed.")
