#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
CAN_IF = (ROOT / "Core/Src/can_if.c").read_text(encoding="utf-8", errors="replace")

CHECKS = [
    (
        re.search(r"#include\s+\"log_uart\.h\"", CAN_IF),
        "CAN interface can write UART logs",
    ),
    (
        re.search(r"static\s+void\s+can_log_tx_frame\s*\(\s*const\s+can_frame_t\s+\*frame\s*\)", CAN_IF),
        "CAN TX frame log helper exists",
    ),
    (
        re.search(r"CAN TX:\s+id=0x%08lX\s+ide=%s\s+dlc=%u\s+data=", CAN_IF),
        "CAN TX log format includes id, ide, dlc, and data",
    ),
    (
        re.search(r"\(?frame->ide\s*!=\s*0U\)?\s*\?\s*\"ext\"\s*:\s*\"std\"", CAN_IF),
        "CAN TX log prints standard versus extended frame type",
    ),
    (
        re.search(r"snprintf\s*\([^;]+\"%02X\"", CAN_IF, re.S),
        "CAN TX log prints frame payload bytes as hex",
    ),
    (
        re.search(r"HAL_CAN_AddTxMessage[\s\S]*?!=\s*HAL_OK[\s\S]*?return\s+false\s*;[\s\S]*?can_log_tx_frame\s*\(\s*frame\s*\)\s*;[\s\S]*?return\s+true\s*;", CAN_IF),
        "CAN TX log is emitted only after a frame is accepted for transmit",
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

print("CAN TX UART logging checks passed.")
