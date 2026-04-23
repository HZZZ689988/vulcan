# CAN_TEST_1 Agent Guide

## Read First 先读这些文件

Read these files before editing code or claiming status:

- `AGENTS.md`
- `docs/project-status.md`
- `docs/tasks/board-bringup-status.md`
- `docs/verification/board-bringup-bringup.md`
- `docs/templates/session-handoff-prompt.md`

If any of these are missing and the current task depends on them, create the minimum useful version first.

## Status Model 状态模型

- `implemented`: `yes | no | blocked`
- `hardware-validated`: `yes | no | blocked`
- `done`: `yes | no`

Rules:

- Do not set `hardware-validated: yes` without real hardware evidence.
- Do not set `done: yes` unless `implemented: yes`, `hardware-validated: yes`, `evidence` is present, and `next-step` is empty or `none`.
- A successful local `make` build is useful evidence, but it is not hardware validation.

## Session Discipline 会话纪律

- Update project docs before ending the session.
- If hardware is unavailable, record blockers honestly.
- If code changed but docs did not, the handoff is incomplete.
- Prefer updating existing docs instead of replacing them.
- When switching between loopback self-test and DroneCAN runtime, record which mode was actually built and tested.

## Current Linked Docs 当前关联文档

- Project overview: `docs/project-status.md`
- Active task status: `docs/tasks/board-bringup-status.md`
- Bring-up verification: `docs/verification/board-bringup-bringup.md`
- Restart prompt: `docs/templates/session-handoff-prompt.md`

## Notes 说明

- Project name: `CAN_TEST_1`
- Active feature: `STM32 board bring-up baseline`
- Last updated: `2026-04-23`
