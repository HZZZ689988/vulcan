#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
MAIN_C = (ROOT / "Core/Src/main.c").read_text(encoding="utf-8", errors="replace")
APP_RTOS = (ROOT / "Core/Src/app_legacy_rtos.c").read_text(encoding="utf-8", errors="replace")

CHECKS = [
    (
        re.search(
            r"GPIO_InitStruct\.Pin\s*=\s*Trigger_KEY_Pin\s*;[\s\S]*?"
            r"GPIO_InitStruct\.Mode\s*=\s*GPIO_MODE_IT_FALLING\s*;[\s\S]*?"
            r"GPIO_InitStruct\.Pull\s*=\s*GPIO_PULLUP\s*;",
            MAIN_C,
        ),
        "Trigger_KEY uses active-low falling-edge EXTI with pull-up",
    ),
    (
        not re.search(r"GPIO_InitStruct\.Mode\s*=\s*GPIO_MODE_IT_RISING_FALLING\s*;", MAIN_C),
        "Trigger_KEY no longer fires on both press and release edges",
    ),
    (
        re.search(r"#define\s+APP_EMERGENCY_LAUNCH_MIN_PERIOD_MS\s+\d+U\b", APP_RTOS),
        "EmergencyLaunch has an application-level minimum repeat interval",
    ),
    (
        re.search(r"static\s+bool\s+s_emergency_launch_tick_valid\s*=", APP_RTOS),
        "EmergencyLaunch rate limiter tracks whether the last tick is valid",
    ),
    (
        re.search(r"static\s+bool\s+app_legacy_emergency_launch_rate_limited\s*\(\s*uint32_t\s+now_tick\s*\)", APP_RTOS),
        "EmergencyLaunch rate limiter helper exists",
    ),
    (
        re.search(
            r"app_legacy_emergency_launch_rate_limited\s*\(\s*now_tick\s*\)[\s\S]*?"
            r"dronecan_publish_emergency_launch\s*\(",
            APP_RTOS,
        ),
        "Trigger handler rate-limits before enqueueing EmergencyLaunch",
    ),
    (
        re.search(r"EmergencyLaunch skipped: tx backlog", APP_RTOS),
        "Trigger handler reports and skips enqueue when DroneCAN TX backlog is already high",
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

print("Trigger key EmergencyLaunch rate limit checks passed.")
