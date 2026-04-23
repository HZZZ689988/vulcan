# Aircraft Presence Detection Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build dual-ADC aircraft presence detection for `RK_DET_1`/`RK_DET_2`, emit stable present/absent UART logs, emit 1Hz throttled error logs with measured voltages, and leave reusable state/sample interfaces for future CAN reporting.

**Architecture:** Add a focused `aircraft_presence` module that owns ADC reads, mV conversion, threshold-based classification, and cached sample/state data. Keep UART logging policy in `app_legacy_rtos.c` so the runtime loop can enforce state-change logs for stable states and 1Hz throttling for `uncertain` or `adc_error` conditions in both loopback and DroneCAN runtime modes.

**Tech Stack:** STM32F1 HAL ADC APIs, existing FreeRTOS legacy runtime task, C headers under `Core/Inc`, C sources under `Core/Src`, Python contract tests under `tests/`, GNU Make cross-build via `make -j4`.

---

## File Map

- Create: `Core/Inc/aircraft_presence.h`
  Responsibility: aircraft presence public API for sampling, state query, reset, and uncertainty classification.
- Create: `Core/Src/aircraft_presence.c`
  Responsibility: ADC channel switching, raw/mV conversion, dual-threshold classification, cached last sample, cached stable state.
- Modify: `Core/Inc/app_types.h`
  Responsibility: shared `aircraft_presence_sample_t` and `aircraft_presence_state_t` types for future CAN reuse.
- Modify: `Core/Src/app_legacy_rtos.c`
  Responsibility: periodic service call, stable-state UART logging, 1Hz throttled `uncertain`/`adc_error` UART logging, startup reset.
- Modify: `Makefile`
  Responsibility: add `Core/Src/aircraft_presence.c` to `C_SOURCES`.
- Create: `tests/test_aircraft_presence_contract.py`
  Responsibility: verify shared types, public API declarations, and build-source wiring.
- Create: `tests/test_aircraft_presence_adc_logic.py`
  Responsibility: verify HAL ADC sampling flow, threshold constants, and state-cache helpers exist in the new module.
- Create: `tests/test_aircraft_presence_runtime_logging.py`
  Responsibility: verify runtime integration, call order, 1Hz throttling, and required log strings exist.
- Modify: `docs/project-status.md`
  Responsibility: add aircraft presence implementation status and blockers to project summary.
- Modify: `docs/tasks/board-bringup-status.md`
  Responsibility: add an `Aircraft presence detection` task with honest `implemented` vs `hardware-validated` state.
- Modify: `docs/verification/board-bringup-bringup.md`
  Responsibility: add local verification evidence and note missing real-board ADC validation.
- Modify: `docs/templates/session-handoff-prompt.md`
  Responsibility: mention new aircraft presence feature and remaining board-level validation work for the next session.

### Task 1: Lock The Public Contract And Build Wiring

**Files:**
- Create: `tests/test_aircraft_presence_contract.py`
- Create: `Core/Inc/aircraft_presence.h`
- Create: `Core/Src/aircraft_presence.c`
- Modify: `Core/Inc/app_types.h`
- Modify: `Makefile`

- [ ] **Step 1: Write the failing contract test**

```python
#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]

def read_text(path: pathlib.Path) -> str:
    if not path.exists():
        return ""
    return path.read_text(encoding="utf-8", errors="replace")

APP_TYPES = read_text(ROOT / "Core/Inc/app_types.h")
HEADER = read_text(ROOT / "Core/Inc/aircraft_presence.h")
SOURCE = read_text(ROOT / "Core/Src/aircraft_presence.c")
MAKEFILE = read_text(ROOT / "Makefile")

CHECKS = [
    (
        re.search(r"typedef\s+struct\s*\{[\s\S]*det1_raw[\s\S]*det2_raw[\s\S]*det1_mv[\s\S]*det2_mv[\s\S]*\}\s*aircraft_presence_sample_t\s*;", APP_TYPES),
        "aircraft_presence_sample_t fields exist",
    ),
    (
        re.search(r"typedef\s+enum\s*\{[\s\S]*AIRCRAFT_PRESENCE_UNKNOWN[\s\S]*AIRCRAFT_PRESENCE_ABSENT[\s\S]*AIRCRAFT_PRESENCE_PRESENT[\s\S]*\}\s*aircraft_presence_state_t\s*;", APP_TYPES),
        "aircraft_presence_state_t values exist",
    ),
    (
        re.search(r"bool\s+aircraft_presence_sample\s*\(\s*aircraft_presence_sample_t\s*\*\s*out_sample\s*\)\s*;", HEADER),
        "aircraft_presence_sample declaration exists",
    ),
    (
        re.search(r"aircraft_presence_state_t\s+aircraft_presence_update\s*\(\s*const\s+aircraft_presence_sample_t\s*\*\s*sample\s*\)\s*;", HEADER),
        "aircraft_presence_update declaration exists",
    ),
    (
        re.search(r"aircraft_presence_state_t\s+aircraft_presence_get_state\s*\(\s*void\s*\)\s*;", HEADER),
        "aircraft_presence_get_state declaration exists",
    ),
    (
        re.search(r"bool\s+aircraft_presence_get_last_sample\s*\(\s*aircraft_presence_sample_t\s*\*\s*out_sample\s*\)\s*;", HEADER),
        "aircraft_presence_get_last_sample declaration exists",
    ),
    (
        re.search(r"void\s+aircraft_presence_reset\s*\(\s*\)\s*;", HEADER),
        "aircraft_presence_reset declaration exists",
    ),
    (
        re.search(r"bool\s+aircraft_presence_is_uncertain_sample\s*\(\s*const\s+aircraft_presence_sample_t\s*\*\s*sample\s*\)\s*;", HEADER),
        "aircraft_presence_is_uncertain_sample declaration exists",
    ),
    (
        re.search(r"Core/Src/aircraft_presence\.c", MAKEFILE),
        "Makefile includes aircraft_presence.c",
    ),
    (
        re.search(r"#include\s+\"aircraft_presence\.h\"", SOURCE),
        "aircraft_presence.c includes its public header",
    ),
]

failed = [desc for ok, desc in CHECKS if ok is None]
for ok, desc in CHECKS:
    if ok is not None:
        print(f"[PASS] {desc}")

if failed:
    for desc in failed:
        print(f"[FAIL] Missing {desc}")
    sys.exit(1)

print("Aircraft presence contract checks passed.")
```

- [ ] **Step 2: Run the contract test and verify RED**

Run: `python tests/test_aircraft_presence_contract.py`

Expected: FAIL because `Core/Inc/aircraft_presence.h`, `Core/Src/aircraft_presence.c`, the new app types, and the Makefile entry do not exist yet.

- [ ] **Step 3: Write the minimal public contract and build wiring**

`Core/Inc/app_types.h`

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

`Core/Inc/aircraft_presence.h`

```c
#ifndef AIRCRAFT_PRESENCE_H
#define AIRCRAFT_PRESENCE_H

#include "app_types.h"

#include <stdbool.h>
#include <stdint.h>

bool aircraft_presence_sample(aircraft_presence_sample_t *out_sample);
aircraft_presence_state_t aircraft_presence_update(const aircraft_presence_sample_t *sample);
aircraft_presence_state_t aircraft_presence_get_state(void);
bool aircraft_presence_get_last_sample(aircraft_presence_sample_t *out_sample);
void aircraft_presence_reset(void);
bool aircraft_presence_is_uncertain_sample(const aircraft_presence_sample_t *sample);

#endif /* AIRCRAFT_PRESENCE_H */
```

`Core/Src/aircraft_presence.c`

```c
#include "aircraft_presence.h"

#include "main.h"

#include <string.h>

static aircraft_presence_state_t s_aircraft_presence_state = AIRCRAFT_PRESENCE_UNKNOWN;
static aircraft_presence_sample_t s_aircraft_presence_last_sample = {0};
static bool s_aircraft_presence_last_sample_valid = false;

bool aircraft_presence_sample(aircraft_presence_sample_t *out_sample)
{
  (void)out_sample;
  return false;
}

aircraft_presence_state_t aircraft_presence_update(const aircraft_presence_sample_t *sample)
{
  (void)sample;
  return s_aircraft_presence_state;
}

aircraft_presence_state_t aircraft_presence_get_state(void)
{
  return s_aircraft_presence_state;
}

bool aircraft_presence_get_last_sample(aircraft_presence_sample_t *out_sample)
{
  if ((out_sample == NULL) || !s_aircraft_presence_last_sample_valid)
  {
    return false;
  }

  *out_sample = s_aircraft_presence_last_sample;
  return true;
}

void aircraft_presence_reset(void)
{
  s_aircraft_presence_state = AIRCRAFT_PRESENCE_UNKNOWN;
  s_aircraft_presence_last_sample_valid = false;
  (void)memset(&s_aircraft_presence_last_sample, 0, sizeof(s_aircraft_presence_last_sample));
}

bool aircraft_presence_is_uncertain_sample(const aircraft_presence_sample_t *sample)
{
  (void)sample;
  return false;
}
```

`Makefile`

```make
Core/Src/log_uart.c \
Core/Src/aircraft_presence.c \
Core/Src/app_legacy_rtos.c \
```

- [ ] **Step 4: Run the contract test and verify GREEN**

Run: `python tests/test_aircraft_presence_contract.py`

Expected: PASS with `Aircraft presence contract checks passed.`

- [ ] **Step 5: Commit the contract scaffold**

```bash
git add Core/Inc/app_types.h Core/Inc/aircraft_presence.h Core/Src/aircraft_presence.c Makefile tests/test_aircraft_presence_contract.py
git commit -m "feat(aircraft): add presence module contract"
```

### Task 2: Implement ADC Sampling And Stable Classification

**Files:**
- Modify: `Core/Src/aircraft_presence.c`
- Create: `tests/test_aircraft_presence_adc_logic.py`

- [ ] **Step 1: Write the failing ADC logic contract test**

```python
#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "Core/Src/aircraft_presence.c").read_text(encoding="utf-8", errors="replace")

CHECKS = [
    (
        re.search(r"#define\s+AIRCRAFT_PRESENCE_DET1_THRESHOLD_MV\s+1400U\b", SOURCE),
        "DET1 midpoint threshold is 1400mV",
    ),
    (
        re.search(r"#define\s+AIRCRAFT_PRESENCE_DET2_THRESHOLD_MV\s+920U\b", SOURCE),
        "DET2 midpoint threshold is 920mV",
    ),
    (
        re.search(r"ADC_CHANNEL_1", SOURCE),
        "RK_DET_1 ADC channel is referenced",
    ),
    (
        re.search(r"ADC_CHANNEL_8", SOURCE),
        "RK_DET_2 ADC channel is referenced",
    ),
    (
        re.search(r"HAL_ADC_ConfigChannel", SOURCE),
        "ADC channel switching uses HAL_ADC_ConfigChannel",
    ),
    (
        re.search(r"HAL_ADC_Start", SOURCE),
        "ADC conversion starts through HAL_ADC_Start",
    ),
    (
        re.search(r"HAL_ADC_PollForConversion", SOURCE),
        "ADC conversion waits through HAL_ADC_PollForConversion",
    ),
    (
        re.search(r"HAL_ADC_GetValue", SOURCE),
        "ADC raw value is read through HAL_ADC_GetValue",
    ),
    (
        re.search(r"static\s+bool\s+aircraft_presence_read_channel_mv\s*\(", SOURCE),
        "per-channel ADC helper exists",
    ),
    (
        re.search(r"static\s+aircraft_presence_state_t\s+aircraft_presence_classify_sample\s*\(", SOURCE),
        "classification helper exists",
    ),
    (
        re.search(r"if\s*\(\s*\(sample->det1_mv\s*<\s*AIRCRAFT_PRESENCE_DET1_THRESHOLD_MV\)\s*&&\s*\(sample->det2_mv\s*>\s*AIRCRAFT_PRESENCE_DET2_THRESHOLD_MV\)\s*\)", SOURCE),
        "present rule is implemented",
    ),
    (
        re.search(r"if\s*\(\s*\(sample->det1_mv\s*>\s*AIRCRAFT_PRESENCE_DET1_THRESHOLD_MV\)\s*&&\s*\(sample->det2_mv\s*<\s*AIRCRAFT_PRESENCE_DET2_THRESHOLD_MV\)\s*\)", SOURCE),
        "absent rule is implemented",
    ),
    (
        re.search(r"s_aircraft_presence_last_sample_valid\s*=\s*true\s*;", SOURCE),
        "last-sample cache is updated on successful sampling",
    ),
]

failed = [desc for ok, desc in CHECKS if ok is None]
for ok, desc in CHECKS:
    if ok is not None:
        print(f"[PASS] {desc}")

if failed:
    for desc in failed:
        print(f"[FAIL] Missing {desc}")
    sys.exit(1)

print("Aircraft presence ADC logic checks passed.")
```

- [ ] **Step 2: Run the ADC logic contract test and verify RED**

Run: `python tests/test_aircraft_presence_adc_logic.py`

Expected: FAIL because thresholds, ADC read helpers, and classification logic are still stubbed out.

- [ ] **Step 3: Write the minimal ADC and classification implementation**

`Core/Src/aircraft_presence.c`

```c
#include "aircraft_presence.h"

#include "main.h"

#include <string.h>

#define AIRCRAFT_PRESENCE_DET1_THRESHOLD_MV 1400U
#define AIRCRAFT_PRESENCE_DET2_THRESHOLD_MV 920U
#define AIRCRAFT_PRESENCE_ADC_REF_MV       3300U
#define AIRCRAFT_PRESENCE_ADC_MAX_COUNT    4095U
#define AIRCRAFT_PRESENCE_ADC_TIMEOUT_MS   10U

extern ADC_HandleTypeDef hadc1;

static aircraft_presence_state_t s_aircraft_presence_state = AIRCRAFT_PRESENCE_UNKNOWN;
static aircraft_presence_sample_t s_aircraft_presence_last_sample = {0};
static bool s_aircraft_presence_last_sample_valid = false;

static uint16_t aircraft_presence_raw_to_mv(uint32_t raw_value)
{
  return (uint16_t)((raw_value * AIRCRAFT_PRESENCE_ADC_REF_MV) / AIRCRAFT_PRESENCE_ADC_MAX_COUNT);
}

static bool aircraft_presence_read_channel_mv(uint32_t channel,
                                              uint32_t rank,
                                              uint16_t *out_raw,
                                              uint16_t *out_mv)
{
  ADC_ChannelConfTypeDef sConfig = {0};
  uint32_t raw_value;

  if ((out_raw == NULL) || (out_mv == NULL))
  {
    return false;
  }

  sConfig.Channel = channel;
  sConfig.Rank = rank;
  sConfig.SamplingTime = ADC_SAMPLETIME_55CYCLES_5;

  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    return false;
  }

  if (HAL_ADC_Start(&hadc1) != HAL_OK)
  {
    return false;
  }

  if (HAL_ADC_PollForConversion(&hadc1, AIRCRAFT_PRESENCE_ADC_TIMEOUT_MS) != HAL_OK)
  {
    (void)HAL_ADC_Stop(&hadc1);
    return false;
  }

  raw_value = HAL_ADC_GetValue(&hadc1);
  (void)HAL_ADC_Stop(&hadc1);

  *out_raw = (uint16_t)raw_value;
  *out_mv = aircraft_presence_raw_to_mv(raw_value);
  return true;
}

static aircraft_presence_state_t aircraft_presence_classify_sample(const aircraft_presence_sample_t *sample)
{
  if (sample == NULL)
  {
    return AIRCRAFT_PRESENCE_UNKNOWN;
  }

  if ((sample->det1_mv < AIRCRAFT_PRESENCE_DET1_THRESHOLD_MV) &&
      (sample->det2_mv > AIRCRAFT_PRESENCE_DET2_THRESHOLD_MV))
  {
    return AIRCRAFT_PRESENCE_PRESENT;
  }

  if ((sample->det1_mv > AIRCRAFT_PRESENCE_DET1_THRESHOLD_MV) &&
      (sample->det2_mv < AIRCRAFT_PRESENCE_DET2_THRESHOLD_MV))
  {
    return AIRCRAFT_PRESENCE_ABSENT;
  }

  return AIRCRAFT_PRESENCE_UNKNOWN;
}

bool aircraft_presence_sample(aircraft_presence_sample_t *out_sample)
{
  aircraft_presence_sample_t sample = {0};

  if (out_sample == NULL)
  {
    return false;
  }

  if (!aircraft_presence_read_channel_mv(ADC_CHANNEL_1,
                                         ADC_REGULAR_RANK_1,
                                         &sample.det1_raw,
                                         &sample.det1_mv))
  {
    return false;
  }

  if (!aircraft_presence_read_channel_mv(ADC_CHANNEL_8,
                                         ADC_REGULAR_RANK_1,
                                         &sample.det2_raw,
                                         &sample.det2_mv))
  {
    return false;
  }

  s_aircraft_presence_last_sample = sample;
  s_aircraft_presence_last_sample_valid = true;
  *out_sample = sample;
  return true;
}

aircraft_presence_state_t aircraft_presence_update(const aircraft_presence_sample_t *sample)
{
  aircraft_presence_state_t classified_state;

  if (sample == NULL)
  {
    return s_aircraft_presence_state;
  }

  classified_state = aircraft_presence_classify_sample(sample);
  if (classified_state != AIRCRAFT_PRESENCE_UNKNOWN)
  {
    s_aircraft_presence_state = classified_state;
  }

  return s_aircraft_presence_state;
}

bool aircraft_presence_is_uncertain_sample(const aircraft_presence_sample_t *sample)
{
  return aircraft_presence_classify_sample(sample) == AIRCRAFT_PRESENCE_UNKNOWN;
}
```

- [ ] **Step 4: Run the ADC logic checks and verify GREEN**

Run:

```bash
python tests/test_aircraft_presence_contract.py
python tests/test_aircraft_presence_adc_logic.py
```

Expected: both PASS.

- [ ] **Step 5: Commit the ADC logic**

```bash
git add Core/Src/aircraft_presence.c tests/test_aircraft_presence_adc_logic.py
git commit -m "feat(aircraft): add adc sampling and classification"
```

### Task 3: Integrate Runtime Logging And 1Hz Error Throttling

**Files:**
- Modify: `Core/Src/app_legacy_rtos.c`
- Create: `tests/test_aircraft_presence_runtime_logging.py`

- [ ] **Step 1: Write the failing runtime integration test**

```python
#!/usr/bin/env python3
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
APP_RTOS = (ROOT / "Core/Src/app_legacy_rtos.c").read_text(encoding="utf-8", errors="replace")

CHECKS = [
    (
        re.search(r"#include\s+\"aircraft_presence\.h\"", APP_RTOS),
        "legacy RTOS includes aircraft presence header",
    ),
    (
        re.search(r"#define\s+APP_AIRCRAFT_PRESENCE_ERROR_LOG_PERIOD_MS\s+1000U\b", APP_RTOS),
        "1Hz aircraft error log period macro exists",
    ),
    (
        re.search(r"static\s+void\s+app_legacy_service_aircraft_presence\s*\(\s*void\s*\)", APP_RTOS),
        "aircraft presence service helper exists",
    ),
    (
        re.search(r"aircraft_presence_reset\s*\(\s*\)\s*;", APP_RTOS),
        "legacy init resets aircraft presence state",
    ),
    (
        re.search(r"app_legacy_service_aircraft_presence\s*\(\s*\)\s*;\s*\r?\n\s*if\s*\(\s*app_legacy_is_loopback_self_test_mode\s*\(\s*\)\s*\)", APP_RTOS),
        "aircraft presence service runs before CAN mode branch",
    ),
    (
        re.search(r"AIRCRAFT\s+presence=%s\s+det1=%umV\s+det2=%umV", APP_RTOS),
        "stable-state log format includes both voltages",
    ),
    (
        re.search(r"AIRCRAFT\s+presence=uncertain\s+det1=%umV\s+det2=%umV", APP_RTOS),
        "uncertain log format includes both voltages",
    ),
    (
        re.search(r"AIRCRAFT\s+adc_error\s+det1=", APP_RTOS),
        "adc_error log format includes both voltage fields",
    ),
    (
        re.search(r"\(\s*now_tick\s*-\s*s_aircraft_presence_last_error_log_tick\s*\)\s*>=\s*APP_AIRCRAFT_PRESENCE_ERROR_LOG_PERIOD_MS", APP_RTOS),
        "error logging is throttled to 1Hz",
    ),
]

failed = [desc for ok, desc in CHECKS if ok is None]
for ok, desc in CHECKS:
    if ok is not None:
        print(f"[PASS] {desc}")

if failed:
    for desc in failed:
        print(f"[FAIL] Missing {desc}")
    sys.exit(1)

print("Aircraft presence runtime logging checks passed.")
```

- [ ] **Step 2: Run the runtime integration test and verify RED**

Run: `python tests/test_aircraft_presence_runtime_logging.py`

Expected: FAIL because the legacy RTOS runtime does not yet call the aircraft presence module or emit the new log lines.

- [ ] **Step 3: Write the minimal runtime integration**

`Core/Src/app_legacy_rtos.c`

```c
#include "aircraft_presence.h"

#define APP_AIRCRAFT_PRESENCE_ERROR_LOG_PERIOD_MS 1000U

typedef enum
{
  APP_AIRCRAFT_ERROR_NONE = 0,
  APP_AIRCRAFT_ERROR_UNCERTAIN,
  APP_AIRCRAFT_ERROR_ADC,
} app_aircraft_error_kind_t;

static aircraft_presence_state_t s_aircraft_presence_last_reported_state = AIRCRAFT_PRESENCE_UNKNOWN;
static uint32_t s_aircraft_presence_last_error_log_tick = 0U;
static app_aircraft_error_kind_t s_aircraft_presence_last_error_kind = APP_AIRCRAFT_ERROR_NONE;
static bool s_aircraft_presence_error_tick_valid = false;

static void app_legacy_service_aircraft_presence(void);
static void app_legacy_log_aircraft_presence_state(aircraft_presence_state_t state,
                                                   const aircraft_presence_sample_t *sample);
static void app_legacy_log_aircraft_presence_uncertain(const aircraft_presence_sample_t *sample);
static void app_legacy_log_aircraft_presence_adc_error(const aircraft_presence_sample_t *sample,
                                                       bool sample_valid);
static bool app_legacy_should_log_aircraft_error(uint32_t now_tick,
                                                 app_aircraft_error_kind_t error_kind);
```

`app_legacy_init()` additions

```c
  s_aircraft_presence_last_reported_state = AIRCRAFT_PRESENCE_UNKNOWN;
  s_aircraft_presence_last_error_log_tick = 0U;
  s_aircraft_presence_last_error_kind = APP_AIRCRAFT_ERROR_NONE;
  s_aircraft_presence_error_tick_valid = false;
  aircraft_presence_reset();
```

`app_legacy_service_runtime()` call order

```c
static void app_legacy_service_runtime(void)
{
  app_legacy_service_gps();
  app_legacy_service_ch224();
  app_legacy_service_aircraft_presence();

  if (app_legacy_is_loopback_self_test_mode())
  {
    app_legacy_run_self_test_tx();
    app_legacy_process_self_test_rx();
    return;
  }

  dronecan_process_rx();
  dronecan_flush_tx();
  app_legacy_run_periodic();
}
```

`app_legacy_service_aircraft_presence()` core behavior

```c
static void app_legacy_service_aircraft_presence(void)
{
  aircraft_presence_sample_t sample = {0};
  uint32_t now_tick = HAL_GetTick();
  bool sample_valid;
  bool last_sample_valid;

  sample_valid = aircraft_presence_sample(&sample);
  if (!sample_valid)
  {
    last_sample_valid = aircraft_presence_get_last_sample(&sample);
    if (app_legacy_should_log_aircraft_error(now_tick, APP_AIRCRAFT_ERROR_ADC))
    {
      app_legacy_log_aircraft_presence_adc_error(&sample, last_sample_valid);
    }
    return;
  }

  if (aircraft_presence_is_uncertain_sample(&sample))
  {
    if (app_legacy_should_log_aircraft_error(now_tick, APP_AIRCRAFT_ERROR_UNCERTAIN))
    {
      app_legacy_log_aircraft_presence_uncertain(&sample);
    }
    (void)aircraft_presence_update(&sample);
    return;
  }

  s_aircraft_presence_last_error_kind = APP_AIRCRAFT_ERROR_NONE;
  s_aircraft_presence_error_tick_valid = false;

  if (aircraft_presence_update(&sample) != s_aircraft_presence_last_reported_state)
  {
    s_aircraft_presence_last_reported_state = aircraft_presence_get_state();
    app_legacy_log_aircraft_presence_state(s_aircraft_presence_last_reported_state, &sample);
  }
}
```

`app_legacy_should_log_aircraft_error()` and log format

```c
static bool app_legacy_should_log_aircraft_error(uint32_t now_tick,
                                                 app_aircraft_error_kind_t error_kind)
{
  if ((s_aircraft_presence_last_error_kind != error_kind) ||
      !s_aircraft_presence_error_tick_valid)
  {
    s_aircraft_presence_last_error_kind = error_kind;
    s_aircraft_presence_last_error_log_tick = now_tick;
    s_aircraft_presence_error_tick_valid = true;
    return true;
  }

  if ((now_tick - s_aircraft_presence_last_error_log_tick) >=
      APP_AIRCRAFT_PRESENCE_ERROR_LOG_PERIOD_MS)
  {
    s_aircraft_presence_last_error_log_tick = now_tick;
    return true;
  }

  return false;
}

static void app_legacy_log_aircraft_presence_state(aircraft_presence_state_t state,
                                                   const aircraft_presence_sample_t *sample)
{
  char line[96];
  const char *state_text = (state == AIRCRAFT_PRESENCE_PRESENT) ? "present" : "absent";

  snprintf(line,
           sizeof(line),
           "AIRCRAFT presence=%s det1=%umV det2=%umV\r\n",
           state_text,
           sample->det1_mv,
           sample->det2_mv);
  log_uart(line);
}

static void app_legacy_log_aircraft_presence_uncertain(const aircraft_presence_sample_t *sample)
{
  char line[96];

  snprintf(line,
           sizeof(line),
           "AIRCRAFT presence=uncertain det1=%umV det2=%umV\r\n",
           sample->det1_mv,
           sample->det2_mv);
  log_uart(line);
}

static void app_legacy_log_aircraft_presence_adc_error(const aircraft_presence_sample_t *sample,
                                                       bool sample_valid)
{
  char line[96];

  if (!sample_valid)
  {
    log_uart("AIRCRAFT adc_error det1=NA det2=NA\r\n");
    return;
  }

  snprintf(line,
           sizeof(line),
           "AIRCRAFT adc_error det1=%umV det2=%umV\r\n",
           sample->det1_mv,
           sample->det2_mv);
  log_uart(line);
}
```

- [ ] **Step 4: Run focused runtime checks and verify GREEN**

Run:

```bash
python tests/test_aircraft_presence_contract.py
python tests/test_aircraft_presence_adc_logic.py
python tests/test_aircraft_presence_runtime_logging.py
python tests/test_freertos_build_sources.py
```

Expected: all PASS.

- [ ] **Step 5: Commit the runtime integration**

```bash
git add Core/Src/app_legacy_rtos.c tests/test_aircraft_presence_runtime_logging.py
git commit -m "feat(aircraft): integrate presence logging into runtime"
```

### Task 4: Update Bring-Up Docs And Run Final Verification

**Files:**
- Modify: `docs/project-status.md`
- Modify: `docs/tasks/board-bringup-status.md`
- Modify: `docs/verification/board-bringup-bringup.md`
- Modify: `docs/templates/session-handoff-prompt.md`

- [ ] **Step 1: Update the project and task docs with honest status**

Add these facts to the docs:

- Aircraft presence detection is `implemented: yes`.
- Aircraft presence detection is `hardware-validated: blocked`.
- Evidence includes:
  - `tests/test_aircraft_presence_contract.py`
  - `tests/test_aircraft_presence_adc_logic.py`
  - `tests/test_aircraft_presence_runtime_logging.py`
  - `make -j4`
- Remaining hardware validation includes:
  - verify absent readings near `1.65V / 0.83V`
  - verify present readings near `1.16V / 1.01V`
  - verify 1Hz `uncertain` / `adc_error` logs on real hardware

- [ ] **Step 2: Verify the new docs mention the feature**

Run:

```bash
rg -n "aircraft presence|飞机在位|RK_DET_1|RK_DET_2|uncertain|adc_error" docs/project-status.md docs/tasks/board-bringup-status.md docs/verification/board-bringup-bringup.md docs/templates/session-handoff-prompt.md
```

Expected: matching lines in all four docs.

- [ ] **Step 3: Run the final local verification set**

Run:

```bash
python tests/test_aircraft_presence_contract.py
python tests/test_aircraft_presence_adc_logic.py
python tests/test_aircraft_presence_runtime_logging.py
python tests/test_freertos_build_sources.py
make -j4
```

Expected:

- all four Python scripts PASS;
- `make -j4` exits `0`;
- build emits updated `build/CAN_TEST_1.elf`, `.hex`, and `.bin`;
- no claim of hardware validation is made without real board evidence.

- [ ] **Step 4: Commit the docs and verification evidence**

```bash
git add docs/project-status.md docs/tasks/board-bringup-status.md docs/verification/board-bringup-bringup.md docs/templates/session-handoff-prompt.md
git commit -m "docs(bringup): record aircraft presence status"
```
