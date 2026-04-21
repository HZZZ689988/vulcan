#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
MAIN_H = (ROOT / "Core/Inc/main.h").read_text(encoding="utf-8", errors="replace")
MAIN_C = (ROOT / "Core/Src/main.c").read_text(encoding="utf-8", errors="replace")

CHECKS = [
    (
        re.search(r"#define\s+APP_BOOT_PROOF_ENABLE\s+1\b", MAIN_H),
        "boot proof feature defaults to enabled",
    ),
    (
        re.search(r"#define\s+APP_BOOT_PROOF_HOLD_MS\s+\d+U\b", MAIN_H),
        "boot proof hold time macro exists",
    ),
    (
        re.search(r"#define\s+APP_BOOT_PROOF_UART_BAUD\s+\d+U\b", MAIN_H),
        "boot proof UART baud macro exists",
    ),
    (
        re.search(r"#define\s+APP_BOOT_PROOF_TAG\s+\"[^\"]+\"", MAIN_H),
        "boot proof tag macro exists",
    ),
    (
        re.search(
            r"HAL_Init\s*\(\s*\)\s*;\s*[\s\S]*?\bapp_boot_proof_run_early\s*\(\s*\)\s*;\s*[\s\S]*?SystemClock_Config\s*\(\s*\)\s*;",
            MAIN_C,
        ),
        "boot proof runs before SystemClock_Config",
    ),
    (
        re.search(r"static\s+void\s+app_boot_proof_run_early\s*\(", MAIN_C),
        "early boot proof helper exists",
    ),
    (
        re.search(r"static\s+void\s+app_boot_proof_error_loop\s*\(", MAIN_C),
        "error feedback helper exists",
    ),
    (
        re.search(r"APP_BOOT_PROOF_TAG", MAIN_C),
        "boot proof UART output uses the configured tag",
    ),
    (
        re.search(r"Error_Handler\s*\(\s*void\s*\)[\s\S]*?app_boot_proof_error_loop\s*\(\s*\)\s*;", MAIN_C),
        "Error_Handler routes into visible boot proof loop",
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

print("Boot proof feedback checks passed.")
