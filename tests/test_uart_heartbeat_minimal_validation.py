#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
MAIN_H = (ROOT / "Core/Inc/main.h").read_text(encoding="utf-8", errors="replace")
APP_RTOS = (ROOT / "Core/Src/app_legacy_rtos.c").read_text(encoding="utf-8", errors="replace")

CHECKS = [
    (
        re.search(r"#define\s+APP_UART_HEARTBEAT_ENABLE\s+1\b", MAIN_H),
        "UART heartbeat defaults to enabled",
    ),
    (
        re.search(r"#define\s+APP_UART_HEARTBEAT_PERIOD_MS\s+1000U\b", MAIN_H),
        "UART heartbeat period macro exists",
    ),
    (
        re.search(r"UART HB mode=%s tick=%lu", APP_RTOS),
        "heartbeat log format includes mode and tick",
    ),
    (
        re.search(r"static\s+void\s+app_legacy_log_uart_heartbeat\s*\(", APP_RTOS),
        "heartbeat helper exists",
    ),
    (
        re.search(r"static\s+const\s+char\s*\*\s*app_legacy_runtime_mode_name\s*\(", APP_RTOS),
        "runtime mode name helper exists",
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

print("UART heartbeat minimal validation checks passed.")
