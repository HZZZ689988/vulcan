#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]

FREERTOS_CONFIG = (ROOT / "Core/Inc/FreeRTOSConfig.h").read_text(encoding="utf-8", errors="replace")
FREERTOS_C = (ROOT / "Core/Src/freertos.c").read_text(encoding="utf-8", errors="replace")
HOOKS_C = (ROOT / "Core/Src/freertos_port_hooks.c").read_text(encoding="utf-8", errors="replace")
APP_RTOS_C = (ROOT / "Core/Src/app_legacy_rtos.c").read_text(encoding="utf-8", errors="replace")
MAIN_C = (ROOT / "Core/Src/main.c").read_text(encoding="utf-8", errors="replace")


def pass_or_fail(condition, message, failures):
    if condition:
        print(f"[PASS] {message}")
    else:
        print(f"[FAIL] {message}")
        failures.append(message)


def macro_number(text, name):
    match = re.search(rf"#define\s+{name}\s+(?:\(\(size_t\)\s*)?(\d+)\)?", text)
    return int(match.group(1)) if match else None


def cmsis_stack_words(text, attr_name):
    match = re.search(
        rf"const\s+osThreadAttr_t\s+{attr_name}\s*=\s*\{{(?P<body>.*?)\}};",
        text,
        re.S,
    )
    if not match:
        return None

    size_match = re.search(r"\.stack_size\s*=\s*(\d+)\s*\*\s*4", match.group("body"))
    return int(size_match.group(1)) if size_match else None


failures = []

pass_or_fail(
    re.search(r"#define\s+configCHECK_FOR_STACK_OVERFLOW\s+2\b", FREERTOS_CONFIG),
    "FreeRTOS stack overflow checking is enabled at level 2",
    failures,
)
pass_or_fail(
    re.search(r"#define\s+configUSE_MALLOC_FAILED_HOOK\s+1\b", FREERTOS_CONFIG),
    "FreeRTOS malloc-failed hook is enabled",
    failures,
)
pass_or_fail(
    (macro_number(FREERTOS_CONFIG, "configTOTAL_HEAP_SIZE") or 0) >= 8192,
    "FreeRTOS heap is large enough for default, timer, and legacy task stacks",
    failures,
)
pass_or_fail(
    re.search(r"\.stack_size\s*=\s*(?:1024|1536|2048)\s*\*\s*4", FREERTOS_C),
    "legacyAppTask stack is at least 1024 words",
    failures,
)
pass_or_fail(
    (cmsis_stack_words(MAIN_C, "defaultTask_attributes") or 0) >= 512,
    "defaultTask stack is large enough for heartbeat snprintf logging",
    failures,
)
pass_or_fail(
    re.search(r"void\s+vApplicationStackOverflowHook\s*\(", HOOKS_C)
    and "FREERTOS stack overflow" in HOOKS_C,
    "stack overflow hook emits a visible diagnostic",
    failures,
)
pass_or_fail(
    re.search(r"void\s+vApplicationMallocFailedHook\s*\(", HOOKS_C)
    and "FREERTOS malloc failed" in HOOKS_C,
    "malloc failed hook emits a visible diagnostic",
    failures,
)
pass_or_fail(
    "uxTaskGetStackHighWaterMark" in APP_RTOS_C
    and "xPortGetMinimumEverFreeHeapSize" in APP_RTOS_C
    and "RTOS stat:" in APP_RTOS_C,
    "runtime stats include legacy task stack and FreeRTOS heap watermarks",
    failures,
)

if failures:
    sys.exit(1)

print("MCU freeze diagnostic checks passed.")
