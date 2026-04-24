# STM32 Board Bring-Up Baseline Task Status

## Scope 范围

- Feature Slug: `board-bringup`
- Summary: STM32F103 baseline covering boot proof, RK board power enable defaults, FreeRTOS legacy task migration, CAN transport, DroneCAN runtime path, GPS UART summary logging, CH224 I2C power negotiation, and RK aircraft presence detection.
- Last Updated: 2026-04-24

## Task: Boot proof startup visibility

- implemented: yes
- hardware-validated: blocked
- done: no
- priority: high
- blockers: 缺少真实上电板卡与串口/LED观测记录，无法确认 early boot 与 Error_Handler 表现。
- evidence: `Core/Src/main.c` 在 `SystemClock_Config()` 之前执行 `app_boot_proof_run_early()`，并实现启动 LED 序列、USART1 启动日志、运行期 heartbeat 与错误循环；`make -j4` 已在 2026-04-23 本地通过。
- next-step: 上板后记录 USART1 启动输出和 LED 序列，覆盖复位到 scheduler 启动全过程。
- last-updated: 2026-04-23

## Task: RK board supply default-high GPIO

- implemented: yes
- hardware-validated: blocked
- done: no
- priority: high
- blockers: 缺少真实板卡上电测量与 RK3562 启动证据，无法确认 `Vsys_CTRL_Pin` 和 `RK3562_ON_OFF_Pin` 默认拉高后已经稳定给 RK 板供电。
- evidence: `Core/Src/main.c` 在 `MX_GPIO_Init()` 中将 `Vsys_CTRL_Pin` 与 `RK3562_ON_OFF_Pin` 归入 `GPIO_PIN_SET` 默认输出分组；`python tests/test_rk_board_power_boot_defaults.py` 已在 2026-04-23 本地通过；`make -j4` 也已在同日通过。
- next-step: 上板后测量 `Vsys_CTRL`、`RK3562_ON_OFF` 与 RK 侧电源状态，记录串口、示波器或万用表证据。
- last-updated: 2026-04-23

## Task: FreeRTOS legacy runtime scaffold

- implemented: yes
- hardware-validated: blocked
- done: no
- priority: high
- blockers: 缺少板级运行证据，未确认 legacy task、EXTI/CAN/UART ISR 与 scheduler 在真实硬件上的稳定性。
- evidence: `Core/Src/freertos.c` 创建 `legacyAppTask`；`Core/Src/freertos_port_hooks.c` 提供 idle task 静态内存；`Core/Src/app_legacy_rtos.c` 承担主运行循环与 ISR 汇入。
- next-step: 上板验证 UART heartbeat、任务调度，以及 EXTI/CAN/UART 中断到任务通知链路。
- last-updated: 2026-04-23

## Task: CAN loopback self-test path

- implemented: yes
- hardware-validated: blocked
- done: no
- priority: high
- blockers: 缺少目标板实测；loopback 自检路径仍保留但已不再是默认构建模式，尚没有保存的 loopback 串口输出或总线抓取结果。
- evidence: `Core/Inc/main.h` 仍定义 `APP_CAN_RUNTIME_MODE_LOOPBACK_SELF_TEST`；`Core/Src/main.c` 在显式选择该模式时配置 `CAN_MODE_LOOPBACK`；`Core/Src/can_if.c` 完成 CAN 启动、FIFO0 通知、RX 队列与 `CAN TX: id=... ide=... dlc=... data=...` 发送帧串口镜像；`Core/Src/app_legacy_rtos.c` 发送启动/周期/按键触发的自检帧并记录接收日志；`python tests/test_can_runtime_mode.py` 和 `python tests/test_can_tx_uart_logging.py` 于 2026-04-24 确认自检分支与 TX 日志仍存在。
- next-step: 如需回归自检，临时以 `APP_CAN_RUNTIME_MODE_LOOPBACK_SELF_TEST` 构建，并在目标板上抓取 `CAN self-test RX` 与 `CAN self-test stat` 日志，确认 `Trigger_KEY` 立即发送自检帧。
- last-updated: 2026-04-24

## Task: DroneCAN runtime path

- implemented: yes
- hardware-validated: blocked
- done: no
- priority: high
- blockers: 缺少真实 DroneCAN 总线、对端节点和消息抓包证据；2026-04-24 只完成默认 normal-mode 本地构建和主机侧源码检查，尚不能视作硬件验证。
- evidence: `Core/Inc/main.h` 默认将 `APP_CAN_RUNTIME_MODE` 设为 `APP_CAN_RUNTIME_MODE_DRONECAN`；`Core/Src/main.c` 在默认非 loopback 分支配置 `hcan.Init.Mode = CAN_MODE_NORMAL`；`Core/Src/can_if.c` 在 `HAL_CAN_AddTxMessage()` 成功后把发送帧打印到 USART1，格式为 `CAN TX: id=0x... ide=... dlc=... data=...`；`Core/Src/dronecan_node.c` 已集成 libcanard，支持 GetNodeInfo、ControlCommand、StatusFeedback、NodeStatus 和 EmergencyLaunch；`dsdl/com/demo/*.uavcan` 提供自定义消息；`Core/Src/app_legacy_rtos.c` 在非 loopback 模式下切入 DroneCAN 服务路径；`python tests/test_can_runtime_mode.py`、`python tests/test_can_tx_uart_logging.py`、`python tests/test_freertos_build_sources.py` 与 `make -j4` 于 2026-04-24 通过。
- next-step: 烧录默认 normal-mode 固件，在真实总线上验证 GetNodeInfo、heartbeat、ControlCommand 和 `Trigger_KEY` 的 EmergencyLaunch，并保存 USART1 `CAN TX:` 日志与 CAN 抓包进行对照。
- last-updated: 2026-04-24

## Task: CH224 I2C power negotiation

- implemented: yes
- hardware-validated: blocked
- done: no
- priority: medium
- blockers: 缺少 CH224 / PD 电源硬件与 I2C 实测日志，无法确认 20V 请求是否被真实接受。
- evidence: `Core/Src/ch224_i2c.c` 会探测 `0x22/0x23`、写入电压请求寄存器 `0x0A`、读取状态 `0x09` 与电流 `0x50`；`Core/Src/app_legacy_rtos.c` 周期输出 `ready/request/status` 日志。
- next-step: 连接 CH224 与 PD 电源，在串口日志和万用表/示波器上同时确认 20V 请求结果与 VBUS 变化。
- last-updated: 2026-04-23

## Task: GPS UART summary logging

- implemented: yes
- hardware-validated: blocked
- done: no
- priority: medium
- blockers: 缺少 GPS 模块或 NMEA 数据源与串口抓取，无法确认长时间运行时的 overflow 与 restart 行为；当前代码只在 GLL 分支调用 `app_legacy_log_gps_summary()`，若模块不输出 GLL 则可能完全没有 `GPS SUM`；此外 RMC 的 speed 字段会先写入 `speed_text`，而日志统一按 `km/h` 标注，直到 VTG 覆盖前都存在单位误标风险。
- evidence: `Core/Src/app_legacy_rtos.c` 通过 `HAL_UART_Receive_IT(&huart3, ...)` 接收 GPS 字节流，解析 RMC/VTG/GGA/GSA/GLL，并通过 USART1 输出 `GPS SUM` 汇总；`app_legacy_log_gps_summary()` 仅在 GLL 分支被调用；RMC 与 VTG 共用同一个 `speed_text` 缓冲，但日志固定打印 `km/h`；2026-04-24 现场现象为 Beitian 模块 TX LED 闪但 PPS LED 不闪，且旧 GPS 成功 hex 烧录后也失效，暂更偏向模块未定位/天线/供电/环境问题而不是当前固件改动。
- next-step: 先在开阔天空下等待冷启动并确认 PPS 开始闪烁，同时用 USB-TTL 直接抓模块 TX 的 NMEA；若模块 TX 正常，再核对模块 TX 到 MCU `MCU_GPS_RX`/USART3 PC11、共地、波特率 115200 和串口错误日志。
- last-updated: 2026-04-24

## Task: Aircraft presence detection

- implemented: yes
- hardware-validated: blocked
- done: no
- priority: medium
- blockers: No real-board ADC evidence yet for `RK_DET_1` (`PA1`) and `RK_DET_2` (`PB0`), so the 1.40V / 0.92V midpoint thresholds and 1Hz `uncertain` / `adc_error` logging behavior are still only host-verified.
- evidence: `Core/Inc/app_types.h` now exposes `aircraft_presence_sample_t` and `aircraft_presence_state_t`; `Core/Inc/aircraft_presence.h` and `Core/Src/aircraft_presence.c` implement dual-channel ADC reads on `ADC_CHANNEL_1` and `ADC_CHANNEL_8`; `Core/Src/app_legacy_rtos.c` now services aircraft presence before the CAN mode branch and emits stable `AIRCRAFT presence=... det1=... det2=...` logs at 1Hz, plus 1Hz `AIRCRAFT presence=uncertain ...` and `AIRCRAFT adc_error ...` logs; `python tests/test_aircraft_presence_contract.py`, `python tests/test_aircraft_presence_adc_logic.py`, `python tests/test_aircraft_presence_runtime_logging.py`, `python tests/test_can_runtime_mode.py`, and `make -j4` all passed on 2026-04-24.
- next-step: On target hardware, capture `RK_DET_1`/`RK_DET_2` voltages for both “aircraft absent” and “aircraft present” states, then confirm USART1 prints 1Hz stable voltage logs and state classification changes correctly.
- last-updated: 2026-04-24

## Task: RK control integration

- implemented: no
- hardware-validated: no
- done: no
- priority: low
- blockers: `rk_ctrl.c` 只有请求缓存骨架，当前 `Makefile` 未把它加入 `C_SOURCES`，运行时路径里也没有调用者和消费者；它和本次默认拉高 RK 供电脚是两个独立层次的问题。
- evidence: `Core/Src/rk_ctrl.c` 仅提供 `submit/fetch` 辅助函数；当前 `Makefile` 的 `C_SOURCES` 未包含 `Core/Src/rk_ctrl.c`。
- next-step: 先决定 RK 控制是否属于当前 bring-up 基线，再做编译接入与运行时集成。
- last-updated: 2026-04-23

## Notes 说明

- `tests/` 下现有 20 个 Python 主机侧检查文件，覆盖 boot proof、RK 供电脚默认配置、CAN runtime mode / TX UART logging、CH224、FreeRTOS、GPS、aircraft presence 等主题。本机 Python 环境仍缺少 `pytest` 模块，因此 focused scripts 继续直接用 `python` 执行。
- `python tests/test_aircraft_presence_runtime_logging.py`、`python tests/test_aircraft_presence_adc_logic.py`、`python tests/test_aircraft_presence_contract.py`、`python tests/test_can_runtime_mode.py`、`python tests/test_can_tx_uart_logging.py` 与 `make -j4` 已在 2026-04-24 通过，默认构建模式为 `APP_CAN_RUNTIME_MODE_DRONECAN` / `CAN_MODE_NORMAL`。
- 2026-04-24 逐个直接运行 `tests/*.py` 时，除既有的 `tests/test_freertos_config_static_alloc.py` 中 `configCHECK_FOR_STACK_OVERFLOW` 期望不匹配外，其余已执行脚本通过；该失败与本次 CAN 默认模式切换无关。
