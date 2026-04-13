#!/usr/bin/env python3
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]

REQUIRED = [
    "Middlewares/Third_Party/FreeRTOS/Source/tasks.c",
    "Middlewares/Third_Party/FreeRTOS/Source/queue.c",
    "Middlewares/Third_Party/FreeRTOS/Source/list.c",
    "Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM3/port.c",
    "Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM3/portmacro.h",
    "Middlewares/Third_Party/FreeRTOS/Source/include/FreeRTOS.h",
    "Middlewares/Third_Party/FreeRTOS/Source/include/task.h",
    "Middlewares/Third_Party/FreeRTOS/Source/include/queue.h",
    "Middlewares/Third_Party/FreeRTOS/Source/include/list.h",
    "Middlewares/Third_Party/FreeRTOS/Source/include/portable.h",
]

missing = []
for rel in REQUIRED:
    if not (ROOT / rel).exists():
        missing.append(rel)
    else:
        print(f"[PASS] {rel}")

if missing:
    for rel in missing:
        print(f"[FAIL] Missing required FreeRTOS file: {rel}")
    sys.exit(1)

print("FreeRTOS kernel file presence checks passed.")
