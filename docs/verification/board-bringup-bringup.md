# STM32 Board Bring-Up Baseline Bring-Up Verification

- Bring-up Goal: Confirm that the current firmware baseline boots on the STM32F103 target, runs FreeRTOS, prints boot/runtime logs on USART1, exercises CAN, DroneCAN, GPS, CH224, and aircraft presence code paths, and reports RK detection voltages correctly under real hardware conditions.
- Prerequisites: STM32F103 target board, SWD download tool, USART1 serial capture, CAN transceiver and DroneCAN peer node for the default normal-mode build, optional loopback-ready target for explicit self-test builds, GPS or NMEA source on USART3, CH224 and PD source on I2C1/VBUS, firmware built from the current worktree.
- Expected Result: Board boots with boot proof LED/UART evidence, scheduler runs, selected CAN mode shows expected traffic, GPS summaries print with live input, CH224 negotiation logs match measured VBUS behavior, and aircraft presence logs report stable `present/absent` transitions plus 1Hz `uncertain` / `adc_error` diagnostics with `det1` / `det2` voltages.
- Actual Result: Local host verification on 2026-04-24 succeeded with `python tests/test_aircraft_presence_runtime_logging.py`, `python tests/test_aircraft_presence_adc_logic.py`, `python tests/test_aircraft_presence_contract.py`, `python tests/test_can_runtime_mode.py`, `python tests/test_can_tx_uart_logging.py`, and `make -j4`. The default firmware now builds with `APP_CAN_RUNTIME_MODE=APP_CAN_RUNTIME_MODE_DRONECAN`; `MX_CAN_Init()` therefore selects `CAN_MODE_NORMAL`, while the explicit loopback self-test branch remains available. Accepted CAN TX frames now print to USART1 as `CAN TX: id=... ide=... dlc=... data=...`, and stable aircraft presence logs now print `det1` / `det2` voltages at 1Hz instead of only on state transitions. The resulting firmware builds as `build/CAN_TEST_1.elf` (`text=43644`, `data=96`, `bss=11848`). A direct sweep of `tests/*.py` still reports the existing `tests/test_freertos_config_static_alloc.py` `configCHECK_FOR_STACK_OVERFLOW` mismatch. No real-board bring-up log, ADC rail measurement, CAN capture, GPS capture, or CH224 electrical measurement evidence was available in this session.
- Conclusion: Software implementation is present for most baseline subsystems, including the RK board default power-enable path and the new aircraft presence feature, but overall bring-up remains `hardware-validated: blocked` and `done: no` until real target evidence is recorded.
- Last Updated: 2026-04-24

## Test Procedure 测试步骤

1. 烧录当前 `build/CAN_TEST_1.bin` 或等价固件，复位板卡，并记录 USART1 启动日志、boot proof LED 序列，以及 `Vsys_CTRL_Pin`/`RK3562_ON_OFF_Pin` 默认高电平的测量结果。
2. 按当前构建模式验证 CAN 行为。默认固件现在是 DroneCAN / `CAN_MODE_NORMAL`，应在真实总线上观察 GetNodeInfo、heartbeat、ControlCommand 与 EmergencyLaunch，并保存 USART1 `CAN TX:` 日志与 CAN 抓包。若临时切回 loopback self-test 模式，则观察 `CAN self-test boot frame sent`、周期统计、`CAN TX:` 和 `Trigger_KEY` 触发日志。
3. 接入 GPS 与 CH224 硬件，分别记录 `GPS SUM` 输出、UART 错误恢复日志、CH224 `ready/request/status` 输出，并同步测量外设侧电气结果。
4. 对 GPS 模块，先确认 Beitian 模块 PPS LED 开始闪烁；若只有 TX LED 闪而 PPS 不闪，先按未定位处理，排查天线朝向、开阔天空、冷启动等待、供电和备份电池，再判断 MCU 串口接收。

## Issues Found 发现的问题

- Repository 中没有任何真实硬件 bring-up 记录，当前阶段只能确认“代码存在且本地可编译”。
- 尚无真实板级测量证据证明默认拉高 `Vsys_CTRL_Pin` 与 `RK3562_ON_OFF_Pin` 后，RK 板已经稳定上电。
- 默认运行模式已切换为 DroneCAN / `CAN_MODE_NORMAL`，但仓库中仍没有真实总线验证记录，不能把 normal-mode CAN 或 DroneCAN 视为硬件已验证。
- GPS 汇总日志当前只在解析到 GLL 语句时触发；若 GPS 模块不输出 GLL，则业务上可能表现为“GPS 没有 summary 输出”。
- GPS speed 文本同时承接 RMC 和 VTG 数据，但日志固定按 `km/h` 输出，因此在 VTG 尚未覆盖前存在单位误标风险。
- 2026-04-24 现场 GPS 模块表现为 TX LED 闪、PPS LED 不闪；结合旧 GPS 成功 hex 也失效，当前更像模块未定位或接收环境/供电问题，尚未证明为固件串口解析问题。
- 当前 Python 环境缺少 `pytest` 模块，导致 `tests/` 下的主机侧回归检查无法统一通过 `pytest` 执行；本次直接运行了与 CAN normal-mode 改动相关的脚本和一次逐文件脚本 sweep，sweep 中仅 `tests/test_freertos_config_static_alloc.py` 的既有 `configCHECK_FOR_STACK_OVERFLOW` 期望不匹配失败。

## Notes 说明

- `RK_DET_1` / `RK_DET_2` 相关的 aircraft presence thresholds、1Hz stable voltage logs、1Hz `uncertain` / `adc_error` 日志当前只完成了主机侧脚本检查与交叉编译验证，尚未取得真实板级 ADC 证据。
- `make` 成功不等于硬件已验证；只有串口日志、总线抓包、测量值或明确板测记录才可以把 `hardware-validated` 置为 `yes`。
