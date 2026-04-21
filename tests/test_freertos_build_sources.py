#!/usr/bin/env python3
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
MAKEFILE = (ROOT / "Makefile").read_text(encoding="utf-8", errors="replace")

REQUIRED = [
    "Core/Src/freertos.c",
    "Core/Src/freertos_port_hooks.c",
    "Core/Src/app_legacy_rtos.c",
    "Middlewares/Third_Party/FreeRTOS/Source/tasks.c",
    "Middlewares/Third_Party/FreeRTOS/Source/queue.c",
    "Middlewares/Third_Party/FreeRTOS/Source/list.c",
    "Middlewares/Third_Party/FreeRTOS/Source/timers.c",
    "Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS_V2/cmsis_os2.c",
    "Middlewares/Third_Party/FreeRTOS/Source/portable/MemMang/heap_4.c",
    "Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM3/port.c",
]

missing = []
for rel in REQUIRED:
    if rel in MAKEFILE:
        print(f"[PASS] {rel}")
    else:
        missing.append(rel)

if missing:
    for rel in missing:
        print(f"[FAIL] Makefile missing required source: {rel}")
    sys.exit(1)

print("FreeRTOS build source checks passed.")
