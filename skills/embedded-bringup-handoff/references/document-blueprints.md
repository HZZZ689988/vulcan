# Document Blueprints

Use this reference when the repository is missing project handoff documents or when existing docs are too weak to carry work across sessions.

## Minimum Useful Doc Set

Create only the docs needed for the current scope:

- `AGENTS.md`
- `docs/project-status.md`
- `docs/tasks/<feature>-status.md`
- `docs/verification/<feature>-bringup.md`
- `docs/work-log/YYYY-MM-DD.md` when state-changing work occurs
- `docs/templates/session-handoff-prompt.md`
- `docs/reports/YYYY-MM-DD-summary.md` only when the user asks for a daily summary or report

Do not create extra feature docs just because a peripheral exists somewhere in the repo.

## Create Rules

### Create `AGENTS.md` when

- the repo has no project-level agent instructions;
- or instructions do not say what to read, what to update, how to mark task state, and when to write logs or summaries.

### Create `docs/project-status.md` when

- there is no short project overview for a fresh session;
- or blockers, hardware state, current focus, latest work log, or latest summary only exist in chat.

### Create `docs/tasks/<feature>-status.md` when

- the current work has a clear feature scope;
- and there is no durable task status doc for that scope.

### Create `docs/verification/<feature>-bringup.md` when

- the feature depends on real hardware validation;
- or implementation exists but validation evidence is missing.

### Create `docs/work-log/YYYY-MM-DD.md` when

- work changes code, config, task state, verification state, blocker state, or project direction;
- or the user wants a reportable process record.

### Create `docs/reports/YYYY-MM-DD-summary.md` when

- the user asks for 今日总结, daily summary, report, stage summary, or project-end summary for the day.

### Create `docs/templates/session-handoff-prompt.md` when

- the repo does not have a standard prompt for restarting work in a fresh AI session.

## Feature Slug Rules

Derive `<feature>` from the current work item. Keep it short and concrete.

Good examples:

- `adc-can`
- `uart-gps`
- `power-rail`
- `boot-proof`
- `wlan-qdisc`
- `udp-proxy`
- `android-native-tool`

Prefer one feature doc for the current scope over several low-quality docs.

## Initial Content Rules

When creating the first version of a project doc:

- fill it from repository evidence when possible;
- mention actual file paths, commands, tests, symbols, macros, logs, or board conditions;
- avoid placeholder-only docs;
- use mixed language style:
  - Chinese prose for explanation;
  - English field names for stable structure.

## Blueprint: `AGENTS.md`

Purpose:

- tell future agents what to read first;
- tell them when to create missing docs;
- force honest status, validation, work-log, and summary updates before ending a session.

Must include:

- read order;
- status model;
- log and daily-summary rules;
- rule that docs must be updated before chat summary;
- rule that `hardware-validated: yes` requires real hardware evidence.

## Blueprint: `docs/project-status.md`

Keep it short. Use these fields:

- `Project Goal`
- `Current Focus`
- `Hardware Status`
- `Active Blockers`
- `Priority Now`
- `Latest Work Log`
- `Latest Summary`
- `Linked Docs`
- `Last Updated`

This file should let a fresh agent orient within about 30 seconds.

## Blueprint: `docs/tasks/<feature>-status.md`

Each task item should use these fields:

- `Task`
- `implemented`
- `hardware-validated`
- `done`
- `priority`
- `blockers`
- `evidence`
- `last-work-log`
- `last-summary`
- `next-step`
- `last-updated`

Duplicate the task block for each meaningful subtask in the active scope.

## Blueprint: `docs/verification/<feature>-bringup.md`

This file is for real validation conditions and outcomes, not just future intentions.

Use these fields:

- `Bring-up Goal`
- `Validation Environment`
- `Prerequisites`
- `Test Procedure`
- `Expected Result`
- `Actual Result`
- `Evidence Level`
- `Evidence`
- `Issues Found`
- `Conclusion`
- `Last Updated`

## Blueprint: `docs/work-log/YYYY-MM-DD.md`

This file records process. It can include partial work, failed attempts, eliminated causes, and commands that produced useful evidence.

Each entry should include:

- `Entry Time`
- `Project/Feature`
- `Actor`
- `Work Type`
- `Files Changed`
- `Commands Run`
- `Evidence`
- `Result`
- `Open Items`
- `Blockers`
- `Notes`

## Blueprint: `docs/reports/YYYY-MM-DD-summary.md`

This file is for human reporting, not source-of-truth task completion.

Use these sections:

- `Completed Today`
- `Still In Progress`
- `Blocked`
- `Hardware Validation`
- `Files Updated`
- `Recommended Next Session Start`

## Blueprint: `docs/templates/session-handoff-prompt.md`

The template should tell a fresh agent to:

- read the existing docs first;
- read the latest work log and summary when present;
- summarize state before editing;
- separate implemented work from hardware-validated work;
- update task, verification, work-log, and project docs before ending the session.

## Template Usage

The Markdown files in `assets/templates/` are starting points, not final truth.

When using them:

- replace placeholders such as `{{feature_slug}}`, `{{feature_title}}`, `{{today}}`, and `{{time}}`;
- remove sections that do not apply;
- add repo-specific evidence immediately.
