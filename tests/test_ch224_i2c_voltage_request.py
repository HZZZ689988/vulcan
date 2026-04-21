#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
MAIN_H = (ROOT / "Core/Inc/main.h").read_text(encoding="utf-8", errors="replace")
APP_RTOS = (ROOT / "Core/Src/app_legacy_rtos.c").read_text(encoding="utf-8", errors="replace")
CH224_H = ROOT / "Core/Inc/ch224_i2c.h"
CH224_C = ROOT / "Core/Src/ch224_i2c.c"
MAKEFILE = (ROOT / "Makefile").read_text(encoding="utf-8", errors="replace")
CH224_H_TEXT = CH224_H.read_text(encoding="utf-8", errors="replace") if CH224_H.exists() else ""
CH224_C_TEXT = CH224_C.read_text(encoding="utf-8", errors="replace") if CH224_C.exists() else ""

CHECKS = [
    (
        re.search(r"#define\s+APP_CH224_ENABLE\s+1\b", MAIN_H),
        "CH224 support defaults to enabled",
    ),
    (
        re.search(r"#define\s+APP_CH224_REQUEST_VOLTAGE_20V\s+4U\b", MAIN_H),
        "20V request code macro exists",
    ),
    (
        re.search(r"#define\s+APP_CH224_STATUS_PERIOD_MS\s+\d+U\b", MAIN_H),
        "CH224 status period macro exists",
    ),
    (
        CH224_H.exists(),
        "ch224_i2c.h exists",
    ),
    (
        CH224_C.exists(),
        "ch224_i2c.c exists",
    ),
    (
        re.search(r"\bbool\s+ch224_i2c_init\s*\(", CH224_H_TEXT),
        "CH224 init API declared",
    ),
    (
        re.search(r"\bbool\s+ch224_i2c_request_fixed_voltage\s*\(", CH224_H_TEXT),
        "CH224 fixed-voltage request API declared",
    ),
    (
        re.search(r"\bbool\s+ch224_i2c_read_snapshot\s*\(", CH224_H_TEXT),
        "CH224 snapshot read API declared",
    ),
    (
        re.search(r"0x22U", CH224_C_TEXT) and re.search(r"0x23U", CH224_C_TEXT),
        "CH224 probes both documented I2C addresses",
    ),
    (
        re.search(r"0x0AU", CH224_C_TEXT),
        "CH224 writes the voltage control register",
    ),
    (
        re.search(r"0x09U", CH224_C_TEXT) and re.search(r"0x50U", CH224_C_TEXT),
        "CH224 reads status and current registers",
    ),
    (
        re.search(r'#include\s+"ch224_i2c\.h"', APP_RTOS),
        "legacy RTOS app integrates the CH224 helper",
    ),
    (
        re.search(r"ch224_i2c_init\s*\(", APP_RTOS),
        "legacy RTOS app initializes the CH224 helper",
    ),
    (
        re.search(r"ch224_i2c_request_fixed_voltage\s*\(", APP_RTOS),
        "legacy RTOS app requests a fixed CH224 voltage",
    ),
    (
        re.search(r"ch224_i2c_read_snapshot\s*\(", APP_RTOS),
        "legacy RTOS app reads CH224 status for verification",
    ),
    (
        re.search(r"Core/Src/ch224_i2c\.c", MAKEFILE),
        "Makefile builds the CH224 helper source",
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

print("CH224 I2C voltage request checks passed.")
