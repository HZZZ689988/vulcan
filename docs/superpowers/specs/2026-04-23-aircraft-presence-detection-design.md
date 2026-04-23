# Aircraft Presence Detection Design

- Date: 2026-04-23
- Scope: STM32F103 aircraft presence detection using dual ADC inputs
- Related Files: `Core/Src/app_legacy_rtos.c`, `Core/Src/main.c`, `Core/Inc/main.h`, `Core/Inc/app_types.h`, `tests/`

## Goal

在现有 STM32F103 固件中新增“飞机在位检测”业务，使用两路 ADC 输入：

- `RK_DET_1` on `PA1`
- `RK_DET_2` on `PB0`

根据两路电压共同判断飞机是否在位。当前阶段只需要：

- 在业务循环中完成采样与状态判定；
- 通过串口输出“在位 / 不在位”的状态日志；
- 预留统一接口，供后续 CAN 发送直接复用。

本设计只处理固件实现与主机侧可验证结构，不把真实硬件验证混同为完成状态。

## Input Model

已知标称电压：

- Aircraft absent:
  - `DET1 = 1.65V`
  - `DET2 = 0.83V`
- Aircraft present:
  - `DET1 = 1.16V`
  - `DET2 = 1.01V`

由两组标称值取中点，得到首版判定阈值：

- `DET1 threshold = 1.40V`
- `DET2 threshold = 0.92V`

判定规则：

- `DET1 < 1.40V` and `DET2 > 0.92V` => `present`
- `DET1 > 1.40V` and `DET2 < 0.92V` => `absent`
- 其它组合 => `uncertain`

`uncertain` 不作为对外最终状态，而是保留上一次稳定状态，避免插拔过渡和 ADC 抖动导致状态翻转。

## Recommended Approach

采用“双 ADC 中点阈值 + 状态保持”方案。

理由：

- 两路信号方向相反，联合判断比单路阈值更稳；
- `DET2` 的两种状态间隔较小，直接硬切换更容易抖动；
- 当前只输出日志，但后续会接 CAN，状态稳定性应现在就建立；
- 实现复杂度低，适合作为当前阶段的首版业务逻辑。

不采用的方案：

- 双 ADC 单次阈值直接判定：实现简单，但容易抖动；
- 单 ADC 判定：浪费已有信号冗余，不利于后续扩展。

## Architecture

### 1. Measurement Layer

新增一个轻量 ADC 读取辅助层，负责：

- 触发 ADC1 顺序采样；
- 提取 `RK_DET_1` 和 `RK_DET_2` 的原始 ADC 值；
- 把原始值换算为毫伏或浮点电压；
- 输出统一测量快照结构。

该层不做业务判定，只负责采样和换算。

### 2. Decision Layer

新增飞机在位判定层，负责：

- 根据快照执行阈值判定；
- 输出本次原始判定：`present / absent / uncertain`；
- 维护“最近一次稳定状态”；
- 输出当前对外稳定状态：`present / absent / unknown_bootstrap`。

在系统刚启动、尚未出现第一个稳定状态前，允许内部处于 `unknown_bootstrap`，但日志应在首次稳定判断后输出正常状态。

### 3. Integration Layer

将业务挂入现有 `app_legacy_rtos.c` 周期循环，和 GPS / CH224 一样由任务态周期服务驱动。

该层负责：

- 周期触发采样与判定；
- 比较当前稳定状态与上一次已上报状态；
- 按两类日志策略输出串口日志：
  稳定状态日志用于 present/absent 首次建立和切换；
  异常日志用于 `uncertain` 或 ADC 采样失败，并按 1 秒节流；
- 为后续 CAN 使用暴露查询接口。

首版明确要求该 service 放在 `app_legacy_service_runtime()` 的 CAN 模式分支之前执行，
确保默认 loopback self-test 固件和后续 DroneCAN 固件都会运行飞机在位检测逻辑，
避免该特性只在某一种运行模式下生效。

## Data Structures

建议新增以下结构：

```c
typedef struct
{
  uint16_t det1_raw;
  uint16_t det2_raw;
  uint16_t det1_mv;
  uint16_t det2_mv;
} aircraft_presence_sample_t;

typedef enum
{
  AIRCRAFT_PRESENCE_UNKNOWN = 0,
  AIRCRAFT_PRESENCE_ABSENT,
  AIRCRAFT_PRESENCE_PRESENT,
} aircraft_presence_state_t;
```

建议新增以下接口：

- `bool aircraft_presence_sample(aircraft_presence_sample_t *out_sample);`
- `aircraft_presence_state_t aircraft_presence_get_state(void);`
- `bool aircraft_presence_get_last_sample(aircraft_presence_sample_t *out_sample);`

这样后续 CAN 层可以直接读取：

- 当前稳定状态
- 最近一次测量快照

而不必重新读 ADC 或复制判定逻辑。

## Data Flow

1. `app_legacy_rtos` 周期调用 presence service。
2. presence service 读取 ADC 快照。
3. 决策层根据双阈值产生 `present / absent / uncertain`。
4. 若结果为 `uncertain`，保持上次稳定状态。
5. 若稳定状态首次建立或发生变化，则通过 `log_uart()` 输出状态日志，并带上 `det1/det2` 电压值。
6. 若判定结果持续处于 `uncertain`，则按 1 秒一次输出异常日志，并带上当前 `det1/det2` 电压值。
7. 当前稳定状态和最近一次快照保存在模块静态上下文，供后续 CAN 查询。

## Logging Behavior

当前阶段日志目标是“可检查、不过度刷屏”。

日志策略：

- 初始化后首次得到稳定状态时输出一次状态日志；
- 之后仅在稳定状态变化时输出状态日志；
- 如果判定落入 `uncertain`，则视为异常状态，按 1 秒一次输出异常日志；
- 如果 ADC 采样失败，也按 1 秒一次输出异常日志；
- 所有状态/异常日志都带上两路检测电压值，便于后续现场核对。

日志格式建议：

- `AIRCRAFT presence=present det1=1160mV det2=1010mV`
- `AIRCRAFT presence=absent det1=1650mV det2=830mV`
- `AIRCRAFT presence=uncertain det1=1320mV det2=900mV`
- `AIRCRAFT adc_error det1=1160mV det2=1010mV`

其中：

- `present/absent` 属于稳定状态日志；
- `uncertain/adc_error` 属于异常日志；
- 异常日志要求在异常持续期间维持 1Hz 节流，而不是只打印一次。

## ADC Sampling Strategy

当前工程中 ADC1 已配置以下通道顺序：

1. `ADC_CHANNEL_1`  -> `RK_DET_1`
2. `ADC_CHANNEL_8`  -> `RK_DET_2`
3. `ADC_CHANNEL_9`  -> `Vbus_ADC`
4. `ADC_CHANNEL_14` -> `Temp2`
5. `ADC_CHANNEL_15` -> `Temp1`

实现时需要注意：

- 现有 `MX_ADC1_Init()` 中 `NbrOfConversion` 目前仍为 `1`，这与已配置的 5 个 rank 不一致；
- 首版实现明确采用“任务态逐通道切换 + 轮询读取”：
  先配置并读取 `ADC_CHANNEL_1` (`RK_DET_1`)，再配置并读取 `ADC_CHANNEL_8` (`RK_DET_2`)；
- 首版不修改当前 `ScanConvMode = ADC_SCAN_DISABLE` 和 `NbrOfConversion = 1` 的总体工作方式，
  以最小改动接入业务并降低对 `Vbus_ADC` / `Temp1` / `Temp2` 的连带影响；
- 后续若整个项目需要统一多通道序列采样，再单独做 ADC 架构整理，不并入本次业务实现；
- 首版业务优先目标是稳定读到 `RK_DET_1` 和 `RK_DET_2`，其它 ADC 通道不能被无意破坏。

## Error Handling

如果 ADC 采样失败：

- 不更新稳定状态；
- 不伪造 present/absent；
- 若已有最近一次成功快照，则按 1 秒一次输出 `adc_error` 日志，并带上最近一次 `det1/det2` 电压值；
- 若系统尚无任何成功快照，则也按 1 秒一次输出 `adc_error` 日志，但电压字段允许使用 `NA` 占位。

如果得到的电压不落入任一稳定区：

- 视为 `uncertain`；
- 保持上一次稳定状态；
- 不改变对外稳定状态；
- 在异常持续期间按 1 秒一次输出 `uncertain` 日志，并带上当前 `det1/det2` 电压值。

## Testing Strategy

### Host-side checks

新增主机侧回归检查，至少覆盖：

- presence service 已集成到 `app_legacy_rtos.c` 周期循环；
- presence service 在 loopback self-test 和 DroneCAN 两类运行路径下都不会被模式分支绕过；
- `RK_DET_1` / `RK_DET_2` 两路 ADC 输入被业务代码引用；
- 状态接口存在；
- 串口日志前缀存在；
- `uncertain` / `adc_error` 异常日志具备 1 秒节流设计；
- `present / absent` 判定阈值常量存在。

### Logic-focused checks

尽量把核心判定逻辑拆成可静态验证或小范围单元验证的辅助函数，以便检查：

- 明确 absent 样本会判定 absent；
- 明确 present 样本会判定 present；
- 中间区会保持上一次稳定状态。
- 异常持续期间只按 1Hz 频率发出 `uncertain` 或 `adc_error` 日志；
- 异常日志会携带 `det1/det2` 两路电压值，或在无成功采样历史时输出 `NA`。

### Hardware validation

真实完成仍需板级验证：

- absent 时是否稳定读到接近 `1.65V / 0.83V`
- present 时是否稳定读到接近 `1.16V / 1.01V`
- 插拔过渡期是否避免抖动刷日志

## Scope Boundaries

本次不做：

- CAN 报文发送实现
- 阈值自学习
- 滑动平均或复杂滤波
- 对其它 ADC 业务做大规模重构

本次只做“最小可用、可检查、便于后续挂 CAN”的版本。

## Acceptance Criteria

满足以下条件即可认为该特性“代码实现完成”：

- 周期业务中能读取 `RK_DET_1` 和 `RK_DET_2`；
- 能按双阈值规则得出稳定 present/absent 状态；
- 首次稳定状态和状态变化时会输出带 `det1/det2` 的串口日志；
- 当结果持续 `uncertain` 或 ADC 采样失败时，会按 1 秒一次输出异常日志；
- 提供后续 CAN 可复用的状态/快照查询接口；
- 相关主机侧检查通过；
- `make -j4` 通过。

但在没有真实板测记录前，不应把该功能标记为 `hardware-validated: yes` 或 `done: yes`。
