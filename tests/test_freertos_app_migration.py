#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]

MAIN_H = (ROOT / "Core/Inc/main.h").read_text(encoding="utf-8", errors="replace")
MAIN_C = (ROOT / "Core/Src/main.c").read_text(encoding="utf-8", errors="replace")
FREERTOS_C = (ROOT / "Core/Src/freertos.c").read_text(encoding="utf-8", errors="replace")
APP_RTOS = ROOT / "Core/Src/app_legacy_rtos.c"
APP_RTOS_TEXT = APP_RTOS.read_text(encoding="utf-8", errors="replace") if APP_RTOS.exists() else ""

CHECKS = [
    (re.search(r"#define\s+APP_ENABLE_LEGACY_STACK\s+1\b", MAIN_H), "APP_ENABLE_LEGACY_STACK enabled"),
    (re.search(r'#include\s+"app_freertos\.h"', MAIN_C), "main.c includes app_freertos.h"),
    (re.search(r"\bMX_FREERTOS_Init\s*\(\s*\)\s*;", MAIN_C), "main.c initializes FreeRTOS via MX_FREERTOS_Init"),
    (re.search(r"\bosThreadNew\s*\(\s*app_legacy_rtos_task\s*,", FREERTOS_C), "freertos.c creates the legacy RTOS task"),
    (APP_RTOS.exists(), "app_legacy_rtos.c exists"),
    (re.search(r"\bvoid\s+app_legacy_rtos_task\s*\(", APP_RTOS_TEXT), "legacy RTOS task entry exists"),
    (re.search(r"\bHAL_CAN_RxFifo0MsgPendingCallback\s*\(", APP_RTOS_TEXT), "CAN RX callback is routed into the RTOS app"),
    (re.search(r"\bHAL_GPIO_EXTI_Callback\s*\(", APP_RTOS_TEXT), "GPIO EXTI callback is routed into the RTOS app"),
    (re.search(r"\bdronecan_process_rx\s*\(", APP_RTOS_TEXT), "legacy task still processes DroneCAN RX"),
    (re.search(r"\bdronecan_periodic_1ms\s*\(", APP_RTOS_TEXT), "legacy task still runs DroneCAN periodic work"),
]

failed = [desc for ok, desc in CHECKS if not ok]
for ok, desc in CHECKS:
    if ok:
        print(f"[PASS] {desc}")

if failed:
    for desc in failed:
        print(f"[FAIL] Missing {desc}")
    sys.exit(1)

print("FreeRTOS app migration checks passed.")
