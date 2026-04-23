# Project Status

- Project Goal: Bring up the STM32F103-based controller baseline with boot visibility, FreeRTOS runtime, CAN/DroneCAN messaging, GPS UART monitoring, CH224 power negotiation, and aircraft presence detection for the RK carrier path.
- Current Focus: Keep the baseline buildable while powering the RK board by default through `Vsys_CTRL_Pin` and `RK3562_ON_OFF_Pin`, and keep the new aircraft presence detection feature host-verified until real board-level ADC validation is captured alongside CAN, GPS, and power evidence.
- Hardware Status: Local cross-build passed on 2026-04-23, host-side regression scripts confirm the RK board supply pins now default high in GPIO initialization, and new host-side checks confirm the aircraft presence API, ADC sampling flow, and runtime logging integration. No real-board CAN, GPS, CH224, or aircraft presence validation evidence is stored in the repo yet.
- Active Blockers: No captured hardware logs in the repository; no measured evidence yet that the new default-high pins actually power the RK board on target; current host Python environment lacks the `pytest` module; default `APP_CAN_RUNTIME_MODE` still selects loopback self-test rather than DroneCAN; GPS summary output currently depends on the source emitting GLL sentences, GPS speed text can be mislabeled until VTG overwrites RMC-derived data, and the new `RK_DET_1`/`RK_DET_2` aircraft presence thresholds still lack real-board present/absent measurements.
- Priority Now: Flash the current image, confirm `Vsys_CTRL_Pin` and `RK3562_ON_OFF_Pin` go high and the RK board powers up, then capture USART1 logs showing `AIRCRAFT presence=...` or `AIRCRAFT ...error...` output while validating CAN, CH224, and GPS on target.
- Linked Docs: `docs/tasks/board-bringup-status.md`, `docs/verification/board-bringup-bringup.md`, `docs/templates/session-handoff-prompt.md`
- Last Updated: 2026-04-23

## Notes 说明

- Evidence snapshot for this status was taken at commit `2f69606385e7d123c6b926c3468d478b3b279c83` (`project: sync handle fire mcu baseline`).
- Local worktree is not fully clean: `git status --short --branch` shows `STM32Make.make` modified, so future sessions should avoid overwriting that change accidentally.
- Aircraft presence implementation work is currently staged on worktree branch `aircraft-presence-20260423`, where host-side checks and `make -j4` were rerun on 2026-04-23.
