#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
MAIN_H = (ROOT / "Core/Inc/main.h").read_text(encoding="utf-8", errors="replace")
APP_RTOS = (ROOT / "Core/Src/app_legacy_rtos.c").read_text(encoding="utf-8", errors="replace")
IT_C = (ROOT / "Core/Src/stm32f1xx_it.c").read_text(encoding="utf-8", errors="replace")
MSP_C = (ROOT / "Core/Src/stm32f1xx_hal_msp.c").read_text(encoding="utf-8", errors="replace")

CHECKS = [
    (
        re.search(r"#define\s+APP_GPS_UART_LOG_ENABLE\s+1\b", MAIN_H),
        "GPS UART logging defaults to enabled",
    ),
    (
        re.search(r"#define\s+APP_GPS_UART_LINE_MAX\s+\d+U\b", MAIN_H),
        "GPS UART line buffer macro exists",
    ),
    (
        re.search(r"#define\s+APP_GPS_UART_RX_QUEUE_SIZE\s+\d+U\b", MAIN_H),
        "GPS UART raw RX queue macro exists",
    ),
    (
        re.search(r"extern\s+UART_HandleTypeDef\s+huart3\s*;", APP_RTOS),
        "GPS UART monitor uses USART3 handle",
    ),
    (
        re.search(r"static\s+void\s+app_legacy_service_gps\s*\(", APP_RTOS),
        "GPS service helper exists",
    ),
    (
        re.search(r"HAL_UART_Receive_IT\s*\(\s*&huart3\s*,\s*&s_gps_rx_byte\s*,\s*1U\s*\)", APP_RTOS),
        "GPS service arms interrupt-driven receive on USART3",
    ),
    (
        re.search(r"HAL_UART_RxCpltCallback\s*\(\s*UART_HandleTypeDef\s*\*huart\s*\)", APP_RTOS),
        "GPS service processes bytes from the UART RX complete callback",
    ),
    (
        re.search(r"static\s+volatile\s+uint8_t\s+s_gps_rx_queue\[APP_GPS_UART_RX_QUEUE_SIZE\]", APP_RTOS),
        "GPS raw byte ring queue exists",
    ),
    (
        re.search(r"static\s+volatile\s+uint16_t\s+s_gps_rx_head\s*=\s*0U\s*;", APP_RTOS),
        "GPS raw queue head index exists",
    ),
    (
        re.search(r"static\s+volatile\s+uint16_t\s+s_gps_rx_tail\s*=\s*0U\s*;", APP_RTOS),
        "GPS raw queue tail index exists",
    ),
    (
        re.search(r"while\s*\(\s*s_gps_rx_head\s*!=\s*s_gps_rx_tail\s*\)", APP_RTOS),
        "GPS service drains queued raw bytes in task context",
    ),
    (
        re.search(r"s_gps_line_drop_pending", APP_RTOS) is None,
        "single-line drop flag has been removed",
    ),
    (
        re.search(r"USART3_IRQHandler\s*\(\s*void\s*\)", IT_C),
        "USART3 IRQ handler exists",
    ),
    (
        re.search(r"HAL_UART_IRQHandler\s*\(\s*&huart3\s*\)", IT_C),
        "USART3 IRQ handler routes into the HAL UART IRQ dispatcher",
    ),
    (
        re.search(r"HAL_NVIC_EnableIRQ\s*\(\s*USART3_IRQn\s*\)", MSP_C),
        "USART3 NVIC line is enabled for GPS RX interrupts",
    ),
    (
        re.search(r"static\s+void\s+app_legacy_log_gps_summary\s*\(", APP_RTOS),
        "GPS summary logging helper exists",
    ),
    (
        re.search(r"static\s+bool\s+app_legacy_parse_gps_sentence\s*\(", APP_RTOS),
        "GPS sentence parsing helper exists",
    ),
    (
        re.search(r"GPS\s+SUM:", APP_RTOS),
        "GPS service prints tagged summary lines",
    ),
    (
        re.search(r"GPS\s+NMEA:", APP_RTOS) is None,
        "raw NMEA log prefix has been removed",
    ),
    (
        re.search(r"app_legacy_service_gps\s*\(\s*\)\s*;", APP_RTOS),
        "GPS service is called from the legacy RTOS loop",
    ),
    (
        re.search(r"#define\s+APP_GPS_LOCAL_TIME_OFFSET_HOURS\s+8U\b", MAIN_H),
        "GPS summary time uses UTC+8 local offset",
    ),
    (
        "APP_GPS_LOCAL_TIME_OFFSET_HOURS" in APP_RTOS
        and re.search(r"%\s*24U", APP_RTOS)
        and re.search(r"utc_raw\[0\]\s*-\s*'0'", APP_RTOS)
        and re.search(r"utc_raw\[1\]\s*-\s*'0'", APP_RTOS)
        and re.search(r'"%02u:%c%c:%c%c"', APP_RTOS),
        "GPS summary time wraps UTC+8 across midnight",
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

print("GPS UART logging checks passed.")
