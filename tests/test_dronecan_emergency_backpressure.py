#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
APP_RTOS = (ROOT / "Core/Src/app_legacy_rtos.c").read_text(encoding="utf-8", errors="replace")
DRONECAN_H = (ROOT / "Core/Inc/dronecan_node.h").read_text(encoding="utf-8", errors="replace")
DRONECAN_C = (ROOT / "Core/Src/dronecan_node.c").read_text(encoding="utf-8", errors="replace")
CAN_IF_H = (ROOT / "Core/Inc/can_if.h").read_text(encoding="utf-8", errors="replace")
CAN_IF_C = (ROOT / "Core/Src/can_if.c").read_text(encoding="utf-8", errors="replace")

CHECKS = [
    (
        re.search(r"int16_t\s+dronecan_get_last_emergency_launch_result\s*\(\s*void\s*\)\s*;", DRONECAN_H),
        "DroneCAN exposes the last EmergencyLaunch enqueue result",
    ),
    (
        re.search(r"CanardPoolAllocatorStatistics\s+dronecan_get_pool_stats\s*\(\s*void\s*\)\s*;", DRONECAN_H),
        "DroneCAN exposes libcanard pool statistics",
    ),
    (
        re.search(r"uint16_t\s+dronecan_get_tx_queue_depth\s*\(\s*void\s*\)\s*;", DRONECAN_H),
        "DroneCAN exposes TX queue depth",
    ),
    (
        re.search(r"static\s+int16_t\s+g_last_emergency_launch_result\s*=", DRONECAN_C),
        "DroneCAN stores the last EmergencyLaunch enqueue result",
    ),
    (
        re.search(r"g_last_emergency_launch_result\s*=\s*res\s*;", DRONECAN_C),
        "EmergencyLaunch stores canardBroadcast() return code",
    ),
    (
        re.search(r"canardGetPoolAllocatorStatistics\s*\(\s*&g_canard\s*\)", DRONECAN_C),
        "DroneCAN reads libcanard pool allocator statistics",
    ),
    (
        re.search(r"g_canard\.tx_queue[\s\S]*?item\s*=\s*item->next", DRONECAN_C),
        "DroneCAN counts pending TX queue items",
    ),
    (
        re.search(r"uint32_t\s+can_if_get_tx_mailboxes_free_level\s*\(\s*void\s*\)\s*;", CAN_IF_H),
        "CAN interface exposes hardware TX mailbox free level",
    ),
    (
        re.search(r"HAL_CAN_GetTxMailboxesFreeLevel\s*\(\s*s_can\s*\)", CAN_IF_C),
        "CAN interface reads hardware TX mailbox free level",
    ),
    (
        re.search(
            r"EmergencyLaunch enqueue failed ret=%d pool=%u/%u peak=%u txq=%u hwfree=%lu err=0x%08lX",
            APP_RTOS,
        ),
        "EmergencyLaunch enqueue failure log includes return code, pool, queue, mailbox, and HAL error",
    ),
    (
        re.search(r"CAN stat:[^\n]*pool=%u/%u peak=%u txq=%u hwfree=%lu", APP_RTOS),
        "Periodic CAN stats include pool usage, queue depth, and mailbox free level",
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

print("DroneCAN EmergencyLaunch backpressure diagnostics checks passed.")
