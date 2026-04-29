#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]


def read_text(path: pathlib.Path) -> str:
    if not path.exists():
        return ""
    return path.read_text(encoding="utf-8", errors="replace")


APP_TYPES = read_text(ROOT / "Core/Inc/app_types.h")
HEADER = read_text(ROOT / "Core/Inc/aircraft_presence.h")
SOURCE = read_text(ROOT / "Core/Src/aircraft_presence.c")
MAKEFILE = read_text(ROOT / "Makefile")

CHECKS = [
    (
        re.search(r"typedef\s+struct\s*\{[\s\S]*det1_raw[\s\S]*det2_raw[\s\S]*det1_mv[\s\S]*det2_mv[\s\S]*\}\s*aircraft_presence_sample_t\s*;", APP_TYPES),
        "aircraft_presence_sample_t fields exist",
    ),
    (
        re.search(r"typedef\s+enum\s*\{[\s\S]*AIRCRAFT_PRESENCE_UNKNOWN[\s\S]*AIRCRAFT_PRESENCE_ABSENT[\s\S]*AIRCRAFT_PRESENCE_PRESENT[\s\S]*\}\s*aircraft_presence_state_t\s*;", APP_TYPES),
        "aircraft_presence_state_t values exist",
    ),
    (
        re.search(r"bool\s+aircraft_presence_sample\s*\(\s*aircraft_presence_sample_t\s*\*\s*out_sample\s*\)\s*;", HEADER),
        "aircraft_presence_sample declaration exists",
    ),
    (
        re.search(r"aircraft_presence_state_t\s+aircraft_presence_update\s*\(\s*const\s+aircraft_presence_sample_t\s*\*\s*sample\s*\)\s*;", HEADER),
        "aircraft_presence_update declaration exists",
    ),
    (
        re.search(r"aircraft_presence_state_t\s+aircraft_presence_get_state\s*\(\s*void\s*\)\s*;", HEADER),
        "aircraft_presence_get_state declaration exists",
    ),
    (
        re.search(r"bool\s+aircraft_presence_get_last_sample\s*\(\s*aircraft_presence_sample_t\s*\*\s*out_sample\s*\)\s*;", HEADER),
        "aircraft_presence_get_last_sample declaration exists",
    ),
    (
        re.search(r"void\s+aircraft_presence_reset\s*\(\s*void\s*\)\s*;", HEADER),
        "aircraft_presence_reset declaration exists",
    ),
    (
        re.search(r"bool\s+aircraft_presence_is_uncertain_sample\s*\(\s*const\s+aircraft_presence_sample_t\s*\*\s*sample\s*\)\s*;", HEADER),
        "aircraft_presence_is_uncertain_sample declaration exists",
    ),
    (
        re.search(r"typedef\s+enum\s*\{[\s\S]*AIRCRAFT_PRESENCE_ADC_STAGE_IDLE[\s\S]*AIRCRAFT_PRESENCE_ADC_STAGE_ERROR[\s\S]*\}\s*aircraft_presence_adc_stage_t\s*;", APP_TYPES),
        "aircraft_presence_adc_stage_t exposes ADC progress stages",
    ),
    (
        re.search(r"typedef\s+struct\s*\{[\s\S]*stage[\s\S]*channel[\s\S]*hal_status[\s\S]*hal_error[\s\S]*adc_state[\s\S]*tick_ms[\s\S]*\}\s*aircraft_presence_adc_diag_t\s*;", APP_TYPES),
        "aircraft_presence_adc_diag_t exposes last ADC diagnostic fields",
    ),
    (
        re.search(r"void\s+aircraft_presence_set_diagnostic_logging\s*\(\s*bool\s+enabled\s*\)\s*;", HEADER),
        "aircraft_presence_set_diagnostic_logging declaration exists",
    ),
    (
        re.search(r"bool\s+aircraft_presence_get_adc_diag\s*\(\s*aircraft_presence_adc_diag_t\s*\*\s*out_diag\s*\)\s*;", HEADER),
        "aircraft_presence_get_adc_diag declaration exists",
    ),
    (
        re.search(r"const\s+char\s+\*\s*aircraft_presence_adc_stage_name\s*\(\s*aircraft_presence_adc_stage_t\s+stage\s*\)\s*;", HEADER),
        "aircraft_presence_adc_stage_name declaration exists",
    ),
    (
        re.search(r"Core/Src/aircraft_presence\.c", MAKEFILE),
        "Makefile includes aircraft_presence.c",
    ),
    (
        re.search(r"#include\s+\"aircraft_presence\.h\"", SOURCE),
        "aircraft_presence.c includes its public header",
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

print("Aircraft presence contract checks passed.")
