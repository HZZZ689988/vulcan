#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "Core/Src/aircraft_presence.c").read_text(encoding="utf-8", errors="replace")

CHECKS = [
    (
        re.search(r"#define\s+AIRCRAFT_PRESENCE_DET1_THRESHOLD_MV\s+1400U\b", SOURCE),
        "DET1 midpoint threshold is 1400mV",
    ),
    (
        re.search(r"#define\s+AIRCRAFT_PRESENCE_DET2_THRESHOLD_MV\s+920U\b", SOURCE),
        "DET2 midpoint threshold is 920mV",
    ),
    (
        re.search(r"ADC_CHANNEL_1", SOURCE),
        "RK_DET_1 ADC channel is referenced",
    ),
    (
        re.search(r"ADC_CHANNEL_8", SOURCE),
        "RK_DET_2 ADC channel is referenced",
    ),
    (
        re.search(r"HAL_ADC_ConfigChannel", SOURCE),
        "ADC channel switching uses HAL_ADC_ConfigChannel",
    ),
    (
        re.search(r"HAL_ADC_Start", SOURCE),
        "ADC conversion starts through HAL_ADC_Start",
    ),
    (
        re.search(r"HAL_ADC_PollForConversion", SOURCE),
        "ADC conversion waits through HAL_ADC_PollForConversion",
    ),
    (
        re.search(r"HAL_ADC_GetValue", SOURCE),
        "ADC raw value is read through HAL_ADC_GetValue",
    ),
    (
        re.search(r"static\s+bool\s+aircraft_presence_read_channel_mv\s*\(", SOURCE),
        "per-channel ADC helper exists",
    ),
    (
        re.search(r"static\s+aircraft_presence_state_t\s+aircraft_presence_classify_sample\s*\(", SOURCE),
        "classification helper exists",
    ),
    (
        re.search(r"if\s*\(\s*\(sample->det1_mv\s*<\s*AIRCRAFT_PRESENCE_DET1_THRESHOLD_MV\)\s*&&\s*\(sample->det2_mv\s*>\s*AIRCRAFT_PRESENCE_DET2_THRESHOLD_MV\)\s*\)", SOURCE),
        "present rule is implemented",
    ),
    (
        re.search(r"if\s*\(\s*\(sample->det1_mv\s*>\s*AIRCRAFT_PRESENCE_DET1_THRESHOLD_MV\)\s*&&\s*\(sample->det2_mv\s*<\s*AIRCRAFT_PRESENCE_DET2_THRESHOLD_MV\)\s*\)", SOURCE),
        "absent rule is implemented",
    ),
    (
        re.search(r"s_aircraft_presence_last_sample_valid\s*=\s*true\s*;", SOURCE),
        "last-sample cache is updated on successful sampling",
    ),
]

failed = [desc for ok, desc in CHECKS if ok is None]
for ok, desc in CHECKS:
    if ok is not None:
        print(f"[PASS] {desc}")

if failed:
    for desc in failed:
        print(f"[FAIL] Missing {desc}")
    sys.exit(1)

print("Aircraft presence ADC logic checks passed.")
