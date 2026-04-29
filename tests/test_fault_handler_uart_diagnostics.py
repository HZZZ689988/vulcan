#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
IT_C = (ROOT / "Core/Src/stm32f1xx_it.c").read_text(encoding="utf-8", errors="replace")

CHECKS = [
    (
        re.search(r"static\s+void\s+fault_uart_write_text\s*\(\s*const\s+char\s+\*\s*text\s*\)", IT_C),
        "fault UART writer does not depend on HAL_UART_Transmit",
    ),
    (
        re.search(r"FAULT_UART_FLAG_SPIN_MAX", IT_C)
        and "HAL_UART_Transmit" not in IT_C,
        "fault UART writer uses bounded flag polling instead of HAL timeouts",
    ),
    (
        all(register in IT_C for register in ["SCB->HFSR", "SCB->CFSR", "SCB->MMFAR", "SCB->BFAR"]),
        "fault log captures Cortex fault status registers",
    ),
    (
        re.search(r"FAULT\s+%s\s+HFSR=0x", IT_C) or "FAULT " in IT_C,
        "fault log has a visible FAULT prefix",
    ),
    (
        re.search(r"fault_handler_loop\s*\(\s*\"HardFault\"\s*\)", IT_C),
        "HardFault handler emits a named diagnostic",
    ),
    (
        re.search(r"fault_handler_loop\s*\(\s*\"MemManage\"\s*\)", IT_C),
        "MemManage handler emits a named diagnostic",
    ),
    (
        re.search(r"fault_handler_loop\s*\(\s*\"BusFault\"\s*\)", IT_C),
        "BusFault handler emits a named diagnostic",
    ),
    (
        re.search(r"fault_handler_loop\s*\(\s*\"UsageFault\"\s*\)", IT_C),
        "UsageFault handler emits a named diagnostic",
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

print("Fault handler UART diagnostic checks passed.")
