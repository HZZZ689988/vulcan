# UART Log Trim Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Reduce normal USART1 output after the MCU long-run freeze is no longer observed, while keeping essential bring-up, CAN/RK interop, health, and fault diagnostics.

**Architecture:** Keep the existing logging functions and diagnostic data paths, but make the temporary aircraft ADC probe logs compile-time disabled by default. Fault, FreeRTOS, CAN TX, GPS summary, CH224 error/status, RTOS stats, and aircraft presence/error logs remain available.

**Tech Stack:** STM32F103 firmware in C, FreeRTOS/CMSIS-RTOS2, STM32 HAL, Python static checks, GNU Arm Embedded `make`.

---

### Task 1: Define Default Quiet Probe Policy

**Files:**
- Modify: `tests/test_aircraft_presence_runtime_logging.py`
- Modify: `tests/test_aircraft_presence_adc_logic.py`
- Modify: `Core/Src/app_legacy_rtos.c`
- Modify: `Core/Src/aircraft_presence.c`

- [ ] **Step 1: Write failing tests**

Update static checks so normal firmware must not emit `AIRCRAFT probe begin`, `AIRCRAFT probe done/failed`, or per-stage `AIRCRAFT ADC ch=...` logs by default. Keep checks for `AIRCRAFT presence`, `AIRCRAFT adc_error`, and ADC diagnostic state fields.

- [ ] **Step 2: Run tests and confirm failure**

Run:

```powershell
python tests\test_aircraft_presence_runtime_logging.py
python tests\test_aircraft_presence_adc_logic.py
```

Expected before implementation: runtime logging test fails because probe strings still exist in the normal runtime path, and ADC logic test fails if it still requires per-stage UART output.

- [ ] **Step 3: Implement quiet default**

Remove normal runtime calls to `app_legacy_log_aircraft_probe_begin()` and `app_legacy_log_aircraft_probe_result()`. Keep `aircraft_presence_get_adc_diag()` and `AIRCRAFT adc_error ... stage/ch/state/err/status` so failures remain actionable. Remove or compile out the per-stage UART call in `aircraft_presence_update_adc_diag()` for the default build.

- [ ] **Step 4: Verify**

Run:

```powershell
python tests\test_aircraft_presence_runtime_logging.py
python tests\test_aircraft_presence_adc_logic.py
python tests\test_fault_handler_uart_diagnostics.py
python tests\test_mcu_freeze_diagnostics.py
make -j4
```

Expected: all commands exit 0.

### Task 2: Update Bring-Up Handoff

**Files:**
- Modify: `docs/project-status.md`
- Modify: `docs/tasks/board-bringup-status.md`
- Modify: `docs/verification/board-bringup-bringup.md`
- Modify: `docs/templates/session-handoff-prompt.md`
- Modify: `docs/work-log/2026-04-29.md`

- [ ] **Step 1: Record the new hardware feedback**

Document that the user reports the MCU no longer suddenly freezes, while keeping hardware status conservative unless the log duration and build are fully recorded.

- [ ] **Step 2: Record the UART log policy change**

Document that temporary aircraft ADC probe logs are no longer emitted by default, while required fault/error/health logs remain.

- [ ] **Step 3: Verify docs mention the new work-log entry**

Search for the new entry anchor and ensure project/task/verification/session docs point to it.
