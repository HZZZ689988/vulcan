# Work Log Rules

Use this reference when appending work logs or generating daily summaries.

## Purpose

Work logs record process. Task docs record stable state. Verification docs record hardware validation. Daily summaries report what happened.

Do not merge these roles into one document.

## Log Trigger Rules

Append a work-log entry when:

- files changed;
- commands were run for build, test, deployment, board inspection, or verification;
- hardware, board, wiring, permission, SELinux, network, or tool state changed;
- debugging found a cause, eliminated a cause, or produced useful evidence;
- task status changed;
- the user asks for a reportable record.

Do not append noisy entries for:

- simple file reads with no conclusion;
- unrelated exploration;
- repeated failed commands that add no new information.

## Entry Rules

Each entry must include:

- local date and time;
- timezone when known;
- project or feature name;
- work type;
- files changed or `none`;
- commands run or `none`;
- evidence or `none`;
- result: `completed | partial | blocked`;
- open items;
- blockers.

Use exact commands and paths when they matter. Summarize long logs, but record where the raw log lives if it exists.

## Completion Rules

Completed work goes in `Completed Items` only when the corresponding task doc can justify it.

Unfinished work goes in `Open Items` or `Still In Progress`.

Blocked work must name the missing condition, such as board access, root permission, wiring, test equipment, network environment, or SELinux policy.

## Daily Summary Rules

When the user asks for 今日总结, daily summary, report, or project/stage summary:

1. Read today's `docs/work-log/YYYY-MM-DD.md`.
2. Read relevant `docs/tasks/*.md`.
3. Read relevant `docs/verification/*.md`.
4. Read `docs/project-status.md`.
5. Write or update `docs/reports/YYYY-MM-DD-summary.md`.
6. Update `docs/project-status.md` latest summary and blockers if needed.

Daily summaries should separate:

- completed today;
- still in progress;
- blocked;
- hardware validation;
- files updated;
- recommended next session start.

## Multi-Project Same-Day Logs

Prefer one date file with multiple entries. Use `Project/Feature` in each entry to separate work.

If a day has many unrelated projects and the repo already uses per-project logs, follow the repo pattern.

## Anti-Patterns

- Marking a task done because it appears in the daily summary.
- Hiding failed attempts that changed the next debugging direction.
- Writing only chat summaries and skipping durable docs.
- Recording `hardware-validated: yes` from build output, loopback, emulator, or host-only tests.
