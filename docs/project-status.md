# Project Status

- Project Goal: Bring up the STM32F103-based controller baseline with boot visibility, FreeRTOS runtime, CAN/DroneCAN messaging, GPS UART monitoring, CH224 power negotiation, and aircraft presence detection for the RK carrier path.
- Current Focus: Keep the baseline buildable with the default CAN runtime now selecting DroneCAN / `CAN_MODE_NORMAL`, while continuing to treat RK board power, aircraft presence, GPS, CH224, and real CAN bus behavior as hardware-gated validation items.
- Hardware Status: Local cross-build passed on 2026-04-24 with default `APP_CAN_RUNTIME_MODE=APP_CAN_RUNTIME_MODE_DRONECAN`; focused host checks confirm the default CAN path now uses normal mode, every accepted CAN TX frame is mirrored to USART1 as `CAN TX: ...`, aircraft presence stable-state logs now emit `det1`/`det2` voltages at 1Hz, and the RK board supply pins still default high. No real-board CAN, GPS, CH224, or aircraft presence validation evidence is stored in the repo yet.
- Active Blockers: No captured hardware logs in the repository; no measured evidence yet that the new default-high pins actually power the RK board on target; normal-mode CAN / DroneCAN still lacks a real transceiver, peer node, or bus capture record; current host Python environment lacks the `pytest` module and a direct Python script sweep still reports the existing `tests/test_freertos_config_static_alloc.py` `configCHECK_FOR_STACK_OVERFLOW` mismatch; GPS module bring-up is currently suspect on the RF/fix side because the Beitian module TX LED blinks but PPS does not, which indicates UART output without a confirmed 3D fix; GPS summary output still depends on the source emitting GLL sentences, GPS speed text can be mislabeled until VTG overwrites RMC-derived data, and the `RK_DET_1`/`RK_DET_2` aircraft presence thresholds still lack real-board present/absent measurements.
- Priority Now: Flash the current normal-mode image, confirm `Vsys_CTRL_Pin` and `RK3562_ON_OFF_Pin` go high and the RK board powers up, confirm 1Hz `AIRCRAFT presence=... det1=... det2=...` output, then capture USART1 and CAN-bus evidence for DroneCAN traffic alongside CH224 and GPS validation.
- Linked Docs: `docs/tasks/board-bringup-status.md`, `docs/verification/board-bringup-bringup.md`, `docs/templates/session-handoff-prompt.md`
- Last Updated: 2026-04-24

## Notes 说明

- Evidence snapshot for this status was taken at commit `2f69606385e7d123c6b926c3468d478b3b279c83` (`project: sync handle fire mcu baseline`).
- Local worktree is not fully clean: `git status --short --branch` shows `STM32Make.make` modified, so future sessions should avoid overwriting that change accidentally.
- Aircraft presence implementation work is currently staged on worktree branch `aircraft-presence-20260423`, where host-side checks and `make -j4` were rerun on 2026-04-23.
- On 2026-04-24 the default `APP_CAN_RUNTIME_MODE` was changed from loopback self-test to `APP_CAN_RUNTIME_MODE_DRONECAN`; `MX_CAN_Init()` therefore builds the default firmware with `CAN_MODE_NORMAL`.
- On 2026-04-24 aircraft presence stable-state logging was changed to print `AIRCRAFT presence=... det1=... det2=...` once per second, not only on state transitions, so field logs should continuously show the detection voltages.
- On 2026-04-24 `can_send_frame()` was instrumented to print accepted TX frames to USART1 as `CAN TX: id=... ide=... dlc=... data=...` for both DroneCAN and explicit loopback self-test builds.
