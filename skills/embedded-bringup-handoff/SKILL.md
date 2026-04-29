---
name: embedded-bringup-handoff
description: Use when working on embedded firmware, embedded Linux, or Android board bring-up where implementation status, hardware validation, logs, blockers, or daily summaries must remain accurate and resumable across sessions.
---

# Embedded Bring-Up Handoff

## Overview

Use this skill to keep embedded and board bring-up work resumable across AI sessions. Separate implementation state, hardware validation state, work logs, and human-facing summaries.

Core rule: code existing in the repo does not automatically mean the task is done.

## Quick Start

1. Confirm the repository is embedded firmware, embedded Linux, Android board support, or hardware-gated bring-up. If unsure, read `references/repo-detection.md`.
2. Read existing handoff docs before changing state: `AGENTS.md`, `docs/project-status.md`, relevant `docs/tasks/*.md`, relevant `docs/verification/*.md`, latest `docs/work-log/*.md`, and latest `docs/reports/*.md` when present.
3. If docs are missing, create the minimum useful set with `references/document-blueprints.md` and templates under `assets/templates/`.
4. Track task state with `implemented`, `hardware-validated`, and `done`. Read `references/status-rules.md` when state is ambiguous.
5. Append timestamped work-log entries when work changes code, config, verification state, project direction, or blockers. Read `references/work-log-rules.md` before adding or summarizing logs.
6. When the user asks for 今日总结, daily summary, or a report, write `docs/reports/YYYY-MM-DD-summary.md` from the work log, task docs, verification docs, and project status.
7. Before ending the session, update docs first and only then summarize in chat.

## When To Use

Use this skill when any of these are true:

- Firmware, kernel, Android, driver, HAL, RTOS, board support, or hardware-facing application work depends on real hardware validation.
- The repo contains embedded signals such as `.ioc`, `Core/Src`, HAL, RTOS, device tree, AOSP `Android.bp`, vendor/device trees, kernel config, init scripts, sepolicy, or board-specific scripts.
- Work involves ADC, CAN, UART, SPI, I2C, GPIO, power, boot, WLAN, Ethernet, UDP networking, native Android tools, or board-level diagnostics.
- The user wants later sessions to continue bring-up work without losing current status, blockers, commands, logs, or hardware evidence.
- The user asks for a daily report, 今日总结, work log, handoff, or project status update for hardware-gated work.

Do not use this skill for:

- Pure web, backend, or desktop projects with no hardware bring-up concerns.
- One-off notes where no continuation workflow is needed.
- Repositories that already have a complete, trusted handoff system and the user only wants a tiny local edit.

## Workflow

### 1. Confirm Embedded Or Board Context

- Start from the user's current scope.
- Inspect the repo for embedded firmware or board-support signals.
- If the context is unclear, read `references/repo-detection.md`.
- Choose the active feature from the user's request first, not from every peripheral present in the repo.

### 2. Read Before You Write

When files exist, read them in this order:

- `AGENTS.md`
- `docs/project-status.md`
- relevant `docs/tasks/*.md`
- relevant `docs/verification/*.md`
- latest relevant `docs/work-log/*.md`
- latest relevant `docs/reports/*.md`
- `docs/templates/session-handoff-prompt.md`

Update existing docs instead of replacing them.

### 3. Bootstrap Missing Docs

Create only the minimum useful docs for the current scope:

- `AGENTS.md`
- `docs/project-status.md`
- one active feature status doc such as `docs/tasks/<feature>-status.md`
- one matching bring-up doc such as `docs/verification/<feature>-bringup.md`
- today's work log, `docs/work-log/YYYY-MM-DD.md`, when doing state-changing work
- `docs/templates/session-handoff-prompt.md`

Create `docs/reports/YYYY-MM-DD-summary.md` only when the user asks for a daily summary or report.

Use `references/document-blueprints.md` and templates under `assets/templates/`. Replace placeholders with real project evidence.

### 4. Keep Status Honest

Use the status model from `references/status-rules.md`:

- `implemented`: `yes | no | blocked`
- `hardware-validated`: `yes | no | blocked`
- `done`: `yes | no`

Task status and verification docs are the source of truth for completion. Work logs are process evidence. Daily summaries are human-facing reports.

### 5. Maintain Work Logs

Append a timestamped entry to `docs/work-log/YYYY-MM-DD.md` when work changes code, config, task state, verification state, blocker state, or project direction.

Each entry should record:

- time and timezone;
- project or feature;
- work type;
- files changed;
- commands run;
- evidence gathered;
- result;
- remaining open items or blockers.

Do not use logs as a substitute for updating task status or verification docs.

### 6. Write Daily Summaries On Request

When the user asks for 今日总结, daily summary, report, or a stage-end summary:

- read today's work log first;
- read relevant task and verification docs;
- write or update `docs/reports/YYYY-MM-DD-summary.md`;
- split content into completed, still in progress, blocked, hardware validation, files updated, and next-session start;
- update `docs/project-status.md` if focus, blockers, or latest summary changed.

### 7. Close The Session

Before ending a work session:

- update task docs when task state changed;
- update verification docs when validation happened or failed;
- append or update today's work log when meaningful work occurred;
- write the daily summary if the user requested it;
- update `docs/project-status.md` when focus, blockers, latest log, or latest summary changed;
- only then summarize in chat.

If code changed but docs did not, the handoff is incomplete.

## Embedded Bring-Up Rules

- Prefer direct evidence from code, tests, logs, macros, init functions, commands, measurements, and commit context over guesses.
- If hardware access is missing, mark validation state honestly instead of forcing completion.
- If validation happened on real hardware, record board, firmware/build, wiring, command, log, measurement, and result when available.
- If loopback, simulation, emulator, or host-only tests pass, do not count that as real hardware validation unless the user explicitly wants that counted.
- If existing docs conflict with repo evidence, update the docs with a short evidence note and keep status conservative.
- For Android/Linux board work, separate kernel, userspace, HAL/vendor, app, and shell-script evidence when possible.

## Resource Map

- `references/repo-detection.md`
  - Read when deciding whether the repo is embedded/board bring-up and what the active feature scope likely is.
- `references/document-blueprints.md`
  - Read when creating or refreshing handoff docs.
- `references/status-rules.md`
  - Read when deciding `implemented`, `hardware-validated`, `done`, evidence strength, or blockers.
- `references/work-log-rules.md`
  - Read when appending work logs or generating daily summaries.
- `assets/templates/*.template`
  - Use as starting points. Replace placeholders with real project values and remove unused sections.

## Output Expectations

Generated project docs should use:

- Chinese explanatory prose where helpful for the human user;
- stable English field names for status tracking and parsing;
- concrete file paths, commands, logs, symbols, board conditions, or measurements instead of generic placeholders.

Daily summaries should be concise enough for reporting, but must not hide unfinished work or missing hardware validation.
