#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
MAIN_C = (ROOT / "Core/Src/main.c").read_text(encoding="utf-8", errors="replace")

CHECKS = [
    (
        re.search(
            r"HAL_GPIO_WritePin\s*\(\s*GPIOC\s*,\s*Gauge_sta1_Pin\|Gauge_sta4_Pin\|RK_rst_Pin\s*,\s*GPIO_PIN_RESET\s*\)\s*;",
            MAIN_C,
        ),
        "GPIOC reset default excludes RK board supply pins",
    ),
    (
        re.search(
            r"HAL_GPIO_WritePin\s*\(\s*GPIOC\s*,\s*Gauge_sta2_Pin\s*\|\s*Gauge_sta3_Pin\s*\|\s*Vsys_CTRL_Pin\s*\|\s*P5V_PHE_CTRL_Pin\s*\|\s*RK3562_ON_OFF_Pin\s*,\s*GPIO_PIN_SET\s*\)\s*;",
            MAIN_C,
        ),
        "GPIOC set default includes Vsys_CTRL_Pin and RK3562_ON_OFF_Pin",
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

print("RK board power boot default checks passed.")
