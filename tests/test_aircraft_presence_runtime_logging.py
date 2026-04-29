#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
APP_RTOS = (ROOT / "Core/Src/app_legacy_rtos.c").read_text(encoding="utf-8", errors="replace")

CHECKS = [
    (
        re.search(r"#include\s+\"aircraft_presence\.h\"", APP_RTOS),
        "legacy RTOS includes aircraft presence header",
    ),
    (
        re.search(r"#define\s+APP_AIRCRAFT_PRESENCE_ERROR_LOG_PERIOD_MS\s+1000U\b", APP_RTOS),
        "1Hz aircraft error log period macro exists",
    ),
    (
        re.search(r"#define\s+APP_AIRCRAFT_PRESENCE_STATUS_LOG_PERIOD_MS\s+1000U\b", APP_RTOS),
        "1Hz aircraft stable status log period macro exists",
    ),
    (
        re.search(r"APP_AIRCRAFT_PRESENCE_PROBE_LOG_PERIOD_MS", APP_RTOS) is None,
        "temporary aircraft ADC probe period macro is removed from default runtime",
    ),
    (
        re.search(r"static\s+void\s+app_legacy_service_aircraft_presence\s*\(\s*void\s*\)", APP_RTOS),
        "aircraft presence service helper exists",
    ),
    (
        re.search(r"aircraft_presence_reset\s*\(\s*\)\s*;", APP_RTOS),
        "legacy init resets aircraft presence state",
    ),
    (
        re.search(r"app_legacy_service_aircraft_presence\s*\(\s*\)\s*;\s*\r?\n\s*if\s*\(\s*app_legacy_is_loopback_self_test_mode\s*\(\s*\)\s*\)", APP_RTOS),
        "aircraft presence service runs before CAN mode branch",
    ),
    (
        re.search(r"aircraft_presence_set_diagnostic_logging\s*\(\s*probe_log_enabled\s*\)", APP_RTOS) is None,
        "default runtime does not enable per-stage aircraft ADC probe logging",
    ),
    (
        re.search(r"AIRCRAFT probe begin", APP_RTOS) is None,
        "temporary aircraft probe begin marker is not emitted by default",
    ),
    (
        re.search(r"AIRCRAFT probe %s", APP_RTOS) is None,
        "temporary aircraft probe completion marker is not emitted by default",
    ),
    (
        re.search(r"AIRCRAFT\s+presence=%s\s+det1=%umV\s+det2=%umV", APP_RTOS),
        "stable-state log format includes both voltages",
    ),
    (
        re.search(r"AIRCRAFT\s+presence=uncertain\s+det1=%umV\s+det2=%umV", APP_RTOS),
        "uncertain log format includes both voltages",
    ),
    (
        re.search(r"AIRCRAFT\s+adc_error\s+det1=.*stage=%s\s+ch=%lu\s+state=0x%08lX\s+err=0x%08lX\s+status=%lu", APP_RTOS),
        "adc_error log format includes voltages and ADC diagnostic fields",
    ),
    (
        re.search(r"\(\s*now_tick\s*-\s*s_aircraft_presence_last_error_log_tick\s*\)\s*>=\s*APP_AIRCRAFT_PRESENCE_ERROR_LOG_PERIOD_MS", APP_RTOS),
        "error logging is throttled to 1Hz",
    ),
    (
        re.search(r"\(\s*now_tick\s*-\s*s_aircraft_presence_last_status_log_tick\s*\)\s*>=\s*APP_AIRCRAFT_PRESENCE_STATUS_LOG_PERIOD_MS", APP_RTOS),
        "stable-state aircraft voltage logging is throttled to 1Hz",
    ),
    (
        re.search(r"app_legacy_should_log_aircraft_status\s*\(\s*now_tick\s*\)", APP_RTOS),
        "stable-state aircraft voltage logging is considered every sample",
    ),
    (
        re.search(r"app_legacy_should_log_aircraft_probe", APP_RTOS) is None,
        "default runtime does not schedule aircraft ADC probe logging",
    ),
]

failed = [desc for ok, desc in CHECKS if ok is None or ok is False]
for ok, desc in CHECKS:
    if ok is not None and ok is not False:
        print(f"[PASS] {desc}")

if failed:
    for desc in failed:
        print(f"[FAIL] Missing {desc}")
    sys.exit(1)

print("Aircraft presence runtime logging checks passed.")
